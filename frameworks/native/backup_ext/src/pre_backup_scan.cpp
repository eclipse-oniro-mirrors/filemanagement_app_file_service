/**
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "ext_extension.h"
#include "backup_path_utils.h"

#include <algorithm>
#include <chrono>
#include <cinttypes>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

#include "b_anony/b_anony.h"
#include "b_error/b_error.h"
#include "b_filesystem/b_dir.h"
#include "b_json/b_json_cached_entity.h"
#include "b_utils/b_time.h"
#include "b_utils/scan_file_singleton.h"
#include "filemgmt_libhilog.h"
#include "tar_file.h"

namespace OHOS::FileManagement::Backup {
using namespace std;

// 预扫描（1822）按会话生命周期组织：
//   1. 匿名空间：进程级线程登记与会话隔离辅助、状态收尾、配置根过滤；
//   2. 会话隔离：WaitForPreviousSession 等待上一会话、历史预扫描线程、旧状态与上报池；
//   3. 配置解析：preBackupIncludes 校验、通配展开与剪枝根计算；
//   4. 生命周期与状态：启动会话、扫描线程体、会话状态存取；
//   5. 等待与中止：等待预扫描产物、中止预扫描；
//   6. 提前上报：专用消费者、单文件/批量上报与上报文件登记。

namespace {
// 预扫描线程在进程内登记：detach 线程无法 join，用计数与条件变量等待其退出，
// 避免旧线程在下一个会话 ResetQueueState 之后继续写进程级扫描队列。
std::mutex g_preScanThreadMutex;
std::condition_variable g_preScanThreadCv;
int32_t g_runningPreScanThreads = 0;

/**
 * @brief 线程生存期登记器，线程退出时自动注销并唤醒等待方。
 */
class PreScanThreadGuard {
public:
    PreScanThreadGuard()
    {
        std::lock_guard<std::mutex> lock(g_preScanThreadMutex);
        ++g_runningPreScanThreads;
    }
    ~PreScanThreadGuard()
    {
        {
            std::lock_guard<std::mutex> lock(g_preScanThreadMutex);
            --g_runningPreScanThreads;
        }
        g_preScanThreadCv.notify_all();
    }
    PreScanThreadGuard(const PreScanThreadGuard &) = delete;
    PreScanThreadGuard &operator=(const PreScanThreadGuard &) = delete;
};

void FinishPreScan(const std::shared_ptr<PreScanState> &preScanState, PreScanResult finishResult)
{
    if (preScanState == nullptr) {
        HILOGW("prescan finish skipped, state is nullptr");
        return;
    }
    preScanState->Finish(std::move(finishResult));
    ScanFileSingleton::GetInstance().WakeWaiters();
    HILOGI("prescan finish notify done, %{public}s", preScanState->ToString().c_str());
}

bool IsPreScanAborted(const std::shared_ptr<PreScanState> &preScanState)
{
    if (preScanState == nullptr) {
        return true;
    }
    return preScanState->IsAborted();
}

// preBackupIncludes 必须属于 backupIncludes，且不能与兼容目录重叠。
std::vector<std::string> FilterPreScanRoots(const std::vector<std::string> &preBackupIncludes,
                                            const std::vector<std::string> &backupIncludes,
                                            const std::unordered_map<std::string, std::string> &compatibleDirMapping)
{
    std::set<std::string> includeSet(backupIncludes.begin(), backupIncludes.end());
    std::vector<std::string> compatibleDirs;
    for (const auto &item : compatibleDirMapping) {
        // 兼容目录的恢复路径与备份路径都不能与预扫描根重叠
        compatibleDirs.emplace_back(item.first);
        compatibleDirs.emplace_back(item.second);
    }
    std::vector<std::string> validDirs;
    for (const auto &dir : preBackupIncludes) {
        if (includeSet.count(dir) == 0) {
            HILOGW("prescan skip %{public}s: not configured in includes", GetAnonyPath(dir).c_str());
            continue;
        }
        bool overlapped =
            std::any_of(compatibleDirs.begin(), compatibleDirs.end(),
                        [&dir](const std::string &compatibleDir) { return BDir::IsDirOverlapped(dir, compatibleDir); });
        if (overlapped) {
            HILOGW("prescan skip %{public}s: overlapped with compatible directory", GetAnonyPath(dir).c_str());
            continue;
        }
        validDirs.emplace_back(dir);
    }
    return validDirs;
}

