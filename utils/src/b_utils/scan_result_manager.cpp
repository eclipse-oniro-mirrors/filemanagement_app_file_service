/*
 * Copyright (c) 2025-2025 Huawei Device Co., Ltd.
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
#include "b_utils/scan_result_manager.h"
#include "b_resources/b_constants.h"
#include "b_utils/string_utils.h"
#include "b_error/b_error.h"
#include "b_utils/storage_manager_helper.h"
#include "b_filesystem/b_dir.h"
#include "b_anony/b_anony.h"
#include <chrono>
#include <filemgmt_libhilog.h>
#include <directory_ex.h>

namespace OHOS::FileManagement::Backup {

constexpr uint32_t MEGA_BYTE = 1048576;
constexpr uint64_t TEN_GB = 10ULL * 1024 * MEGA_BYTE;
constexpr uint64_t NINE_GB = 9ULL * 1024 * MEGA_BYTE;
constexpr uint64_t ONE_HUNDRED_FIFTY_MB = 150ULL * MEGA_BYTE;

std::string FileInfo::GetRestorePath()
{
    return "";
}

std::string CompatibleFileInfo::GetRestorePath()
{
    return restorePath_;
}

std::string SmallFileInfo::GetRestorePath()
{
    return "";
}

std::string SpecialFileInfo::GetRestorePath()
{
    return "";
}

std::string AncoFileInfo::GetRestorePath()
{
    return "";
}

int SpecialFileInfo::GetFd()
{
    return std::move(fd_.Get());
}

std::string AncoCompatibleFileInfo::GetRestorePath()
{
    return restorePath_;
}

std::string CompatibleSmallFileInfo::GetRestorePath()
{
    return restorePath_;
}

uint64_t ScanResultManager::GetMaxTarSize()
{
    if (maxTarSize_.load() > 0) {
        return maxTarSize_.load();
    }

    uint64_t freeSize = StorageManagerHelper::GetInstance().GetFreeSize();
    if (freeSize == 0) {
        HILOGE("get freeSize fail!");
    }
    if (freeSize < TEN_GB) {
        maxTarSize_.store(ONE_HUNDRED_FIFTY_MB);
    } else {
        maxTarSize_.store(freeSize - NINE_GB);
    }
    HILOGI("maxTarSize init:%{public}u MB", static_cast<uint32_t>(maxTarSize_.load() / MEGA_BYTE));
    return maxTarSize_.load();
}

void ScanResultManager::AddBigFile(const std::string &filePath,
                                   const struct stat &sta,
                                   bool isLongPath,
                                   const std::string &restorePath)
{
    if (!BDir::IsFilePathValid(filePath) || (!restorePath.empty() && !BDir::IsFilePathValid(restorePath))) {
        HILOGE("Invalid path contains path traversal characters: filePath=%{public}s, restorePath=%{public}s",
               GetAnonyString(filePath).c_str(), GetAnonyString(restorePath).c_str());
        return;
    }
    std::lock_guard<std::mutex> lock(pendingFileMutex_);
    std::string hashName = StringUtils::GenHashName(filePath);
    for (size_t i = 0; hashNameSet_.find(hashName) != hashNameSet_.end(); i++) {
        hashName = StringUtils::GenHashName(filePath + std::to_string(i));
    }
    hashNameSet_.emplace(hashName);
    std::string fileName = StringUtils::GetFileName(filePath);
    std::string ext = ExtractFileExt(fileName);
    if (callerBundleName_ == BConstants::BUNDLE_DATA_CLONE && !ext.empty() &&
        ext.find(BConstants::ANCO_TAG) == std::string::npos) {
        hashName += "." + ext;
    }
    if (restorePath.empty()) {
        auto file = std::make_shared<FileInfo>(hashName, filePath, sta, true);
        file->isLongPath_ = isLongPath;
        pendingFileQueue_.push(file);
    } else {
        auto file = std::make_shared<CompatibleFileInfo>(hashName, filePath, sta, true, restorePath);
        file->isLongPath_ = isLongPath;
        pendingFileQueue_.push(file);
    }
    waitFilesReady_.notify_all();
}

void ScanResultManager::AddTarFile(const std::string& filename, const std::string& filePath, const struct stat& sta)
{
    if (!BDir::IsFilePathValid(filePath)) {
        HILOGE("Invalid path contains path traversal characters: filePath=%{public}s",
               GetAnonyString(filePath).c_str());
        return;
    }
    // 锁外计算 tar 上限（首次可能触发存储查询），避免持队列锁做耗时操作阻塞扫描/消费线程
    uint64_t maxTarSize = GetMaxTarSize();
    std::lock_guard<std::mutex> lock(pendingFileMutex_);
    if (sta.st_size < 0) {
        HILOGE("st_size is negative, fileName:%{public}s!", GetAnonyPath(filename).c_str());
        return;
    }
    pendingFileQueue_.push(std::make_shared<FileInfo>(filename, filePath, sta, false));
    currentTarSize_.fetch_add(sta.st_size);
    if (currentTarSize_.load() > maxTarSize) {
        HILOGW("meet max tar size, stop scan. tarSize=%{public}uM",
            static_cast<uint32_t>(currentTarSize_.load() / MEGA_BYTE));
        stopPacket_.store(true);
    }
    waitFilesReady_.notify_all();
}

void ScanResultManager::AddAncoBigFile(
    const std::string &filePath, const std::string &restorePath, const struct stat &sta)
{
    if (!BDir::IsFilePathValid(filePath) || (!restorePath.empty() && !BDir::IsFilePathValid(restorePath))) {
        HILOGE("Invalid path contains path traversal characters: filePath=%{public}s, restorePath=%{public}s",
               GetAnonyString(filePath).c_str(), GetAnonyString(restorePath).c_str());
        return;
    }
    std::lock_guard<std::mutex> lock(pendingFileMutex_);
    std::string hashName = StringUtils::GenHashName(filePath);
    for (size_t i = 0; hashNameSet_.find(hashName) != hashNameSet_.end(); i++) {
        hashName = StringUtils::GenHashName(filePath + std::to_string(i));
    }
    hashNameSet_.emplace(hashName);
    hashName += BConstants::ANCO_TAG;
    std::string fileName = StringUtils::GetFileName(filePath);
    std::string ext = ExtractFileExt(fileName);
    if (callerBundleName_ == BConstants::BUNDLE_DATA_CLONE && !ext.empty()) {
        hashName += "." + ext;
    }
    if (restorePath.empty()) {
        pendingFileQueue_.push(std::make_shared<AncoFileInfo>(hashName, filePath, sta, true));
    } else {
        pendingFileQueue_.push(
            std::make_shared<AncoCompatibleFileInfo>(hashName, filePath, sta, true, restorePath));
    }
    waitFilesReady_.notify_all();
}

void ScanResultManager::AddAncoTarFile(const std::string &filename, const std::string &filePath, const struct stat &sta)
{
    // 锁外计算 tar 上限（首次可能触发存储查询），避免持队列锁做耗时操作阻塞扫描/消费线程
    uint64_t maxTarSize = GetMaxTarSize();
    if (!BDir::IsFilePathValid(filePath)) {
        HILOGE("Invalid path contains path traversal characters: filePath=%{public}s",
               GetAnonyString(filePath).c_str());
        return;
    }
    std::lock_guard<std::mutex> lock(pendingFileMutex_);
    if (sta.st_size < 0) {
        HILOGE("st_size is negative, fileName:%{public}s!", GetAnonyPath(filename).c_str());
        return;
    }
    pendingFileQueue_.push(std::make_shared<AncoFileInfo>(filename, filePath, sta, false));
    currentTarSize_.fetch_add(sta.st_size);
    if (currentTarSize_.load() > maxTarSize) {
        HILOGW("meet max tar size, stop scan. tarSize=%{public}uM",
            static_cast<uint32_t>(currentTarSize_.load() / MEGA_BYTE));
        stopPacket_.store(true);
    }
    waitFilesReady_.notify_all();
}

std::shared_ptr<IFileInfo> ScanResultManager::GetFileInfo()
{
    // 锁外计算 tar 上限（首次可能触发存储查询），避免持队列锁做耗时操作阻塞扫描/上报线程
    uint64_t maxTarSize = GetMaxTarSize();
    std::shared_ptr<IFileInfo> fileInfo;
    bool needStartPacket = false;
    {
        std::lock_guard<std::mutex> lock(pendingFileMutex_);
        if (pendingFileQueue_.empty()) {
            return nullptr;
        }
        fileInfo = pendingFileQueue_.front();
        pendingFileQueue_.pop();
        if (fileInfo != nullptr && !fileInfo->isBigFile_) {
            if (fileInfo->sta_.st_size > 0) {
                currentTarSize_.fetch_sub(static_cast<uint64_t>(fileInfo->sta_.st_size));
            }
            needStartPacket = currentTarSize_.load() < maxTarSize;
        }
    }
    // StartPacket 持 mutexPacket_ 通知，必须放在队列锁外，避免 pendingFileMutex_ → mutexPacket_ 反向嵌套
    if (needStartPacket) {
        StartPacket();
    }
    return fileInfo;
}

bool ScanResultManager::HasFileReady()
{
    std::lock_guard<std::mutex> lock(pendingFileMutex_);
    return !pendingFileQueue_.empty();
}

void ScanResultManager::AddSmallFile(const std::string& filePath, size_t fileSize, const std::string& restorePath)
{
    std::lock_guard<std::mutex> lock(smallFileMutex_);
    if (restorePath.empty()) {
        smallFiles_.push_back(std::make_shared<SmallFileInfo>(filePath, fileSize));
    } else {
        smallFiles_.push_back(std::make_shared<CompatibleSmallFileInfo>(filePath, fileSize, restorePath));
    }
}

void ScanResultManager::AddAllFile(std::shared_ptr<IFileInfo> &fileInfo)
{
    std::lock_guard<std::mutex> lock(allFileMutex_);
    auto fd = UniqueFd(BConstants::INVALID_FD_NUM);
    auto info = std::make_shared<SpecialFileInfo>(fileInfo->filename_, fileInfo->filePath_,
        fileInfo->sta_, fileInfo->isBigFile_, std::move(fd));
    allFiles_.push_back(info);
}

std::vector<std::shared_ptr<IFileInfo>> ScanResultManager::GetAllFiles()
{
    std::lock_guard<std::mutex> lock(allFileMutex_);
    if (!allFiles_.empty()) {
        auto allInfo = move(allFiles_);
        allFiles_ = {};
        return allInfo;
    }
    return {};
}

std::vector<std::shared_ptr<ISmallFileInfo>> ScanResultManager::GetAllSmallFiles()
{
    std::lock_guard<std::mutex> lock(smallFileMutex_);
    if (!smallFiles_.empty()) {
        auto allSmallInfo = move(smallFiles_);
        smallFiles_ = {};
        return allSmallInfo;
    }
    return {};
}

bool ScanResultManager::IsProcessCompleted()
{
    return isProcessCompleted_.load();
}

void ScanResultManager::SetCompletedFlag(bool isCompleted)
{
    std::unique_lock<std::mutex> lock(mutexLock_);
    isProcessCompleted_.store(isCompleted);
    if (isCompleted) {
        waitFilesReady_.notify_all();
    }
}

void ScanResultManager::SetCallerBundleName(const std::string& callerBundleName)
{
    std::lock_guard<std::mutex> lock(pendingFileMutex_);
    callerBundleName_ = callerBundleName;
}

void ScanResultManager::ResetQueueState()
{
    {
        std::lock_guard<std::mutex> lock(pendingFileMutex_);
        std::queue<std::shared_ptr<IFileInfo>> empty;
        pendingFileQueue_.swap(empty);
        hashNameSet_.clear();
        currentTarSize_.store(0);
        stopPacket_.store(false);
    }
    {
        std::lock_guard<std::mutex> lock(smallFileMutex_);
        smallFiles_.clear();
    }
    {
        std::lock_guard<std::mutex> lock(allFileMutex_);
        allFiles_.clear();
    }
    {
        std::lock_guard<std::mutex> lock(mutexLock_);
        isProcessCompleted_.store(false);
        isAborted_.store(false);
        waitFilesReady_.notify_all();
    }
    {
        std::lock_guard<std::mutex> lock(mutexPacket_);
        waitPacketFlag_.notify_all();
    }
    isFirstAddTarFile_.store(true);
    maxTarSize_.store(0);
    HILOGI("scan result queue reset");
}

void ScanResultManager::WaitForFiles()
{
    std::unique_lock<std::mutex> lock(mutexLock_);
    waitFilesReady_.wait(lock, [this] { return HasFileReady() || IsProcessCompleted(); });
}

void ScanResultManager::WaitForFiles(const std::function<bool()> &stop)
{
    std::unique_lock<std::mutex> lock(mutexLock_);
    // 通知方可能未持 mutexLock_，使用超时等待周期性重检，避免丢失唤醒后永久阻塞
    while (!HasFileReady() && !IsProcessCompleted() && !(stop && stop())) {
        waitFilesReady_.wait_for(lock, std::chrono::milliseconds(BConstants::PRE_SCAN_FILES_WAIT_INTERVAL_MS));
    }
}

void ScanResultManager::WakeWaiters()
{
    std::lock_guard<std::mutex> lock(mutexLock_);
    waitFilesReady_.notify_all();
}

void ScanResultManager::SetAborted(bool isAborted)
{
    isAborted_.store(isAborted);
    {
        std::lock_guard<std::mutex> lock(mutexPacket_);
        waitPacketFlag_.notify_all();
    }
    {
        std::lock_guard<std::mutex> lock(mutexLock_);
        waitFilesReady_.notify_all();
    }
}

void ScanResultManager::WaitForCompleted()
{
    std::unique_lock<std::mutex> lock(mutexLock_);
    waitFilesReady_.wait(lock, [this] {return IsProcessCompleted(); });
}

void ScanResultManager::StartPacket()
{
    // 持 mutexPacket_ 通知，与 WaitForPacketFlag 的谓词检查互斥，避免丢失唤醒后永久阻塞
    std::lock_guard<std::mutex> lock(mutexPacket_);
    stopPacket_.store(false);
    waitPacketFlag_.notify_all();
}

void ScanResultManager::WaitForPacketFlag()
{
    std::unique_lock<std::mutex> lock(mutexPacket_);
    waitPacketFlag_.wait(lock, [this] {
        return !HasFileReady() || !stopPacket_.load() || isAborted_.load();
    });
}

} // namespace OHOS::FileManagement::Backup
