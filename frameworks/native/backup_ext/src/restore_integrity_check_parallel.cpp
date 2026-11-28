/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "restore_integrity_check_parallel.h"

#include <algorithm>
#include <cerrno>
#include <cinttypes>
#include <condition_variable>
#include <exception>
#include <functional>
#include <iterator>
#include <limits.h>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>

#include <sys/stat.h>

#include "b_anony/b_anony.h"
#include "b_filesystem/b_dir.h"
#include "b_resources/b_constants.h"
#include "b_utils/string_utils.h"
#include "errors.h"
#include "filemgmt_libhilog.h"
#include "thread_pool.h"

namespace OHOS::FileManagement::Backup {
namespace BIntegrityCheck {

size_t GetIntegrityCheckWorkerCount(size_t total)
{
    if (total < BConstants::INTEGRITY_CHECK_MIN_FILE_COUNT) {
        HILOGD("Integrity check worker count: total=%{public}zu, workers=1", total);
        return 1;
    }
    size_t hardware = std::thread::hardware_concurrency();
    if (hardware == 0) {
        hardware = 1;
    }
    size_t workersByCount =
        (total + BConstants::INTEGRITY_CHECK_MIN_FILE_COUNT - 1) / BConstants::INTEGRITY_CHECK_MIN_FILE_COUNT;
    size_t workers = std::min({hardware, BConstants::INTEGRITY_CHECK_MAX_WORKERS, workersByCount});
    HILOGD("Integrity check worker count: total=%{public}zu, hardware=%{public}zu, workers=%{public}zu", total,
           hardware, workers);
    return workers;
}

namespace {
class IntegrityCheckBarrier final {
public:
    explicit IntegrityCheckBarrier(size_t taskCount) : pending_(taskCount) {}
    IntegrityCheckBarrier(const IntegrityCheckBarrier &) = delete;
    IntegrityCheckBarrier &operator=(const IntegrityCheckBarrier &) = delete;

    void Done()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (pending_ > 0) {
            --pending_;
        }
        if (pending_ == 0) {
            cond_.notify_all();
        }
    }

    void RecordError(std::exception_ptr error)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (error_ == nullptr) {
            error_ = std::move(error);
        }
    }

    void Wait()
    {
        std::unique_lock<std::mutex> lock(mutex_);
        cond_.wait(lock, [this] { return pending_ == 0; });
    }

    void RethrowIfFailed()
    {
        std::exception_ptr error;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            error = error_;
        }
        if (error != nullptr) {
            std::rethrow_exception(error);
        }
    }

private:
    std::mutex mutex_;
    std::condition_variable cond_;
    size_t pending_;
    std::exception_ptr error_;
};

void RunIntegrityCheckTasks(const std::vector<std::function<void()>> &tasks)
{
    if (tasks.empty()) {
        return;
    }
    if (tasks.size() == 1) {
        tasks.front()();
        return;
    }
    auto barrier = std::make_shared<IntegrityCheckBarrier>(tasks.size());
    OHOS::ThreadPool pool("IntegrityChk");
    bool started = true;
    try {
        started = static_cast<int32_t>(pool.Start(static_cast<int>(tasks.size()))) == ERR_OK;
    } catch (...) {
        started = false;
    }
    if (!started) {
        HILOGE("Failed to start integrity check pool, fallback to serial check");
        for (const auto &task : tasks) {
            task();
        }
        return;
    }
    for (const auto &task : tasks) {
        pool.AddTask([barrier, task]() {
            try {
                task();
            } catch (...) {
                barrier->RecordError(std::current_exception());
            }
            barrier->Done();
        });
    }
    barrier->Wait();
    pool.Stop();
    barrier->RethrowIfFailed();
}

void CheckTmpDirFileShard(IdxFileInfo::const_iterator first,
                          IdxFileInfo::const_iterator last,
                          TmpDirCheckShardResult &result)
{
    struct stat attr {};
    for (auto it = first; it != last; ++it) {
        std::string filePath = StringUtils::NormalizeLexicalPath(it->first);
        const auto &[fileSize, isMigrated] = it->second;
        if (StringUtils::IsSandboxAncoPath(filePath) || !BDir::IsFilePathValid(filePath)) {
            continue;
        }
        if (isMigrated) {
            // 已迁移到根目录，后续再检查
            result.migratedFiles.emplace_back(std::move(filePath), fileSize);
            continue;
        }
        bool pathTooLong = filePath.size() >= PATH_MAX;
        int32_t statRet = pathTooLong ? -1 : stat(filePath.data(), &attr);
        int32_t errCode = errno;
        if (statRet == -1) {
            HILOGE("(Debug) Failed to get stat of %{public}s, errno = %{public}d", GetAnonyPath(filePath).c_str(),
                   errCode);
            result.errFiles[filePath].emplace_back(errCode);
        } else if (fileSize != attr.st_size && (!S_ISDIR(attr.st_mode))) {
            HILOGE("(Debug) RecFile:%{public}s size err, recSize: %{public}" PRId64 ", idxSize: %{public}" PRId64 "",
                   GetAnonyPath(filePath).c_str(), attr.st_size, fileSize);
            result.errFiles[filePath] = std::vector<int>();
        }
    }
    HILOGD("Tmp dir check shard done: migrated=%{public}zu, err=%{public}zu", result.migratedFiles.size(),
           result.errFiles.size());
}