// 等待历史预扫描线程退出，并确保上一会话的预扫描状态收尾（线程可能尚未开始登记）
bool WaitPreviousPreScan(const std::shared_ptr<PreScanState> &state, const std::function<int32_t()> &remainingMs)
{
    {
        std::unique_lock<std::mutex> lock(g_preScanThreadMutex);
        if (!g_preScanThreadCv.wait_for(lock, std::chrono::milliseconds(remainingMs()),
                                        [] { return g_runningPreScanThreads == 0; })) {
            HILOGE("wait previous prescan thread timeout");
            return false;
        }
    }
    if (state == nullptr || state->IsDone()) {
        return true;
    }
    // 线程创建后可能尚未登记计数，此时靠旧状态未完成发现并等待其收尾
    state->RequestAbort();
    if (!state->WaitDoneFor(remainingMs())) {
        HILOGE("wait previous prescan state timeout");
        return false;
    }
    return true;
}

// 向线程池投递屏障任务并等待执行完，确保上一会话已提交的上报/追加任务结束
bool DrainThreadPool(OHOS::ThreadPool &pool, const std::function<int32_t()> &remainingMs)
{
    auto done = std::make_shared<std::promise<void>>();
    auto future = done->get_future();
    pool.AddTask([done]() { done->set_value(); });
    // 预算耗尽时仍给屏障任务一个最小执行窗口，避免空闲池被误判为排空失败
    int32_t timeoutMs = remainingMs();
    return future.wait_for(std::chrono::milliseconds(timeoutMs > 0 ? timeoutMs : 1)) == std::future_status::ready;
}

} // namespace

bool BackupExtExtension::WaitForPreviousSession()
{
    using Clock = std::chrono::steady_clock;
    // HandleBackup 为 SA 同步 IPC，所有隔离等待共享同一预算，保证同步阻塞有上限
    const Clock::time_point deadline =
        Clock::now() + std::chrono::milliseconds(BConstants::BACKUP_SESSION_ISOLATION_BUDGET_MS);
    auto remainingMs = [&deadline]() -> int32_t {
        auto left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - Clock::now()).count();
        return left > 0 ? static_cast<int32_t>(left) : 0;
    };
    {
        std::unique_lock<std::mutex> lock(backupSessionMutex_);
        if (backupSessionActive_ && !backupSessionCv_.wait_for(lock, std::chrono::milliseconds(remainingMs()),
                                                               [this] { return !backupSessionActive_; })) {
            HILOGE("wait previous backup session timeout");
            return false;
        }
        backupSessionActive_ = true;
    }
    // 预扫描线程已 detach：等待历史线程退出并确保上一会话的预扫描状态收尾
    if (!WaitPreviousPreScan(GetPreScanState(), remainingMs)) {
        FinishBackupSession();
        return false;
    }
    // 等待上一次会话的上报/追加任务全部结束（屏障任务捕获 shared_ptr，超时后也不会悬垂）
    if (!DrainThreadPool(doBackupPool_, remainingMs) || !DrainThreadPool(manageJsonFilePool_, remainingMs)) {
        HILOGE("drain previous session pools timeout");
        FinishBackupSession();
        return false;
    }
    return true;
}

std::vector<std::string> BackupExtExtension::ResolvePreBackupIncludesScanRoots()
{
    std::vector<std::string> roots;
    if (callerBundleName_ != BConstants::BUNDLE_DATA_CLONE || extension_ == nullptr) {
        HILOGI("prescan resolve skipped, caller:%{public}s, extension:%{public}d", callerBundleName_.c_str(),
               extension_ != nullptr);
        return roots;
    }
    BJsonCachedEntity<BJsonEntityExtensionConfig> cachedEntity(extension_->GetUsrConfig());
    auto config = cachedEntity.Structuralize();
    std::vector<std::string> preBackupIncludes;
    GetScanDirList(preBackupIncludes, BConstants::PRE_BACKUP_INCLUDES, config);
    if (preBackupIncludes.empty()) {
        HILOGI("prescan resolve done, no configured roots");
        return roots;
    }
    // 通配符仅支持 *；含 ?/[ 时展开语义与字面不一致，记录告警供配置排查
    for (const auto &root : preBackupIncludes) {
        if (root.find_first_of("?[") != std::string::npos) {
            HILOGW("prescan root has unsupported wildcard, path:%{public}s", GetAnonyPath(root).c_str());
        }
    }
    std::vector<std::string> backupIncludes;
    // 预扫描解析不触发 anco 文件列表的 RDB 初始化（dbPath_ 在 onBackupEx 回调后才就绪），阶段2会正常追加
    GetScanDirList(backupIncludes, BConstants::INCLUDES, config, true);
    std::vector<std::string> validDirs =
        FilterPreScanRoots(preBackupIncludes, backupIncludes, config.GetCompatibleDirMapping());
    HILOGI("prescan resolve configured:%{public}zu, valid:%{public}zu, includes:%{public}zu", preBackupIncludes.size(),
           validDirs.size(), backupIncludes.size());
    if (validDirs.empty()) {
        return roots;
    }
    std::set<std::string> expandRoots = BDir::ExpandPathWildcard(validDirs, true);
    roots.assign(expandRoots.begin(), expandRoots.end());
    HILOGI("prescan resolve done, expanded roots:%{public}zu", roots.size());
    return roots;
}

void BackupExtExtension::TryStartPreScan()
{
    SetPreScanState(nullptr);
    {
        std::lock_guard<std::mutex> lock(preScanReportedMutex_);
        preScanReportedFiles_.clear();
    }
    preScanReportError_.store(0);
    preScanReportStop_.store(false);
    sendRateAbort_.store(false);
    if (callerBundleName_ != BConstants::BUNDLE_DATA_CLONE || extension_ == nullptr) {
        HILOGI("prescan skipped, caller:%{public}s", callerBundleName_.c_str());
        return;
    }
    // 上报消费者依赖 doBackupPool_，池无 worker 时只扫不报会白耗 IO 并积压队列，直接不启动预扫描
    if (doBackupPool_.GetThreadsNum() == 0) {
        HILOGE("prescan skipped, backup pool has no worker");
        return;
    }
    std::vector<std::string> preScanRoots;
    try {
        preScanRoots = ResolvePreBackupIncludesScanRoots();
    } catch (const BError &e) {
        HILOGW("prescan resolve failed, fallback to normal scan, err:%{public}d", e.GetCode());
        return;
    } catch (...) {
        HILOGW("prescan resolve failed, fallback to normal scan");
        return;
    }
    if (preScanRoots.empty()) {
        HILOGI("prescan skipped, no eligible roots, caller:%{public}s", callerBundleName_.c_str());
        return;
    }
    StartPreScanTask(preScanRoots);
}