void CheckRestoreFileShard(EndFileInfo::const_iterator first,
                           EndFileInfo::const_iterator last,
                           RestoreCheckShardResult &result)
{
    struct stat curFileStat {};
    for (auto it = first; it != last; ++it) {
        const auto &filePath = it->first;
        if (StringUtils::IsSandboxAncoPath(filePath) || !BDir::IsFilePathValid(filePath)) {
            continue;
        }
        int32_t lstatRet = lstat(filePath.c_str(), &curFileStat);
        int32_t errCode = errno;
        if (lstatRet != 0) {
            HILOGE("Failed to lstat %{public}s, err = %{public}d", GetAnonyPath(filePath).c_str(), errCode);
            result.errInfos.emplace_back(&filePath, errCode);
        } else if (curFileStat.st_size != it->second && (!S_ISDIR(curFileStat.st_mode))) {
            HILOGE("File size error, file: %{public}s, idx: %{public}" PRId64 ", act: %{public}" PRId64 "",
                   GetAnonyPath(filePath).c_str(), it->second, curFileStat.st_size);
            result.errInfos.emplace_back(&filePath, errCode);
        }
    }
    HILOGD("Restore check shard done: err=%{public}zu", result.errInfos.size());
}

void RunTmpDirShards(const IdxFileInfo &items, size_t workerCount, std::vector<TmpDirCheckShardResult> &shardResults)
{
    if (workerCount == 0) {
        HILOGE("Integrity check shard count is zero, skip checking");
        return;
    }
    HILOGI("Integrity check shards: items=%{public}zu, workers=%{public}zu", items.size(), workerCount);
    std::vector<std::function<void()>> tasks;
    tasks.reserve(workerCount);
    auto it = items.begin();
    size_t handled = 0;
    for (size_t i = 0; i < workerCount; ++i) {
        size_t target = items.size() * (i + 1) / workerCount;
        HILOGD("Integrity check shard %{public}zu covers items [%{public}zu, %{public}zu)", i, handled, target);
        auto first = it;
        std::advance(it, static_cast<std::ptrdiff_t>(target - handled));
        handled = target;
        auto last = it;
        // 线程池在 RunIntegrityCheckTasks 返回前等待全部分片结束，result 指针保持有效
        auto *result = &shardResults[i];
        tasks.emplace_back([first, last, result, i]() {
            try {
                CheckTmpDirFileShard(first, last, *result);
            } catch (...) {
                HILOGE("Integrity check shard %{public}zu failed, rethrow to caller", i);
                throw;
            }
        });
    }
    RunIntegrityCheckTasks(tasks);
}

void RunRestoreShards(const EndFileInfo &items, size_t workerCount, std::vector<RestoreCheckShardResult> &shardResults)
{
    if (workerCount == 0) {
        HILOGE("Integrity check shard count is zero, skip checking");
        return;
    }
    HILOGI("Integrity check shards: items=%{public}zu, workers=%{public}zu", items.size(), workerCount);
    std::vector<std::function<void()>> tasks;
    tasks.reserve(workerCount);
    auto it = items.begin();
    size_t handled = 0;
    for (size_t i = 0; i < workerCount; ++i) {
        size_t target = items.size() * (i + 1) / workerCount;
        HILOGD("Integrity check shard %{public}zu covers items [%{public}zu, %{public}zu)", i, handled, target);
        auto first = it;
        std::advance(it, static_cast<std::ptrdiff_t>(target - handled));
        handled = target;
        auto last = it;
        // 线程池在 RunIntegrityCheckTasks 返回前等待全部分片结束，result 指针保持有效
        auto *result = &shardResults[i];
        tasks.emplace_back([first, last, result, i]() {
            try {
                CheckRestoreFileShard(first, last, *result);
            } catch (...) {
                HILOGE("Integrity check shard %{public}zu failed, rethrow to caller", i);
                throw;
            }
        });
    }
    RunIntegrityCheckTasks(tasks);
}
} // namespace

void RunTmpDirCheckShards(const IdxFileInfo &items,
                          size_t workerCount,
                          std::vector<TmpDirCheckShardResult> &shardResults)
{
    RunTmpDirShards(items, workerCount, shardResults);
}

void RunRestoreCheckShards(const EndFileInfo &items,
                           size_t workerCount,
                           std::vector<RestoreCheckShardResult> &shardResults)
{
    RunRestoreShards(items, workerCount, shardResults);
}

void MergeTmpDirCheckResults(std::vector<TmpDirCheckShardResult> &shardResults,
                             EndFileInfo &endFileInfos,
                             ErrFileInfo &errFiles)
{
    size_t migratedCount = 0;
    size_t errCount = 0;
    for (auto &result : shardResults) {
        migratedCount += result.migratedFiles.size();
        errCount += result.errFiles.size();
        for (auto &[filePath, fileSize] : result.migratedFiles) {
            endFileInfos.insert_or_assign(std::move(filePath), fileSize);
        }
        for (const auto &[filePath, errCodes] : result.errFiles) {
            auto &codes = errFiles[filePath];
            codes.insert(codes.end(), errCodes.begin(), errCodes.end());
        }
    }
    HILOGI("Merged tmp dir check results: shards=%{public}zu, migrated=%{public}zu, err=%{public}zu",
           shardResults.size(), migratedCount, errCount);
}

void MergeRestoreCheckResults(const std::vector<RestoreCheckShardResult> &shardResults,
                              std::vector<std::string> &errFiles,
                              std::map<std::string, std::vector<int>> &errFileInfos)
{
    size_t errCount = 0;
    for (const auto &result : shardResults) {
        for (const auto &[filePath, errCode] : result.errInfos) {
            errFiles.emplace_back(*filePath);
            errFileInfos[*filePath].emplace_back(errCode);
            ++errCount;
        }
    }
    HILOGI("Merged restore check results: shards=%{public}zu, err=%{public}zu", shardResults.size(), errCount);
}
} // namespace BIntegrityCheck
} // namespace OHOS::FileManagement::Backup