void BackupExtExtension::StartPreScanTask(const std::vector<std::string> &preScanRoots)
{
    std::shared_ptr<PreScanState> state = std::make_shared<PreScanState>();
    SetPreScanState(state);
    HILOGI("prescan start, roots:%{public}zu", preScanRoots.size());
    try {
        // 仅在确有预扫描根时启动上报消费者，非数据克隆/无根/解析失败都不启动
        SchedulePreScanReport();
        std::thread preScanThread([obj {wptr<BackupExtExtension>(this)}, state, preScanRoots]() {
            PreScanThreadGuard guard;
            auto ptr = obj.promote();
            if (ptr == nullptr) {
                FinishPreScan(state, PreScanResult::Failed(static_cast<int32_t>(BError::Codes::EXT_INVAL_ARG)));
                return;
            }
            try {
                ptr->RunPreScan(state, preScanRoots);
            } catch (...) {
                HILOGE("prescan task failed");
                FinishPreScan(state, PreScanResult::Failed(static_cast<int32_t>(BError::Codes::EXT_INVAL_ARG)));
            }
        });
        preScanThread.detach();
    } catch (...) {
        HILOGE("prescan start failed");
        FinishPreScan(state, PreScanResult::Failed(static_cast<int32_t>(BError::Codes::EXT_INVAL_ARG)));
    }
}

void BackupExtExtension::RunPreScan(const std::shared_ptr<PreScanState> &preScanState,
                                    const std::vector<std::string> &preScanRoots)
{
    PreScanResult result;
    if (preScanState == nullptr) {
        HILOGE("prescan scan skipped, state is nullptr");
        return;
    }
    if (extension_ == nullptr) {
        HILOGE("prescan failed, extension is nullptr");
        FinishPreScan(preScanState, PreScanResult::Failed(static_cast<int32_t>(BError::Codes::EXT_INVAL_ARG)));
        return;
    }
    try {
        HILOGI("prescan scan begin, roots:%{public}zu, withoutTar:%{public}d", preScanRoots.size(),
               GetSupportWithoutTar());
        BJsonCachedEntity<BJsonEntityExtensionConfig> cachedEntity(extension_->GetUsrConfig());
        auto config = cachedEntity.Structuralize();
        std::vector<std::string> excludes;
        GetScanDirList(excludes, BConstants::EXCLUDES, config);
        BDir::PreDealExcludes(excludes);
        AdvancedScanOption scanOption;
        scanOption.enableBatch = GetSupportWithoutTar();
        scanOption.restoreTempPath = BackupPathUtils::GetRestoreTempPath(bundleName_);
        std::set<std::string> rootSet(preScanRoots.begin(), preScanRoots.end());
        PathHasEl3OrEl4(rootSet, excludes);
        auto [errCode, bigFileBytes, smallFileBytes] = BDir::ScanAllDirs(rootSet, {}, excludes, scanOption);
        HILOGI("prescan scan done, err:%{public}d, big:%{public}" PRId64 ", small:%{public}" PRId64, errCode,
               bigFileBytes, smallFileBytes);
        if (errCode != ERR_OK) {
            HILOGE("prescan failed, err=%{public}d", errCode);
            result = PreScanResult::Failed(errCode);
        } else if (IsPreScanAborted(preScanState)) {
            result = PreScanResult::Aborted();
        } else {
            // 预扫描只负责扫描与提前上报大文件；小文件 tar 仍由阶段2 DoPacket 统一打包
            result = PreScanResult::Success(preScanRoots, bigFileBytes, smallFileBytes);
        }
    } catch (const BError &e) {
        HILOGE("prescan failed, err:%{public}d", e.GetCode());
        result = PreScanResult::Failed(static_cast<int32_t>(e.GetRawCode()));
    } catch (...) {
        HILOGE("prescan failed");
        result = PreScanResult::Failed(static_cast<int32_t>(BError::Codes::EXT_INVAL_ARG));
    }
    HILOGI("prescan finish, roots:%{public}zu, failed:%{public}d, aborted:%{public}d", result.scanRoots.size(),
           result.isFailed, IsPreScanAborted(preScanState));
    FinishPreScan(preScanState, std::move(result));
}

std::shared_ptr<PreScanState> BackupExtExtension::GetPreScanState()
{
    std::lock_guard<std::mutex> lock(preScanStateMutex_);
    return preScanState_;
}

void BackupExtExtension::SetPreScanState(const std::shared_ptr<PreScanState> &newState)
{
    std::lock_guard<std::mutex> lock(preScanStateMutex_);
    preScanState_ = newState;
}

PreScanResult BackupExtExtension::WaitForPreScanDone(const std::shared_ptr<PreScanState> &sessionState)
{
    std::shared_ptr<PreScanState> currentState = GetPreScanState();
    std::shared_ptr<PreScanState> state = sessionState != nullptr ? sessionState : currentState;
    if (state == nullptr) {
        return {};
    }
    if (state != currentState) {
        // 旧会话迟到调用，不能把新会话的预扫描产物交给旧会话
        HILOGW("prescan wait skipped, session state mismatch");
        return PreScanResult::Aborted();
    }
    PreScanResult result = state->WaitResultFor(BConstants::PRE_SCAN_RESULT_WAIT_TIMEOUT_MS);
    if (result.isAborted) {
        // 中止立即返回，由调用方终止本次备份，不再等待当前根扫完
        HILOGI("prescan wait return aborted");
    } else if (result.isTimedOut) {
        HILOGE("prescan wait timeout, %{public}d ms", BConstants::PRE_SCAN_RESULT_WAIT_TIMEOUT_MS);
    }
    return result;
}

void BackupExtExtension::AbortPreScan(const std::shared_ptr<PreScanState> &sessionState)
{
    std::shared_ptr<PreScanState> currentState = GetPreScanState();
    std::shared_ptr<PreScanState> state = sessionState != nullptr ? sessionState : currentState;
    if (state == nullptr) {
        return;
    }
    if (state != currentState) {
        // 旧会话迟到调用，不能再停止新会话的上报消费者
        HILOGW("prescan abort skipped, session state mismatch");
        return;
    }
    bool requestAbort = state->RequestAbort();
    // 无论预扫描线程是否已完成，都停止专用上报消费者并唤醒所有可能的等待方
    preScanReportStop_.store(true);
    {
        // 与 WaitToSendFd 的谓词检查使用同一把锁，避免通知丢失导致上报线程永久阻塞
        std::lock_guard<std::mutex> lock(startSendMutex_);
        sendRateAbort_.store(true);
    }
    startSendFdRateCon_.notify_all();
    ScanFileSingleton::GetInstance().SetAborted(true);
    ScanFileSingleton::GetInstance().WakeWaiters();
    HILOGI("prescan abort requested, requestAbort:%{public}d", requestAbort);
}

void BackupExtExtension::SchedulePreScanReport()
{
    if (doBackupPool_.GetThreadsNum() == 0) {
        HILOGE("prescan report skipped, backup pool has no worker");
        return;
    }
    wptr<BackupExtExtension> obj(this);
    doBackupPool_.AddTask([obj]() {
        auto ptr = obj.promote();
        if (ptr == nullptr) {
            HILOGE("SchedulePreScanReport: extension released");
            return;
        }
        try {
            ptr->RunPreScanReportTask();
        } catch (...) {
            HILOGE("Failed to run prescan report task");
            ptr->preScanReportError_.store(static_cast<int>(BError::Codes::EXT_REPORT_FILE_READY_FAIL));
        }
    });
}

void BackupExtExtension::RunPreScanReportTask()
{
    std::shared_ptr<PreScanState> state = GetPreScanState();
    if (state == nullptr) {
        return;
    }
    // 消费者不随预扫描结束退出：预扫描结束到阶段2上报开始之间继续上报，直到阶段2主动通知停止
    auto shouldStop = [this]() { return preScanReportStop_.load(); };
    bool supportWithoutTar = GetSupportWithoutTar();
    HILOGI("prescan report begin, withoutTar:%{public}d", supportWithoutTar);
    std::vector<std::shared_ptr<IFileInfo>> tmpFiles;
    int fdNum = 0;
    auto startTime = std::chrono::system_clock::now();
    while (!preScanReportStop_.load()) {
        if (!ScanFileSingleton::GetInstance().HasFileReady()) {
            ScanFileSingleton::GetInstance().WaitForFiles(shouldStop);
            continue;
        }
        std::shared_ptr<IFileInfo> fileInfo = ScanFileSingleton::GetInstance().GetFileInfo();
        if (fileInfo == nullptr) {
            continue;
        }
        WaitToSendFd(startTime, fdNum);
        if (supportWithoutTar && !fileInfo->isAncoFile_) {
            tmpFiles.push_back(fileInfo);
            if (tmpFiles.size() == static_cast<size_t>(GetBatchSize())) {
                ReportPreScanBatch(tmpFiles);
            }
            fdNum++;
        } else {
            ReportPreScanFile(fileInfo, fdNum);
        }
        RefreshTimeInfo(startTime, fdNum);
    }
    if (supportWithoutTar && !tmpFiles.empty()) {
        // 已从队列取出的文件必须登记，交由原有上报线程补写 manage.json
        ReportPreScanBatch(tmpFiles);
    }
    size_t reportedCount = 0;
    {
        std::lock_guard<std::mutex> lock(preScanReportedMutex_);
        reportedCount = preScanReportedFiles_.size();
    }
    HILOGI("prescan report end, reported:%{public}zu, err:%{public}d, stop:%{public}d", reportedCount,
           preScanReportError_.load(), preScanReportStop_.load());
}

void BackupExtExtension::StopPreScanReport()
{
    preScanReportStop_.store(true);
    {
        // 与 WaitToSendFd 的谓词检查使用同一把锁，避免通知丢失导致消费者卡在限速等待
        std::lock_guard<std::mutex> lock(startSendMutex_);
        sendRateAbort_.store(true);
    }
    startSendFdRateCon_.notify_all();
    ScanFileSingleton::GetInstance().WakeWaiters();
}

void BackupExtExtension::ReportPreScanFile(const std::shared_ptr<IFileInfo> &fileInfo, int &fdNum)
{
    ErrCode subRet = ReportAppFileReady(fileInfo, fdNum);
    if (ExtRuntimeConfig::GetInstance().IsSkipErrno(subRet)) {
        return;
    }
    {
        std::lock_guard<std::mutex> lock(preScanReportedMutex_);
        preScanReportedFiles_.push_back(fileInfo);
    }
    if (subRet != ERR_OK) {
        preScanReportError_.store(static_cast<int>(BError::Codes::EXT_REPORT_FILE_READY_FAIL));
    }
}

void BackupExtExtension::ReportPreScanBatch(std::vector<std::shared_ptr<IFileInfo>> &batchFiles)
{
    std::vector<std::shared_ptr<IFileInfo>> batchReported;
    ErrCode subRet = ReportBatchFiles(batchFiles, batchReported);
    {
        std::lock_guard<std::mutex> lock(preScanReportedMutex_);
        preScanReportedFiles_.insert(preScanReportedFiles_.end(), batchReported.begin(), batchReported.end());
    }
    if (subRet != ERR_OK) {
        preScanReportError_.store(static_cast<int>(BError::Codes::EXT_REPORT_FILE_READY_FAIL));
    }
    batchFiles.clear();
}

int BackupExtExtension::AppendPreScanReportedFiles(std::vector<std::shared_ptr<IFileInfo>> &allFiles,
                                                   bool supportWithoutTar)
{
    int ret = preScanReportError_.load();
    std::vector<std::shared_ptr<IFileInfo>> reportedFiles;
    {
        std::lock_guard<std::mutex> lock(preScanReportedMutex_);
        reportedFiles.swap(preScanReportedFiles_);
    }
    if (reportedFiles.empty()) {
        return ret;
    }
    allFiles.insert(allFiles.end(), reportedFiles.begin(), reportedFiles.end());
    DoAppendFiles(reportedFiles, supportWithoutTar);
    return ret;
}

} // namespace OHOS::FileManagement::Backup
