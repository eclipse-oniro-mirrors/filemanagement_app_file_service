/**
 * Copyright (c) 2024-2026 Huawei Device Co., Ltd.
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

// LCOV_EXCL_BR_START
#include "b_resources/b_constants.h"
#include "ext_extension.h"

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cinttypes>
#include <cstdio>
#include <exception>
#include <fstream>
#include <fnmatch.h>
#include <functional>
#include <iomanip>
#include <iterator>
#include <map>
#include <memory>
#include <mutex>
#include <regex>
#include <string>
#include <sys/types.h>
#include <thread>
#include <tuple>
#include <unordered_map>
#include <vector>

#include <directory_ex.h>
#include <sys/stat.h>
#include <unistd.h>

#include <directory_ex.h>
#include <unique_fd.h>

#include "accesstoken_kit.h"
#include "anco_scan_result.h"
#include "bundle_mgr_client.h"
#include "errors.h"
#include "ipc_skeleton.h"

#include "b_error/b_error.h"
#include "b_error/b_excep_utils.h"
#include "b_filesystem/b_dir.h"
#include "b_filesystem/b_file.h"
#include "b_filesystem/b_file_hash.h"
#include "b_hiaudit/hi_audit.h"
#include "b_json/b_json_cached_entity.h"
#include "b_json/b_json_entity_onbackupex_ret.h"
#include "b_json/b_json_entity_ext_manage.h"
#include "b_jsonutil/b_jsonutil.h"
#include "b_ohos/startup/backup_para.h"
#include "b_radar/b_radar.h"
#include "b_tarball/b_tarball_factory.h"
#include "b_utils/scan_file_singleton.h"
#include "b_utils/string_utils.h"
#include "clone_file_info_backup_rdbstore.h"
#include "filemgmt_libhilog.h"
#include "hitrace_meter.h"
#include "restore_integrity_check_parallel.h"
#include "sandbox_helper.h"
#include "service_client.h"
#include "tar_file.h"
#include "b_anony/b_anony.h"

namespace OHOS::FileManagement::Backup {
const uint32_t MAX_FD_GROUP_USE_TIME = 1000; // 每组打开最大时间1000ms
const uint32_t HIERARCHY_OF_FILE_ENCRYPTION_TYPE = 3;
const int MANAGE_JSON_GENERATE_MAX_TIMEOUT = 15; // manageJson文件最长等待时间

static void NotifyIncrementalBackup(const std::unordered_set<std::string> &compatibleDirs)
{
    auto proxy = ServiceClient::GetInstance();
    if (proxy == nullptr) {
        HILOGE("ServiceClient is nullptr");
        return;
    }
    std::vector<std::string> compatDirsVec(compatibleDirs.begin(), compatibleDirs.end());
    BStringRawData compatDirsRD;
    compatDirsRD.Marshalling(StringUtils::StringVectorSerialize(compatDirsVec));
    proxy->GetAppLocalListAndDoIncrementalBackup(compatDirsRD);
}

void BackupExtExtension::ReportOnBackupTimeCost(const std::string &callbackTag)
{
    auto spendTime = GetOnStartTimeCost();
    if (spendTime >= BConstants::MAX_TIME_COST) {
        AppRadar::Info info(bundleName_, "", string("\"spend_time\":\" ").
            append(to_string(spendTime)).append(string("ms\"")));
        AppRadar::GetInstance().RecordBackupFuncRes(info, callbackTag,
            AppRadar::GetInstance().GetUserId(), BizStageBackup::BIZ_STAGE_ON_BACKUP,
            static_cast<int32_t>(ERR_OK));
    }
}

void BackupExtExtension::HandleIncBackupExSuccess(const std::string &backupExRetInfo)
{
    if (backupExRetInfo.empty()) {
        return;
    }
    ReportOnBackupTimeCost("BackupExtExtension::IncOnBackupExCallback");
    HILOGI("Start GetAppLocalListAndDoIncrementalBackup");
    FinishOnProcessTask();
    BJsonCachedEntity<BJsonEntityOnBackupExRet> cachedEntity(backupExRetInfo);
    auto entity = cachedEntity.Structuralize();
    compatibleDirs_ = entity.GetCompatibleDirs();
    HILOGI("compatibleDirs size=%{public}zu", compatibleDirs_.size());
    NotifyIncrementalBackup(compatibleDirs_);
    AppResultReport(backupExRetInfo, BackupRestoreScenario::INCREMENTAL_BACKUP);
}

ErrCode BackupExtExtension::HandleIncrementalBackup(int incrementalFd, int manifestFd)
{
    HILOGI("Start HandleIncrementalBackup. incrementalFd:%{public}d, manifestFd:%{public}d", incrementalFd, manifestFd);
    UniqueFd incrementalFdUnique(incrementalFd);
    UniqueFd manifestFdUnique(manifestFd);
    return HandleIncrementalBackup(std::move(incrementalFdUnique), std::move(manifestFdUnique));
}

ErrCode BackupExtExtension::HandleIncrementalBackup(UniqueFd incrementalFd, UniqueFd manifestFd)
{
    HITRACE_METER_NAME(HITRACE_TAG_FILEMANAGEMENT, __PRETTY_FUNCTION__);
    try {
        HILOGI("Start HandleIncrementalBackup");
        if (!IfAllowToBackupRestore()) {
            return BError(BError::Codes::EXT_FORBID_BACKUP_RESTORE, "Application does not allow backup or restore")
                .GetCode();
        }
        AsyncTaskDoIncrementalBackup(move(incrementalFd), move(manifestFd));
        return ERR_OK;
    } catch (...) {
        HILOGE("Failed to handle incremental backup");
        return BError(BError::Codes::EXT_INVAL_ARG).GetCode();
    }
}

ErrCode BackupExtExtension::IncrementalOnBackup(bool isClearData)
{
    HITRACE_METER_NAME(HITRACE_TAG_FILEMANAGEMENT, __PRETTY_FUNCTION__);
    SetClearDataFlag(isClearData);
    bool isSupportWithoutTar = extension_ ? extension_->GetSupportWithoutTar() : false;
    SetSupportWithoutTar(isSupportWithoutTar);
    int32_t batchSize = extension_ ? extension_->GetBatchSize() : 0;
    SetBatchSize(batchSize);
    auto restoreScene = extension_ ? extension_->GetRestoreScene() : BConstants::ExtensionRestoreScene::NORMAL;
    SetRestoreScene(restoreScene);
    std::string callerBundleName = extension_ ? extension_->GetCallerBundleName() : "";
    SetCallerBundleName(callerBundleName);
    if (!IfAllowToBackupRestore()) {
        return BError(BError::Codes::EXT_FORBID_BACKUP_RESTORE, "Application does not allow backup or restore")
            .GetCode();
    }
    curScenario_ = BackupRestoreScenario::INCREMENTAL_BACKUP;
    AsyncTaskOnIncrementalBackup();
    return ERR_OK;
}

void BackupExtExtension::WaitToSendFd(std::chrono::system_clock::time_point &startTime, int &fdSendNum)
{
    HILOGD("WaitToSendFd Begin");
    std::unique_lock<std::mutex> lock(startSendMutex_);
    // 等待发送速率可用（0 表示调用方暂停），会话中止时由 AbortPreScan 置位并唤醒，避免永久阻塞
    startSendFdRateCon_.wait(lock, [this] { return sendRate_ > 0 || sendRateAbort_.load(); });
    if (sendRateAbort_.load()) {
        HILOGI("send rate wait aborted, skip rate limit, bundle name:%{public}s", bundleName_.c_str());
        return;
    }
    if (fdSendNum >= sendRate_) {
        HILOGI("current time fd num is max rate, bundle name:%{public}s, rate:%{public}d", bundleName_.c_str(),
            sendRate_);
        auto curTime = std::chrono::system_clock::now();
        auto useTimeMs = std::chrono::duration_cast<std::chrono::milliseconds>(curTime - startTime).count();
        if (useTimeMs < MAX_FD_GROUP_USE_TIME) {
            int32_t sleepTime = MAX_FD_GROUP_USE_TIME - useTimeMs;
            HILOGI("will wait time:%{public}d ms", sleepTime);
            std::this_thread::sleep_for(std::chrono::milliseconds(sleepTime));
        } else {
            HILOGW("current fd send num exceeds one second");
        }
        fdSendNum = 0;
        startTime = std::chrono::system_clock::now();
    }
    HILOGD("WaitToSendFd End");
}

void BackupExtExtension::RefreshTimeInfo(std::chrono::system_clock::time_point &startTime, int &fdSendNum)
{
    auto currentTime = std::chrono::system_clock::now();
    auto useTime = std::chrono::duration_cast<std::chrono::milliseconds>(currentTime - startTime).count();
    if (useTime >= MAX_FD_GROUP_USE_TIME) {
        HILOGI("RefreshTimeInfo Begin, fdSendNum is:%{public}d", fdSendNum);
        startTime = std::chrono::system_clock::now();
        fdSendNum = 0;
    }
}

void BackupExtExtension::SetClearDataFlag(bool isClearData)
{
    isClearData_ = isClearData;
    HILOGI("set clear data flag:%{public}d", isClearData);
    if (extension_ == nullptr) {
        HILOGE("Extension handle have been released");
        return;
    }
    if (!extension_->WasFromSpecialVersion() && !extension_->RestoreDataReady()) {
        DoClear();
    }
}

void BackupExtExtension::SetSupportWithoutTar(bool isSupportWithoutTar)
{
    isSupportWithoutTar_ = isSupportWithoutTar;
    HILOGI("set support without tar:%{public}d", isSupportWithoutTar);
}

bool BackupExtExtension::GetSupportWithoutTar() const
{
    return isSupportWithoutTar_;
}

void BackupExtExtension::SetBatchSize(int32_t batchSize)
{
    batchSize_ = batchSize;
    HILOGI("set batchSize:%{public}d", batchSize);
}

int32_t BackupExtExtension::GetBatchSize() const
{
    return batchSize_;
}

void BackupExtExtension::SetCallerBundleName(const std::string& callerBundleName)
{
    callerBundleName_ = callerBundleName;
    ScanFileSingleton::GetInstance().SetCallerBundleName(callerBundleName);
    HILOGI("set callerBundleName:%{public}s", callerBundleName.c_str());
}

std::string BackupExtExtension::GetCallerBundleName() const
{
    return callerBundleName_;
}

void BackupExtExtension::SetRestoreScene(BConstants::ExtensionRestoreScene restoreScene)
{
    restoreScene_ = restoreScene;
    HILOGI("set restoreScene: %{public}d", restoreScene_);
}

BConstants::ExtensionRestoreScene BackupExtExtension::GetRestoreScene() const
{
    return restoreScene_;
}

string BackupExtExtension::GetBundlePath(const std::string &hashName)
{
    if (bundleName_ == BConstants::BUNDLE_FILE_MANAGER) {
        return StringUtils::IsAncoFile(hashName)
                   ? BConstants::GetAncoRestoreDir(bundleName_)
                   : string(BConstants::PATH_FILEMANAGE_BACKUP_HOME).append(BConstants::SA_BUNDLE_BACKUP_RESTORE);
    } else if (bundleName_ == BConstants::BUNDLE_MEDIAL_DATA) {
        return StringUtils::IsAncoFile(hashName)
                   ? BConstants::GetAncoRestoreDir(bundleName_)
                   : string(BConstants::PATH_MEDIALDATA_BACKUP_HOME).append(BConstants::SA_BUNDLE_BACKUP_RESTORE);
    }
    return string(BConstants::PATH_BUNDLE_BACKUP_HOME).append(BConstants::SA_BUNDLE_BACKUP_RESTORE);
}

std::map<std::string, std::pair<off_t, bool>> BackupExtExtension::GetIdxFileInfos(bool isSpecialVersion)
{
    auto extManageInfo = GetExtManageInfo(isSpecialVersion);
    std::map<std::string, std::pair<off_t, bool>> idxFileInfos; // <st_size, isMigrated>
    for (size_t i = 0; i < extManageInfo.size(); ++i) {
        if (HasFileMigratedToRootDirViaClone(extManageInfo[i])) {
            std::string realPath = extManageInfo[i].fileName;
            idxFileInfos[realPath] = std::make_pair(extManageInfo[i].sta.st_size, true);
        } else {
            string restoreDir = isSpecialVersion ? "" : GetBundlePath(extManageInfo[i].hashName);
            std::string realPath = restoreDir + extManageInfo[i].hashName;
            idxFileInfos[realPath] = std::make_pair(extManageInfo[i].sta.st_size, false);
        }
    }
    return idxFileInfos;
}

void BackupExtExtension::CheckTmpDirFileInfos(bool isSpecialVersion)
{
    HITRACE_METER_NAME(HITRACE_TAG_FILEMANAGEMENT, __PRETTY_FUNCTION__);
    auto startTime = std::chrono::steady_clock::now();
    auto idxFileInfos = GetIdxFileInfos(isSpecialVersion);
    size_t workerCount = BIntegrityCheck::GetIntegrityCheckWorkerCount(idxFileInfos.size());
    std::vector<BIntegrityCheck::TmpDirCheckShardResult> shardResults(workerCount);
    BIntegrityCheck::RunTmpDirCheckShards(idxFileInfos, workerCount, shardResults);
    ErrFileInfo errFiles;
    BIntegrityCheck::MergeTmpDirCheckResults(shardResults, endFileInfos_, errFiles);
    auto spendMs = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - startTime).count();
    HILOGE("(Debug) Temp file check result, bundle: %{public}s, special: %{public}d, workers: %{public}zu, "
        "total: %{public}zu, err: %{public}zu, endFiles: %{public}zu, spend: %{public}" PRId64 " ms",
        bundleName_.c_str(), static_cast<int32_t>(isSpecialVersion), workerCount, idxFileInfos.size(),
        errFiles.size(), endFileInfos_.size(), static_cast<int64_t>(spendMs));
    if (!errFiles.empty()) {
        HILOGE("(Debug) The received file and idx is not same");
        std::stringstream ss;
        ss << R"("totalFile": )" << idxFileInfos.size() << R"(, "restoreFile": )"
            << idxFileInfos.size() - errFiles.size() << R"(, "info": "different received file and idx")";
        AppRadar::Info info (bundleName_, "", ss.str());
        AppRadar::GetInstance().RecordRestoreFuncRes(info, "BackupExtExtension::CheckTmpDirFileInfos",
            AppRadar::GetInstance().GetUserId(), BizStageRestore::BIZ_STAGE_CHECK_DATA_FAIL,
            static_cast<int32_t>(BError::BackupErrorCode::E_UKERR));
    } else {
        HILOGI("(Debug) The received file and idx is same");
    }
}

tuple<bool, vector<string>> BackupExtExtension::CheckRestoreFileInfos()
{
    HITRACE_METER_NAME(HITRACE_TAG_FILEMANAGEMENT, __PRETTY_FUNCTION__);
    auto startTime = std::chrono::steady_clock::now();
    vector<string> errFiles;
    size_t workerCount = BIntegrityCheck::GetIntegrityCheckWorkerCount(endFileInfos_.size());
    std::vector<BIntegrityCheck::RestoreCheckShardResult> shardResults(workerCount);
    BIntegrityCheck::RunRestoreCheckShards(endFileInfos_, workerCount, shardResults);
    BIntegrityCheck::MergeRestoreCheckResults(shardResults, errFiles, errFileInfos_);
    for (const auto &it : errFileInfos_) {
        if (!it.first.empty() && it.first.front() == '#') {
            errFiles.emplace_back(it.first.substr(1));
        }
        for (const auto &codeIt : it.second) {
            AuditLog auditLog = {false, "errFileInfos_", "ADD", "", 1, "FAILED", "CheckRestoreFileInfos",
                "Restore File", GetAnonyPath(it.first)};
            HiAudit::GetInstance(false).Write(auditLog);
            appStatistic_->UpdateErrorFileList(GetAnonyPath(it.first), codeIt);
            HILOGE("(Debug)  errfileInfos file = %{public}s -> %{public}d", GetAnonyPath(it.first).c_str(), codeIt);
        }
    }
    auto spendMs = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - startTime).count();
    HILOGE("(Debug) End file check result, bundle: %{public}s, workers: %{public}zu, total: %{public}zu, "
        "err: %{public}zu, errFiles: %{public}zu, spend: %{public}" PRId64 " ms", bundleName_.c_str(), workerCount,
        endFileInfos_.size(), errFileInfos_.size(), errFiles.size(), static_cast<int64_t>(spendMs));
    size_t diff = endFileInfos_.size() > errFileInfos_.size() ? (endFileInfos_.size() - errFileInfos_.size()) : 0;
    appStatistic_->totalRestoreFileCount_ = static_cast<uint32_t>(diff);
    if (errFiles.size()) {
        std::stringstream ss;
        ss << R"("totalFile": )" << endFileInfos_.size() << R"(, "restoreFile": )" << diff;
        AppRadar::Info info (bundleName_, "", ss.str());
        AppRadar::GetInstance().RecordRestoreFuncRes(info, "BackupExtExtension::CheckRestoreFileInfos",
            AppRadar::GetInstance().GetUserId(), BizStageRestore::BIZ_STAGE_CHECK_DATA_FAIL,
            static_cast<int32_t>(BError::BackupErrorCode::E_UKERR));
        return { false, errFiles };
    }
    return { true, errFiles };
}

std::function<void(ErrCode, std::string)> BackupExtExtension::OnRestoreCallback(wptr<BackupExtExtension> obj)
{
    HILOGI("Begin get full restore onRestore callback");
    return [obj](ErrCode errCode, std::string errMsg) {
        auto extensionPtr = obj.promote();
        if (extensionPtr == nullptr) {
            HILOGE("Ext extension handle have been released");
            return;
        }
        extensionPtr->OnRestoreFinish();
        if (extensionPtr->isExecAppDone_.load()) {
            HILOGE("Appdone has been executed for the current application");
            return;
        }
        HILOGI("Current bundle will execute app done");
        if (errCode == ERR_OK) {
            auto spendTime = extensionPtr->GetOnStartTimeCost();
            if (spendTime >= BConstants::MAX_TIME_COST) {
                std::stringstream ss;
                ss << R"("spendTime": )"<< spendTime << "ms";
                AppRadar::Info info (extensionPtr->bundleName_, "", ss.str());
                AppRadar::GetInstance().RecordRestoreFuncRes(info, "BackupExtExtension::OnRestoreCallback",
                    AppRadar::GetInstance().GetUserId(), BizStageRestore::BIZ_STAGE_ON_RESTORE, ERR_OK);
            }
        }
        extensionPtr->FinishOnProcessTask();
        if (errMsg.empty()) {
            extensionPtr->AppDone(errCode);
        } else {
            std::string errInfo;
            BJsonUtil::BuildExtensionErrInfo(errInfo, errCode, errMsg);
            extensionPtr->ReportAppStatistic("OnRestoreCallback", errCode);
            extensionPtr->AppResultReport(errInfo, BackupRestoreScenario::FULL_RESTORE, errCode);
        }
        extensionPtr->DoClear();
    };
}

std::function<void(ErrCode, std::string)> BackupExtExtension::OnRestoreExCallback(wptr<BackupExtExtension> obj)
{
    HILOGI("Begin get full restore onRestoreEx callback");
    return [obj](ErrCode errCode, const std::string restoreRetInfo) {
        auto extensionPtr = obj.promote();
        if (extensionPtr == nullptr) {
            HILOGE("Ext extension handle have been released");
            return;
        }
        extensionPtr->OnRestoreExFinish();
        if (extensionPtr->extension_ == nullptr) {
            HILOGE("Extension handle have been released");
            return;
        }
        if (extensionPtr->isExecAppDone_.load()) {
            HILOGE("Appdone has been executed for the current application");
            return;
        }
        extensionPtr->extension_->InvokeAppExtMethod(errCode, restoreRetInfo);
        if (errCode == ERR_OK) {
            if (restoreRetInfo.size()) {
                auto spendTime = extensionPtr->GetOnStartTimeCost();
                if (spendTime >= BConstants::MAX_TIME_COST) {
                    std::stringstream ss;
                    ss << R"("spendTime": )"<< spendTime << "ms";
                    AppRadar::Info info (extensionPtr->bundleName_, "", ss.str());
                    AppRadar::GetInstance().RecordRestoreFuncRes(info, "BackupExtExtension::OnRestoreExCallback",
                        AppRadar::GetInstance().GetUserId(), BizStageRestore::BIZ_STAGE_ON_RESTORE, ERR_OK);
                }
                HILOGI("Will notify restore result report");
                extensionPtr->FinishOnProcessTask();
                extensionPtr->ReportAppStatistic("OnRestoreExCallback1", errCode);
                extensionPtr->AppResultReport(restoreRetInfo, BackupRestoreScenario::FULL_RESTORE);
            }
            return;
        }
        HILOGE("Call extension onRestoreEx failed, errInfo = %{public}s", restoreRetInfo.c_str());
        extensionPtr->FinishOnProcessTask();
        if (restoreRetInfo.empty()) {
            extensionPtr->AppDone(errCode);
            extensionPtr->DoClear();
        } else {
            std::string errInfo;
            BJsonUtil::BuildExtensionErrInfo(errInfo, errCode, restoreRetInfo);
            extensionPtr->ReportAppStatistic("OnRestoreExCallback2", errCode);
            extensionPtr->AppResultReport(errInfo, BackupRestoreScenario::FULL_RESTORE, errCode);
            extensionPtr->DoClear();
        }
    };
}

std::function<void(ErrCode, std::string)> BackupExtExtension::AppDoneCallbackEx(wptr<BackupExtExtension> obj)
{
    HILOGI("Begin get callback for appDone");
    return [obj](ErrCode errCode, std::string errMsg) {
        HILOGI("begin call callBackupExAppDone");
        auto extensionPtr = obj.promote();
        if (extensionPtr == nullptr) {
            HILOGE("Ext extension handle have been released");
            return;
        }
        extensionPtr->AppDone(errCode);
        extensionPtr->DoClear();
    };
}

std::function<void(ErrCode, std::string)> BackupExtExtension::IncreOnRestoreExCallback(wptr<BackupExtExtension> obj)
{
    HILOGI("Begin get callback for increment onRestoreEx");
    return [obj](ErrCode errCode, const std::string restoreRetInfo) {
        HILOGI("begin call increment restoreEx");
        auto extensionPtr = obj.promote();
        if (extensionPtr == nullptr) {
            HILOGE("Ext extension handle have been released");
            return;
        }
        extensionPtr->OnRestoreExFinish();
        if (extensionPtr->extension_ == nullptr) {
            HILOGE("Extension handle have been released");
            return;
        }
        if (extensionPtr->isExecAppDone_.load()) {
            HILOGE("Appdone has been executed for the current application");
            return;
        }
        extensionPtr->extension_->InvokeAppExtMethod(errCode, restoreRetInfo);
        if (errCode == ERR_OK) {
            if (restoreRetInfo.size()) {
                auto spendTime = extensionPtr->GetOnStartTimeCost();
                if (spendTime >= BConstants::MAX_TIME_COST) {
                    std::stringstream ss;
                    ss << R"("spendTime": )"<< spendTime << "ms";
                    AppRadar::Info info (extensionPtr->bundleName_, "", ss.str());
                    AppRadar::GetInstance().RecordRestoreFuncRes(info, "BackupExtExtension::IncreOnRestoreExCallback",
                        AppRadar::GetInstance().GetUserId(), BizStageRestore::BIZ_STAGE_ON_RESTORE, ERR_OK);
                }
                extensionPtr->FinishOnProcessTask();
                extensionPtr->ReportAppStatistic("IncreOnRestoreExCallback1", errCode);
                extensionPtr->AppResultReport(restoreRetInfo, BackupRestoreScenario::INCREMENTAL_RESTORE);
            }
            return;
        }
        HILOGE("Call increment onRestoreEx failed, errInfo = %{public}s", restoreRetInfo.c_str());
        extensionPtr->FinishOnProcessTask();
        if (restoreRetInfo.empty()) {
            extensionPtr->AppIncrementalDone(errCode);
            extensionPtr->DoClear();
        } else {
            std::string errInfo;
            BJsonUtil::BuildExtensionErrInfo(errInfo, errCode, restoreRetInfo);
            extensionPtr->ReportAppStatistic("IncreOnRestoreExCallback2", errCode);
            extensionPtr->AppResultReport(errInfo, BackupRestoreScenario::INCREMENTAL_RESTORE, errCode);
            extensionPtr->DoClear();
        }
    };
}

std::function<void(ErrCode, std::string)> BackupExtExtension::IncreOnRestoreCallback(wptr<BackupExtExtension> obj)
{
    return [obj](ErrCode errCode, std::string errMsg) {
        auto extensionPtr = obj.promote();
        if (extensionPtr == nullptr) {
            HILOGE("Ext extension handle have been released");
            return;
        }
        extensionPtr->OnRestoreFinish();
        if (extensionPtr->isExecAppDone_.load()) {
            HILOGE("Appdone has been executed for the current application");
            return;
        }
        HILOGI("Current bundle will execute app done");
        if (errCode == ERR_OK) {
            auto spendTime = extensionPtr->GetOnStartTimeCost();
            if (spendTime >= BConstants::MAX_TIME_COST) {
                std::stringstream ss;
                ss << R"("spendTime": )"<< spendTime << "ms";
                AppRadar::Info info (extensionPtr->bundleName_, "", ss.str());
                AppRadar::GetInstance().RecordRestoreFuncRes(info, "BackupExtExtension::IncreOnRestoreCallback",
                    AppRadar::GetInstance().GetUserId(), BizStageRestore::BIZ_STAGE_ON_RESTORE, ERR_OK);
            }
        }
        extensionPtr->FinishOnProcessTask();
        if (errMsg.empty()) {
            extensionPtr->AppIncrementalDone(errCode);
        } else {
            std::string errInfo;
            BJsonUtil::BuildExtensionErrInfo(errInfo, errCode, errMsg);
            extensionPtr->ReportAppStatistic("IncreOnRestoreCallback", errCode);
            extensionPtr->AppResultReport(errInfo, BackupRestoreScenario::INCREMENTAL_RESTORE, errCode);
        }
        extensionPtr->DoClear();
    };
}

int32_t BackupExtExtension::GetOnStartTimeCost()
{
    auto onBackupRestoreEnd = std::chrono::system_clock::now();
    std::lock_guard<std::mutex> lock(onStartTimeLock_);
    auto spendTime = std::chrono::duration_cast<std::chrono::milliseconds>(onBackupRestoreEnd - g_onStart).count();
    return spendTime;
}

std::function<void(ErrCode, const std::string)> BackupExtExtension::OnBackupCallback(wptr<BackupExtExtension> obj)
{
    HILOGI("Begin get HandleFullBackupCallbackEx");
    return [obj](ErrCode errCode, std::string errMsg) {
        HILOGI("begin call backup");
        auto extensionPtr = obj.promote();
        if (extensionPtr == nullptr) {
            HILOGE("Ext extension handle have been released");
            return;
        }
        extensionPtr->OnBackupFinish();
        if (extensionPtr->extension_ == nullptr) {
            HILOGE("Extension handle have been released");
            return;
        }
        if (extensionPtr->isExecAppDone_.load()) {
            HILOGE("Appdone has been executed for the current application");
            return;
        }
        extensionPtr->FinishOnProcessTask();
        if (errCode == ERR_OK) {
            auto spendTime = extensionPtr->GetOnStartTimeCost();
            if (spendTime >= BConstants::MAX_TIME_COST) {
                AppRadar::Info info(extensionPtr->bundleName_, "", string("\"spend_time\":\" ").
                    append(to_string(spendTime)).append(string("ms\"")));
                AppRadar::GetInstance().RecordBackupFuncRes(info, "BackupExtExtension::OnBackupCallback",
                    AppRadar::GetInstance().GetUserId(), BizStageBackup::BIZ_STAGE_ON_BACKUP,
                    static_cast<int32_t>(ERR_OK));
            }
            extensionPtr->AsyncTaskBackup(extensionPtr->extension_->GetUsrConfig());
            return;
        }
        HILOGE("Call extension onBackup failed, errInfo = %{public}s", errMsg.c_str());
        extensionPtr->AbortPreScan();
        if (!errMsg.empty()) {
            std::string errInfo;
            BJsonUtil::BuildExtensionErrInfo(errInfo, errCode, errMsg);
            extensionPtr->AppResultReport(errInfo, BackupRestoreScenario::FULL_BACKUP, errCode);
        }
        extensionPtr->AppDone(errCode);
        extensionPtr->DoClear();
    };
}

std::function<void(ErrCode, const std::string)> BackupExtExtension::OnBackupExCallback(wptr<BackupExtExtension> obj)
{
    HILOGI("Begin get HandleFullBackupCallbackEx");
    return [obj](ErrCode errCode, const std::string backupExRetInfo) {
        OnBackupExCallbackCore(obj, errCode, backupExRetInfo);
    };
}

void BackupExtExtension::OnBackupExCallbackCore(
    wptr<BackupExtExtension> obj, ErrCode errCode, const std::string &backupExRetInfo)
{
    auto extensionPtr = obj.promote();
    if (extensionPtr == nullptr) {
        HILOGE("Ext extension handle have been released");
        return;
    }
    extensionPtr->OnBackupExFinish();
    if (extensionPtr->extension_ == nullptr) {
        HILOGE("Extension handle have been released");
        return;
    }
    if (extensionPtr->isExecAppDone_.load()) {
        HILOGE("Appdone has been executed for the current application");
        return;
    }
    extensionPtr->extension_->InvokeAppExtMethod(errCode, backupExRetInfo);
    if (errCode == ERR_OK) {
        if (backupExRetInfo.size()) {
            auto spendTime = extensionPtr->GetOnStartTimeCost();
            if (spendTime >= BConstants::MAX_TIME_COST) {
                AppRadar::Info info(extensionPtr->bundleName_, "", string("\"spend_time\":\" ").
                    append(to_string(spendTime)).append(string("ms\"")));
                AppRadar::GetInstance().RecordBackupFuncRes(info, "BackupExtExtension::OnBackupExCallback",
                    AppRadar::GetInstance().GetUserId(), BizStageBackup::BIZ_STAGE_ON_BACKUP,
                    static_cast<int32_t>(ERR_OK));
            }
            HILOGI("Will notify backup result report");
            extensionPtr->FinishOnProcessTask();
            BJsonCachedEntity<BJsonEntityOnBackupExRet> cachedEntity(backupExRetInfo);
            auto entity = cachedEntity.Structuralize();
            extensionPtr->compatibleDirs_ = entity.GetCompatibleDirs();
            HILOGI("compatibleDirs size=%{public}zu", extensionPtr->compatibleDirs_.size());
            extensionPtr->dbPath_ = entity.GetStringValue("path");
            extensionPtr->AsyncTaskBackup(extensionPtr->extension_->GetUsrConfig());
            extensionPtr->AppResultReport(backupExRetInfo, BackupRestoreScenario::FULL_BACKUP);
        }
        return;
    }
    HILOGE("Call extension onBackupEx failed, errInfo = %{public}s", backupExRetInfo.c_str());
    extensionPtr->AbortPreScan();
    extensionPtr->FinishOnProcessTask();
    if (!backupExRetInfo.empty()) {
        std::string errInfo;
        BJsonUtil::BuildExtensionErrInfo(errInfo, errCode, backupExRetInfo);
        extensionPtr->AppResultReport(errInfo, BackupRestoreScenario::FULL_BACKUP, errCode);
    }
    extensionPtr->AppDone(errCode);
    extensionPtr->DoClear();
}

std::function<void(ErrCode, const std::string)> BackupExtExtension::IncOnBackupCallback(wptr<BackupExtExtension> obj)
{
    HILOGI("Begin get IncOnBackupCallback");
    return [obj](ErrCode errCode, std::string errMsg) {
        HILOGI("App onbackup end");
        auto proxy = ServiceClient::GetInstance();
        if (proxy == nullptr) {
            throw BError(BError::Codes::EXT_BROKEN_BACKUP_SA, std::generic_category().message(errno));
        }
        auto extPtr = obj.promote();
        if (extPtr == nullptr) {
            HILOGE("Current extension execute call backup error, extPtr is empty");
            return;
        }
        extPtr->OnBackupFinish();
        if (extPtr->isExecAppDone_.load()) {
            HILOGE("Appdone has been executed for the current application");
            return;
        }
        HILOGI("Start GetAppLocalListAndDoIncrementalBackup");
        extPtr->FinishOnProcessTask();
        if (errCode == ERR_OK) {
            extPtr->ReportOnBackupTimeCost("BackupExtExtension::IncOnBackupCallback");
            NotifyIncrementalBackup({});
            return;
        }
        HILOGE("Call extension IncOnBackup failed, errInfo = %{public}s", errMsg.c_str());
        if (!errMsg.empty()) {
            std::string errInfo;
            BJsonUtil::BuildExtensionErrInfo(errInfo, errCode, errMsg);
            extPtr->AppResultReport(errInfo, BackupRestoreScenario::INCREMENTAL_BACKUP, errCode);
        }
        extPtr->AppIncrementalDone(errCode);
        extPtr->DoClear();
    };
}

std::function<void(ErrCode, const std::string)> BackupExtExtension::IncOnBackupExCallback(wptr<BackupExtExtension> obj)
{
    HILOGI("Begin get HandleIncBackupEx callback");
    return [obj](ErrCode errCode, const std::string backupExRetInfo) {
        auto proxy = ServiceClient::GetInstance();
        if (proxy == nullptr) {
            throw BError(BError::Codes::EXT_BROKEN_BACKUP_SA, std::generic_category().message(errno));
        }
        auto extensionPtr = obj.promote();
        if (extensionPtr == nullptr) {
            HILOGE("Ext extension handle have been released");
            return;
        }
        extensionPtr->OnBackupExFinish();
        if (extensionPtr->extension_ == nullptr) {
            HILOGE("Extension handle have been released");
            return;
        }
        if (extensionPtr->isExecAppDone_.load()) {
            HILOGE("Appdone has been executed for the current application");
            return;
        }
        extensionPtr->extension_->InvokeAppExtMethod(errCode, backupExRetInfo);
        if (errCode == ERR_OK) {
            extensionPtr->HandleIncBackupExSuccess(backupExRetInfo);
            return;
        }
        HILOGE("Call extension IncOnBackupEx failed, errInfo = %{public}s", backupExRetInfo.c_str());
        extensionPtr->FinishOnProcessTask();
        if (!backupExRetInfo.empty()) {
            std::string errInfo;
            BJsonUtil::BuildExtensionErrInfo(errInfo, errCode, backupExRetInfo);
            extensionPtr->AppResultReport(errInfo, BackupRestoreScenario::INCREMENTAL_BACKUP, errCode);
        }
        extensionPtr->AppIncrementalDone(errCode);
        extensionPtr->DoClear();
    };
}

void BackupExtExtension::ReportAppProcessInfo(const std::string processInfo, BackupRestoreScenario scenario)
{
    auto proxy = ServiceClient::GetInstance();
    if (proxy == nullptr) {
        HILOGE("Report app process error, proxy is empty");
        return;
    }
    HILOGI("Will notify backup sa process result");
    auto ret = proxy->ReportAppProcessInfo(processInfo, scenario);
    if (ret != ERR_OK) {
        HILOGE("Report app process error, ipc failed, ret:%{public}d", ret);
        return;
    }
}

ErrCode BackupExtExtension::StartOnProcessTaskThread(wptr<BackupExtExtension> obj, BackupRestoreScenario scenario)
{
    HILOGI("Begin Create onProcess Task Thread");
    // 会话复用时复位上一会话的停止标志，否则 onProcess 定时器与回调不再启动
    stopCallJsOnProcess_.store(false);
    onProcessTimeoutTimer_.Setup();
    isFirstCallOnProcess_.store(true);
    StartOnProcessTimeOutTimer(obj, scenario);
    SyncCallJsOnProcessTask(obj, scenario);
    if (isExecAppDone_.load()) {
        HILOGE("Call onProcess timeout, Current extension finished");
        return BError(BError::Codes::EXT_ABILITY_TIMEOUT);
    }
    callJsOnProcessThread_ = std::thread([obj, scenario]() {
        auto extPtr = obj.promote();
        if (extPtr == nullptr) {
            HILOGE("Create onProcess Task thread failed, extPtr is empty");
            return;
        }
        extPtr->ExecCallOnProcessTask(obj, scenario);
    });
    HILOGI("End Create onProcess Task End");
    return BError(BError::Codes::OK);
}

void BackupExtExtension::ExecCallOnProcessTask(wptr<BackupExtExtension> obj, BackupRestoreScenario scenario)
{
    HILOGI("Begin");
    isFirstCallOnProcess_.store(false);
    while (!stopCallJsOnProcess_.load()) {
        std::unique_lock<std::mutex> lock(onProcessLock_);
        execOnProcessCon_.wait_for(lock, std::chrono::seconds(BConstants::CALL_APP_ON_PROCESS_TIME_INTERVAL),
            [this] { return this->stopCallJsOnProcess_.load(); });
        if (stopCallJsOnProcess_.load()) {
            HILOGE("Current extension execute js onProcess method finished");
            return;
        }
        HILOGI("Continue call js method onProcess");
        StartOnProcessTimeOutTimer(obj, scenario);
        AsyncCallJsOnProcessTask(obj, scenario);
    }
    HILOGI("End");
}

void BackupExtExtension::OnBackupFinish()
{
    appStatistic_->onBackupSpend_.End();
}

void BackupExtExtension::OnBackupExFinish()
{
    appStatistic_->onBackupexSpend_.End();
}

void BackupExtExtension::OnRestoreFinish()
{
    appStatistic_->onRestoreSpend_.End();
}

void BackupExtExtension::OnRestoreExFinish()
{
    appStatistic_->onRestoreexSpend_.End();
}

void BackupExtExtension::DoBackupStart()
{
    appStatistic_->doBackupSpend_.Start();
}

void BackupExtExtension::DoBackupEnd()
{
    appStatistic_->doBackupSpend_.End();
}

void BackupExtExtension::AsyncCallJsOnProcessTask(wptr<BackupExtExtension> obj, BackupRestoreScenario scenario)
{
    HILOGI("Begin");
    if (stopCallJsOnProcess_.load()) {
        HILOGE("Current extension execute finished");
        return;
    }
    auto task = [obj, scenario]() {
        auto extPtr = obj.promote();
        if (extPtr == nullptr) {
            HILOGE("Async Call js onProcess error, extPtr is empty");
            return;
        }
        extPtr->SyncCallJsOnProcessTask(obj, scenario);
    };
    onProcessTaskPool_.AddTask([task]() { task(); });
    HILOGI("End");
}

void BackupExtExtension::SyncCallJsOnProcessTask(wptr<BackupExtExtension> obj, BackupRestoreScenario scenario)
{
    HILOGI("Begin");
    if (stopCallJsOnProcess_.load()) {
        HILOGE("Current extension execute finished");
        return;
    }
    auto callBack = ReportOnProcessResultCallback(obj, scenario);
    auto extenionPtr = obj.promote();
    if (extenionPtr == nullptr || extenionPtr->extension_ == nullptr) {
        HILOGE("Async call js onProcess failed, extenionPtr is empty");
        return;
    }
    ErrCode ret = extenionPtr->extension_->OnProcess(callBack);
    if (ret != ERR_OK) {
        HILOGE("Call OnProcess Failed, ret:%{public}d", ret);
        return;
    }
    HILOGI("End");
}

void BackupExtExtension::FinishOnProcessTask()
{
    HILOGI("Begin");
    std::unique_lock<std::mutex> lock(onProcessLock_);
    stopCallJsOnProcess_.store(true);
    isFirstCallOnProcess_.store(false);
    isExecAppDone_.store(false);
    onProcessTimeoutCnt_ = 0;
    execOnProcessCon_.notify_one();
    lock.unlock();
    if (callJsOnProcessThread_.joinable()) {
        callJsOnProcessThread_.join();
    }
    HILOGI("End");
}

void BackupExtExtension::StartOnProcessTimeOutTimer(wptr<BackupExtExtension> obj, BackupRestoreScenario scenario)
{
    HILOGI("Begin");
    if (stopCallJsOnProcess_.load()) {
        HILOGE("Current extension execute finished");
        return;
    }
    auto timeoutCallback = [obj, scenario]() {
        auto extPtr = obj.promote();
        if (extPtr == nullptr) {
            HILOGE("Start Create timeout callback failed, extPtr is empty");
            return;
        }
        extPtr->HandleOnProcessTimeout(scenario);
    };
    int timeout = isFirstCallOnProcess_.load() ? BConstants::FIRST_CALL_APP_ON_PROCESS_MAX_TIMEOUT :
                                                 BConstants::APP_ON_PROCESS_MAX_TIMEOUT;
    onProcessTimeoutTimerId_ = onProcessTimeoutTimer_.Register(timeoutCallback, timeout, true);
    HILOGI("End");
}

void BackupExtExtension::HandleOnProcessTimeout(BackupRestoreScenario scenario)
{
    if (stopCallJsOnProcess_.load()) {
        // 会话已结束，忽略迟到的超时回调，避免 AbortPreScan/AppDone 误伤新会话
        HILOGI("onProcess timeout callback ignored, session finished");
        return;
    }
    bool needTerminate = UpdateOnProcessTimeoutState();
    if (needTerminate) {
        AbortOnProcessTimeout(scenario);
        return;
    }
    HILOGE("Extension onProcess timeout, Increase cnt:%{public}d", onProcessTimeoutCnt_.load());
}

bool BackupExtExtension::UpdateOnProcessTimeoutState()
{
    std::unique_lock<std::mutex> lock(onProcessLock_);
    if (onProcessTimeoutCnt_.load() >= BConstants::APP_ON_PROCESS_TIMEOUT_MAX_COUNT ||
        isFirstCallOnProcess_.load()) {
        HILOGE("The extension invokes the onProcess for more than three times or the first invoking of the "
            "onProcess times out, timeoutCnt:%{public}d", onProcessTimeoutCnt_.load());
        stopCallJsOnProcess_.store(true);
        isFirstCallOnProcess_.store(false);
        isExecAppDone_.store(true);
        onProcessTimeoutCnt_ = 0;
        execOnProcessCon_.notify_one();
        return true;
    }
    onProcessTimeoutCnt_++;
    onProcessTimeout_.store(true);
    return false;
}

void BackupExtExtension::AbortOnProcessTimeout(BackupRestoreScenario scenario)
{
    if (scenario == BackupRestoreScenario::FULL_BACKUP || scenario == BackupRestoreScenario::FULL_RESTORE) {
        AbortPreScan();
        AppDone(BError(BError::Codes::EXT_ABILITY_TIMEOUT));
    } else if (scenario == BackupRestoreScenario::INCREMENTAL_BACKUP ||
        scenario == BackupRestoreScenario::INCREMENTAL_RESTORE) {
        AppIncrementalDone(BError(BError::Codes::EXT_ABILITY_TIMEOUT));
    }
}

void BackupExtExtension::CloseOnProcessTimeOutTimer()
{
    HILOGI("Begin");
    onProcessTimeoutTimer_.Unregister(onProcessTimeoutTimerId_);
    HILOGI("End");
}

void BackupExtExtension::AppIncrementalDone(ErrCode errCode)
{
    HILOGI("Begin");
    ReportAppStatistic("AppIncrementalDone", errCode);
    auto proxy = ServiceClient::GetInstance();
    if (proxy == nullptr) {
        HILOGE("Failed to obtain the ServiceClient handle");
        DoClear();
        return;
    }
    auto ret = proxy->AppIncrementalDone(errCode);
    if (ret != ERR_OK) {
        HILOGE("Failed to notify the app done. err = %{public}d", ret);
    }
    if (HandleGetExtOnRelease()) {
        HandleExtOnRelease(false, errCode);
    }
}

ErrCode BackupExtExtension::GetBackupInfo(std::string &result)
{
    auto obj = wptr<BackupExtExtension>(this);
    auto ptr = obj.promote();
    if (ptr == nullptr) {
        HILOGE("Failed to get ext extension.");
        return BError(BError::Codes::EXT_INVAL_ARG, "extension getBackupInfo exception").GetCode();
    }
    if (ptr->extension_ == nullptr) {
        HILOGE("Failed to get extension.");
        return BError(BError::Codes::EXT_INVAL_ARG, "extension getBackupInfo exception").GetCode();
    }
    // 回调可能被扩展长期保存，捕获 wptr 避免与 extension_ 形成引用环导致对象析构不掉
    auto callBackup = [obj](ErrCode errCode, const std::string result) {
        auto extensionPtr = obj.promote();
        if (extensionPtr == nullptr) {
            HILOGE("Failed to get ext extension.");
            return;
        }
        HILOGI("GetBackupInfo callBackup start. errCode = %{public}d, result = %{public}s", errCode, result.c_str());
        if (errCode == ERR_OK) {
            std::lock_guard<std::mutex> lock(extensionPtr->backupInfoMutex_);
            extensionPtr->backupInfo_ = result;
        }
    };
    auto ret = ptr->extension_->GetBackupInfo(callBackup);
    if (ret != ERR_OK) {
        HILOGE("Failed to get backupInfo. err = %{public}d", ret);
        return BError(BError::Codes::EXT_INVAL_ARG, "extension getBackupInfo exception").GetCode();
    }
    {
        std::lock_guard<std::mutex> lock(backupInfoMutex_);
        HILOGD("backupInfo = %s", backupInfo_.c_str());
        result = backupInfo_;
        backupInfo_.clear();
    }

    return ERR_OK;
}

ErrCode BackupExtExtension::UpdateFdSendRate(const std::string &bundleName, int32_t sendRate)
{
    try {
        HILOGI("Update SendRate, bundleName:%{public}s, sendRate:%{public}d", bundleName.c_str(), sendRate);
        VerifyCaller();
        // 与 WaitToSendFd 使用同一把锁读写 sendRate_，并在锁内通知，避免数据竞争与丢失唤醒
        std::lock_guard<std::mutex> lock(startSendMutex_);
        HILOGI("Update SendRate, bundleName:%{public}s, sendRate:%{public}d", bundleName.c_str(), sendRate);
        bundleName_ = bundleName;
        sendRate_ = sendRate;
        if (sendRate > 0) {
            appStatistic_->UpdateSendRateZeroSpend();
        } else {
            appStatistic_->sendRateZeroStart_ = TimeUtils::GetTimeUS();
        }
        startSendFdRateCon_.notify_all();
        return ERR_OK;
    } catch (...) {
        HILOGE("Failed to UpdateFdSendRate");
        return BError(BError::Codes::EXT_BROKEN_IPC).GetCode();
    }
}

ErrCode BackupExtExtension::UpdateDfxInfo(const DfxInfo &info)
{
    appStatistic_->SetUniqId(info.uniqId);
    appStatistic_->extConnectSpend_ = info.extConnectSpend;
    appStatistic_->appCaller_ = info.bundleName;
    appStatistic_->restoreStartBroadcast_ = info.broadcastInfo;
    appStatistic_->lastIncrementalTime_ = info.lastIncrementalTime;
    return ERR_OK;
}

bool BackupExtExtension::SetStagingPathProperties()
{
    struct stat curBundleStat {};
    if (lstat(BConstants::BUNDLE_BASE_DIR.c_str(), &curBundleStat) != 0) {
        HILOGE("Failed to lstat, err = %{public}d", errno);
        return false;
    }
    if (lchown(string(BConstants::PATH_BUNDLE_BACKUP_HOME).c_str(),
        curBundleStat.st_uid, curBundleStat.st_gid) != 0) {
        HILOGE("Failed to lchown, err = %{public}d", errno);
        return false;
    }
    if (lchown(string(BConstants::PATH_BUNDLE_BACKUP_HOME_EL1).c_str(),
        curBundleStat.st_uid, curBundleStat.st_gid) != 0) {
        HILOGE("Failed to lchown, err = %{public}d", errno);
        return false;
    }
    return true;
}

bool BackupExtExtension::IfAllowToBackupRestore()
{
    if (extension_ == nullptr) {
        HILOGE("Failed to handle backup, extension is nullptr");
        return false;
    }
    string usrConfig = extension_->GetUsrConfig();
    BJsonCachedEntity<BJsonEntityExtensionConfig> cachedEntity(usrConfig);
    auto cache = cachedEntity.Structuralize();
    if (!cache.GetAllowToBackupRestore()) {
        HILOGE("Application does not allow backup or restore");
        return false;
    }
    return true;
}

ErrCode BackupExtExtension::User0OnBackup()
{
    HITRACE_METER_NAME(HITRACE_TAG_FILEMANAGEMENT, __PRETTY_FUNCTION__);
    if (!IfAllowToBackupRestore()) {
        return BError(BError::Codes::EXT_FORBID_BACKUP_RESTORE, "Application does not allow backup or restore")
            .GetCode();
    }
    AsyncTaskUser0Backup();
    return ERR_OK;
}

void BackupExtExtension::AsyncTaskUser0Backup()
{
    HITRACE_METER_NAME(HITRACE_TAG_FILEMANAGEMENT, __PRETTY_FUNCTION__);
    auto task = [obj {wptr<BackupExtExtension>(this)}]() {
        auto ptr = obj.promote();
        BExcepUltils::BAssert(ptr, BError::Codes::EXT_BROKEN_FRAMEWORK, "Ext extension handle have been released");
        BExcepUltils::BAssert(ptr->extension_, BError::Codes::EXT_INVAL_ARG, "Extension handle have been released");
        const string config = ptr->extension_->GetUsrConfig();
        try {
            HILOGI("Do backup, start fwk timer begin.");
            bool isFwkStart;
            ptr->StartFwkTimer(isFwkStart);
            if (!isFwkStart) {
                HILOGE("Do backup, start fwk timer fail.");
                return;
            }
            HILOGI("Do backup, start fwk timer end.");
            BJsonCachedEntity<BJsonEntityExtensionConfig> cachedEntity(config);
            auto cache = cachedEntity.Structuralize();
            auto ret = ptr->User0DoBackup(cache);
            if (ret != ERR_OK) {
                HILOGE("User0DoBackup, err = %{public}d", ret);
                ptr->AppIncrementalDone(BError::GetCodeByErrno(ret));
            }
        } catch (const BError &e) {
            HILOGE("extension: AsyncTaskBackup error, err code:%{public}d", e.GetCode());
            ptr->AppIncrementalDone(e.GetCode());
        } catch (const exception &e) {
            HILOGE("Catched an unexpected low-level exception %{public}s", e.what());
            ptr->AppIncrementalDone(BError(BError::Codes::EXT_INVAL_ARG).GetCode());
        } catch (...) {
            HILOGE("Failed to restore the ext bundle");
            ptr->AppIncrementalDone(BError(BError::Codes::EXT_INVAL_ARG).GetCode());
        }
    };

    threadPool_.AddTask([task]() {
        try {
            task();
        } catch (...) {
            HILOGE("Failed to add task to thread pool");
        }
    });
}

void BackupExtExtension::DoUser0Backup(const BJsonEntityExtensionConfig &usrConfig)
{
    HITRACE_METER_NAME(HITRACE_TAG_FILEMANAGEMENT, __PRETTY_FUNCTION__);
    string path = string(BConstants::PATH_BUNDLE_BACKUP_HOME).append(BConstants::SA_BUNDLE_BACKUP_BACKUP);
    if (mkdir(path.data(), S_IRWXU) && errno != EEXIST) {
        throw BError(errno);
    }
    vector<string> includes = {};
    vector<string> excludes = {};
    GetScanDirList(includes, BConstants::INCLUDES, usrConfig);
    GetScanDirList(excludes, BConstants::EXCLUDES, usrConfig);
    auto task = [obj {wptr<BackupExtExtension>(this)}, includes, excludes]() {
        auto ptr = obj.promote();
        BExcepUltils::BAssert(ptr, BError::Codes::EXT_BROKEN_FRAMEWORK, "Ext extension handle have been released");
        try {
            auto [bigFile, smallFile] = BDir::GetBackupList(includes, excludes);
            vector<struct ReportFileInfo> allFiles;
            vector<struct ReportFileInfo> smallFiles;
            vector<struct ReportFileInfo> bigFiles;
            BDir::GetUser0FileStat(move(bigFile), move(smallFile), allFiles, smallFiles, bigFiles);
            auto ret = ptr->DoIncrementalBackup(allFiles, smallFiles, bigFiles);
            ptr->AppIncrementalDone(ret);
            HILOGI("User0 backup app done %{public}d", ret);
        } catch (const BError &e) {
            ptr->AppIncrementalDone(e.GetCode());
        } catch (const exception &e) {
            ptr->AppIncrementalDone(BError(BError::Codes::EXT_INVAL_ARG).GetCode());
        } catch (...) {
            HILOGE("Failed to restore the ext bundle");
            ptr->AppIncrementalDone(BError(BError::Codes::EXT_INVAL_ARG).GetCode());
        }
    };

    threadPool_.AddTask([task]() {
        try {
            task();
        } catch (...) {
            HILOGE("Failed to add task to thread pool");
        }
    });
}

int BackupExtExtension::User0DoBackup(const BJsonEntityExtensionConfig &usrConfig)
{
    HITRACE_METER_NAME(HITRACE_TAG_FILEMANAGEMENT, __PRETTY_FUNCTION__);
    HILOGI("Start Do User0Backup");
    if (extension_ == nullptr) {
        HILOGE("Failed to do backup, extension is nullptr");
        return BError(BError::Codes::EXT_INVAL_ARG);
    }
    if (extension_->GetExtensionAction() != BConstants::ExtensionAction::BACKUP) {
        return EPERM;
    }
    DoUser0Backup(usrConfig);
    return ERR_OK;
}

void BackupExtExtension::UpdateFileStat(std::string filePath, uint64_t fileSize)
{
    std::lock_guard<std::mutex> lock(updateFileStatLock_);
    appStatistic_->UpdateFileDist(ExtractFileExt(filePath), fileSize);
    uint32_t dirDepth = 0;
    const char* pstr = filePath.c_str();
    char pre = '-';
    uint32_t pathLen = filePath.size();
    for (uint32_t i = 0; i < pathLen; i++) {
        if (pstr[i] == '/' && pre != '/') {
            dirDepth++;
        }
        pre = pstr[i];
    }
    if (dirDepth > appStatistic_->dirDepth_) {
        appStatistic_->dirDepth_ = dirDepth;
    }
}

/**
 * 获取增量的大文件的信息
 */
TarMap BackupExtExtension::GetIncrmentBigInfos(const vector<struct ReportFileInfo> &files)
{
    auto getStringHash = [](const TarMap &tarMap, const string &str) -> string {
        ostringstream strHex;
        strHex << hex;

        hash<string> strHash;
        size_t szHash = strHash(str);
        strHex << setfill('0') << setw(BConstants::BIG_FILE_NAME_SIZE) << szHash;
        string name = strHex.str();
        for (int i = 0; tarMap.find(name) != tarMap.end(); ++i, strHex.str("")) {
            szHash = strHash(str + to_string(i));
            strHex << setfill('0') << setw(BConstants::BIG_FILE_NAME_SIZE) << szHash;
            name = strHex.str();
        }

        return name;
    };

    TarMap bigFiles;
    for (const auto &item : files) {
        if (item.filePath.empty()) {
            HILOGE("Skip incremental big file with empty path");
            continue;
        }
        struct stat sta = {};
        if (stat(item.filePath.c_str(), &sta) != 0) {
            HILOGE("Failed to stat file %{public}s, err = %{public}d", item.filePath.c_str(), errno);
            throw errno;
        }
        appStatistic_->bigFileSize_ += static_cast<uint64_t>(sta.st_size);
        UpdateFileStat(item.filePath, sta.st_size);
        uint64_t hashStart = static_cast<uint64_t>(TimeUtils::GetTimeUS());
        string md5Name = getStringHash(bigFiles, item.filePath);
        appStatistic_->hashSpendUS_ += TimeUtils::GetSpendUS(hashStart);
        if (!md5Name.empty()) {
            bigFiles.emplace(md5Name, make_tuple(item.filePath, sta, true));
        }
    }

    return bigFiles;
}

int BackupExtExtension::DoIncrementalBackupTask(UniqueFd incrementalFd, UniqueFd manifestFd)
{
    auto start = std::chrono::system_clock::now();
    vector<struct ReportFileInfo> allFiles;
    vector<struct ReportFileInfo> smallFiles;
    vector<struct ReportFileInfo> bigFiles;
    appStatistic_->doBackupSpend_.Start();
    FillFileInfos(move(incrementalFd), move(manifestFd), allFiles, smallFiles, bigFiles);
    auto ret = DoIncrementalBackup(allFiles, smallFiles, bigFiles);
    appStatistic_->doBackupSpend_.End();
    if (ret == ERR_OK) {
        auto end = std::chrono::system_clock::now();
        auto cost = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
        if (cost >= BConstants::MAX_TIME_COST) {
            std::stringstream ss;
            ss << R"("spendTime": )"<< cost << R"(ms, "totalFiles": )" << allFiles.size() << R"(, "smallFiles": )"
                << smallFiles.size() << R"(, "bigFiles": )" << bigFiles.size();
            AppRadar::Info info(bundleName_, "", ss.str());
            AppRadar::GetInstance().RecordBackupFuncRes(info, "BackupExtExtension::DoIncrementalBackupTask",
                AppRadar::GetInstance().GetUserId(), BizStageBackup::BIZ_STAGE_DO_BACKUP, static_cast<int32_t>(ret));
        }
    }
    return ret;
}

void BackupExtExtension::AsyncTaskDoIncrementalBackup(UniqueFd incrementalFd, UniqueFd manifestFd)
{
    HILOGI("Do IncrementalBackup, start fwk timer begin.");
    bool isFwkStart;
    StartFwkTimer(isFwkStart);
    if (!isFwkStart) {
        HILOGE("Do IncrementalBackup, start fwk timer fail.");
        return;
    }
    HILOGI("Do IncrementalBackup, start fwk timer end.");
    int incrementalFdDup = dup(incrementalFd);
    int manifestFdDup = dup(manifestFd);
    if (incrementalFdDup < 0) {
        throw BError(BError::Codes::EXT_INVAL_ARG, "dup failed");
    }
    fdsan_exchange_owner_tag(incrementalFdDup, 0, BConstants::FDSAN_EXT_TAG);
    fdsan_exchange_owner_tag(manifestFdDup, 0, BConstants::FDSAN_EXT_TAG);
    auto task = [obj {wptr<BackupExtExtension>(this)}, manifestFdDup, incrementalFdDup]() {
        auto ptr = obj.promote();
        BExcepUltils::BAssert(ptr, BError::Codes::EXT_BROKEN_FRAMEWORK, "Ext extension handle have been released");
        try {
            UniqueFd incrementalDupFd(dup(incrementalFdDup));
            UniqueFd manifestDupFd(dup(manifestFdDup));
            if (incrementalDupFd < 0) {
                throw BError(BError::Codes::EXT_INVAL_ARG, "dup failed");
            }
            fdsan_close_with_tag(incrementalFdDup, BConstants::FDSAN_EXT_TAG);
            fdsan_close_with_tag(manifestFdDup, BConstants::FDSAN_EXT_TAG);
            auto ret = ptr->DoIncrementalBackupTask(move(incrementalDupFd), move(manifestDupFd));
            ptr->AppIncrementalDone(ret);
            HILOGI("Incremental backup app done %{public}d", ret);
        } catch (const BError &e) {
            ptr->AppIncrementalDone(e.GetCode());
        } catch (const exception &e) {
            HILOGE("Catched an unexpected low-level exception %{public}s", e.what());
            ptr->AppIncrementalDone(BError(BError::Codes::EXT_INVAL_ARG).GetCode());
        } catch (...) {
            HILOGE("Failed to restore the ext bundle");
            ptr->AppIncrementalDone(BError(BError::Codes::EXT_INVAL_ARG).GetCode());
        }
    };

    threadPool_.AddTask([task]() {
        try {
            task();
        } catch (...) {
            HILOGE("Failed to add task to thread pool");
        }
    });
}

void BackupExtExtension::AsyncTaskOnIncrementalBackup()
{
    auto task = [obj {wptr<BackupExtExtension>(this)}]() {
        auto ptr = obj.promote();
        BExcepUltils::BAssert(ptr, BError::Codes::EXT_BROKEN_FRAMEWORK, "Ext extension handle have been released");
        BExcepUltils::BAssert(ptr->extension_, BError::Codes::EXT_INVAL_ARG, "Extension handle have been released");
        try {
            if ((ptr->StartOnProcessTaskThread(obj, BackupRestoreScenario::INCREMENTAL_BACKUP)) != ERR_OK) {
                HILOGE("Call onProcess result is timeout");
                return;
            }
            auto callBackup = ptr->IncOnBackupCallback(obj);
            auto callBackupEx = ptr->IncOnBackupExCallback(obj);
            ptr->UpdateOnStartTime();
            ErrCode err = ptr->extension_->OnBackup(callBackup, callBackupEx);
            if (err != ERR_OK) {
                HILOGE("OnBackup done, err = %{public}d", err);
                ptr->AppIncrementalDone(BError::GetCodeByErrno(err));
            }
        } catch (const BError &e) {
            ptr->AppIncrementalDone(e.GetCode());
        } catch (const exception &e) {
            HILOGE("Catched an unexpected low-level exception %{public}s", e.what());
            ptr->AppIncrementalDone(BError(BError::Codes::EXT_INVAL_ARG).GetCode());
        } catch (...) {
            HILOGE("Failed to restore the ext bundle");
            ptr->AppIncrementalDone(BError(BError::Codes::EXT_INVAL_ARG).GetCode());
        }
    };

    threadPool_.AddTask([task]() {
        try {
            task();
        } catch (...) {
            HILOGE("Failed to add task to thread pool");
        }
    });
}

static string GetIncrmentPartName()
{
    auto now = chrono::system_clock::now();
    auto duration = now.time_since_epoch();
    auto milliseconds = chrono::duration_cast<chrono::milliseconds>(duration);

    return to_string(milliseconds.count()) + "_part";
}

void BackupExtExtension::UpdateTarStat(uint64_t tarFileSize)
{
    appStatistic_->tarFileCount_++;
    appStatistic_->tarFileSize_ += tarFileSize;
}

void BackupExtExtension::IncrementalPacket(const vector<struct ReportFileInfo> &infos, TarMap &tar,
    sptr<IService> proxy)
{
    HILOGI("IncrementalPacket begin, infos count: %{public}zu", infos.size());
    string path = string(BConstants::PATH_BUNDLE_BACKUP_HOME).append(BConstants::SA_BUNDLE_BACKUP_BACKUP);
    uint64_t totalSize = 0;
    uint32_t fileCount = 0;
    // packFiles 改为 vector<pair<物理路径, restorePath>>,
    // 替代了原来仅存物理路径的 vector<string>, 使得 tar 打包时能获取 restorePath.
    vector<pair<string, string>> packFiles;
    vector<struct ReportFileInfo> tarInfos;
    TarFile::GetInstance().SetPacketMode(true); // 设置下打包模式
    auto startTime = std::chrono::system_clock::now();
    int fdNum = 0;
    string partName = GetIncrmentPartName();
    auto reportCb = ReportErrFileByProc(wptr<BackupExtExtension> {this}, curScenario_);
    uint64_t tarStart = static_cast<uint64_t>(TimeUtils::GetTimeMS());
    for (const auto &small : infos) {
        appStatistic_->smallFileSize_ += small.size;
        UpdateFileStat(small.filePath, small.size);
        totalSize += static_cast<uint64_t>(small.size);
        fileCount += 1;
        packFiles.emplace_back(small.filePath, small.restorePath);
        tarInfos.emplace_back(small);
        if (totalSize >= BConstants::DEFAULT_SLICE_SIZE || fileCount >= BConstants::MAX_FILE_COUNT) {
            TarMap tarMap {};
            // 传入 pair 向量, 内部遍历时将 restorePath 传给 TraversalFile → AddFile
            TarFile::GetInstance().Packet(packFiles, partName, path, tarMap, reportCb);
            UpdateTarStat(TarFile::GetInstance().GetTarFileSize());
            tar.insert(tarMap.begin(), tarMap.end());
            // 执行tar包回传功能
            WaitToSendFd(startTime, fdNum);
            IncrementalTarFileReady(tarMap, tarInfos, proxy);
            totalSize = 0;
            fileCount = 0;
            packFiles.clear();
            tarInfos.clear();
            fdNum += BConstants::FILE_AND_MANIFEST_FD_COUNT;
            RefreshTimeInfo(startTime, fdNum);
        }
    }
    if (fileCount > 0) {
        // 打包回传
        TarMap tarMap {};
        TarFile::GetInstance().Packet(packFiles, partName, path, tarMap, reportCb);
        UpdateTarStat(TarFile::GetInstance().GetTarFileSize());
        IncrementalTarFileReady(tarMap, tarInfos, proxy);
        fdNum = 1;
        WaitToSendFd(startTime, fdNum);
        tar.insert(tarMap.begin(), tarMap.end());
        packFiles.clear();
        tarInfos.clear();
        RefreshTimeInfo(startTime, fdNum);
    }
    appStatistic_->tarSpend_ = TimeUtils::GetSpendMS(tarStart);
}

int BackupExtExtension::DoIncrementalBackup(const vector<struct ReportFileInfo> &allFiles,
                                            const vector<struct ReportFileInfo> &smallFiles,
                                            const vector<struct ReportFileInfo> &bigFiles)
{
    HILOGI("Do increment backup begin");
    if (extension_ == nullptr) {
        HILOGE("Failed to do incremental backup, extension is nullptr");
        throw BError(BError::Codes::EXT_INVAL_ARG, "Extension is nullptr");
    }
    if (extension_->GetExtensionAction() != BConstants::ExtensionAction::BACKUP) {
        return EPERM;
    }
    string path = string(BConstants::PATH_BUNDLE_BACKUP_HOME).append(BConstants::SA_BUNDLE_BACKUP_BACKUP);
    if (mkdir(path.data(), S_IRWXU) && errno != EEXIST) {
        throw BError(errno);
    }
    auto proxy = ServiceClient::GetInstance();
    if (proxy == nullptr) {
        throw BError(BError::Codes::EXT_BROKEN_BACKUP_SA, std::generic_category().message(errno));
    }
    // 获取增量文件和全量数据
    if (smallFiles.empty() && bigFiles.empty()) {
        // 没有增量，则不需要上传
        TarMap tMap;
        ErrCode err = IncrementalAllFileReady(tMap, allFiles, proxy);
        HILOGI("Do increment backup, IncrementalAllFileReady end, file empty");
        return err;
    }
    // tar包数据
    TarMap tarMap;
    IncrementalPacket(smallFiles, tarMap, proxy);
    HILOGI("Do increment backup, IncrementalPacket end");
    // 最后回传大文件
    TarMap bigMap = GetIncrmentBigInfos(bigFiles);
    IncrementalBigFileReady(bigMap, bigFiles, proxy);
    HILOGI("Do increment backup, IncrementalBigFileReady end");
    bigMap.insert(tarMap.begin(), tarMap.end());
    // 回传manage.json和全量文件
    ErrCode err = IncrementalAllFileReady(bigMap, allFiles, proxy);
    HILOGI("End, bigFiles num:%{public}zu, smallFiles num:%{public}zu, allFiles num:%{public}zu", bigFiles.size(),
        smallFiles.size(), allFiles.size());
    return err;
}

std::function<void(ErrCode, std::string)> BackupExtExtension::ReportOnProcessResultCallback(
    wptr<BackupExtExtension> obj, BackupRestoreScenario scenario)
{
    return [obj, scenario](ErrCode errCode, const std::string processInfo) {
        auto extPtr = obj.promote();
        if (extPtr == nullptr) {
            HILOGE("Async call js onPreocess callback failed, exPtr is empty");
            return;
        }
        if (extPtr->onProcessTimeout_.load()) {
            HILOGE("The result of invoking onProcess is timeout.");
            extPtr->onProcessTimeout_.store(false);
            return;
        }
        extPtr->CloseOnProcessTimeOutTimer();
        extPtr->isFirstCallOnProcess_.store(false);
        extPtr->onProcessTimeout_.store(false);
        {
            std::unique_lock<std::mutex> lock(extPtr->onProcessLock_);
            if (extPtr->onProcessTimeoutCnt_.load() > 0) {
                extPtr->onProcessTimeoutCnt_ = 0;
                HILOGI("onProcess execute success, reset onProcessTimeoutCnt");
            }
        }
        if (processInfo.size() == 0) {
            HILOGE("Current extension has no js method named onProcess.");
            std::unique_lock<std::mutex> lock(extPtr->onProcessLock_);
            extPtr->isFirstCallOnProcess_.store(false);
            extPtr->stopCallJsOnProcess_.store(true);
            extPtr->execOnProcessCon_.notify_one();
            lock.unlock();
            return;
        }
        std::string processInfoJsonStr;
        BJsonUtil::BuildOnProcessRetInfo(processInfoJsonStr, processInfo);
        auto task = [obj, scenario, processInfoJsonStr]() {
            auto reportExtPtr = obj.promote();
            if (reportExtPtr == nullptr) {
                HILOGE("Report onProcess Result error, reportExtPtr is empty");
                return;
            }
            reportExtPtr->ReportAppProcessInfo(processInfoJsonStr, scenario);
        };
        extPtr->reportOnProcessRetPool_.AddTask([task]() { task(); });
    };
}

std::unordered_map<std::string, std::string> BackupExtExtension::BuildCompatibleDirMapping()
{
    std::unordered_map<std::string, std::string> mapping;
    if (extension_ == nullptr) {
        return mapping;
    }
    auto configStr = extension_->GetUsrConfig();
    if (configStr.empty()) {
        return mapping;
    }
    BJsonCachedEntity<BJsonEntityExtensionConfig> cachedEntity(configStr);
    auto cache = cachedEntity.Structuralize();
    auto dirMapping = cache.GetCompatibleDirMapping();
    auto includes = cache.GetIncludes();
    if (dirMapping.empty() || compatibleDirs_.empty() || includes.empty()) {
        return mapping;
    }
    // 仅当 restoreDir 同时存在于 includes 和 compatibleDirs_ 时才启用映射
    std::set<std::string> includeSet(includes.begin(), includes.end());
    for (const auto &item : dirMapping) {
        const std::string &restoreDir = item.first;
        const std::string &backupDir = item.second;
        // 安全校验: 防止路径遍历
        if (!BDir::IsFilePathValid(restoreDir) || !BDir::IsFilePathValid(backupDir)) {
            HILOGE("compatDirMapping contains invalid path, restoreDir=%{public}s, backupDir=%{public}s",
                   GetAnonyPath(restoreDir).c_str(), GetAnonyPath(backupDir).c_str());
            continue;
        }
        if (compatibleDirs_.find(restoreDir) != compatibleDirs_.end() &&
            includeSet.find(restoreDir) != includeSet.end()) {
            std::string normalizedBackupDir = StringUtils::RemoveLeadingSlash(backupDir);
            std::string normalizedRestoreDir = StringUtils::RemoveLeadingSlash(restoreDir);
            mapping.emplace(normalizedBackupDir, normalizedRestoreDir);
            HILOGI("compatDir enabled, backupDir=%{public}s, restoreDir=%{public}s",
                   GetAnonyPath(normalizedBackupDir).c_str(), GetAnonyPath(normalizedRestoreDir).c_str());
        }
    }
    HILOGI("compatDirMapping size=%{public}zu", mapping.size());
    return mapping;
}

std::string BackupExtExtension::MapPathWithCompatDir(const std::string &filePath, bool isDir) const
{
    std::string normalizedPath = filePath;
    if (isDir && !normalizedPath.empty() && normalizedPath.back() != '/') {
        normalizedPath += '/';
    }
    for (const auto &mapEntry : compatDirMapping_) {
        const std::string &backupDir = mapEntry.first;
        const std::string &restoreDir = mapEntry.second;
        // 前缀不匹配, 跳过
        if (normalizedPath.compare(0, backupDir.length(), backupDir) != 0) {
            continue;
        }
        // backupDir 末尾带 '/', 前缀已包含分隔符, 匹配成功
        // 需保证 restoreDir 末尾也有 '/', 否则拼接后缺少分隔符
        if (!backupDir.empty() && backupDir.back() == '/') {
            if (!restoreDir.empty() && restoreDir.back() != '/') {
                return restoreDir + '/' + normalizedPath.substr(backupDir.length());
            }
            return restoreDir + normalizedPath.substr(backupDir.length());
        }
        // backupDir 末尾不带 '/', filePath 精确匹配 backupDir, 匹配成功
        if (normalizedPath.length() == backupDir.length()) {
            return restoreDir + normalizedPath.substr(backupDir.length());
        }
        // backupDir 末尾不带 '/', 紧跟分隔符 '/', 匹配成功
        if (normalizedPath[backupDir.length()] == '/') {
            return restoreDir + normalizedPath.substr(backupDir.length());
        }
        // 前缀匹配但边界不对, 跳过 (如 "/bak/p1" 误匹配 "/bak/p12/file.txt")
    }
    return filePath;
}

void BackupExtExtension::ApplyRestorePathMapping(
    unordered_map<string, struct ReportFileInfo> &localFilesInfo)
{
    if (compatDirMapping_.empty() || localFilesInfo.empty()) {
        return;
    }
    std::vector<std::pair<std::string, struct ReportFileInfo>> remappedEntries;
    for (auto it = localFilesInfo.begin(); it != localFilesInfo.end();) {
        std::string restorePath = MapPathWithCompatDir(it->first, it->second.isDir);
        if (restorePath != it->first) {
            it->second.restorePath = restorePath;
            remappedEntries.emplace_back(std::move(restorePath), std::move(it->second));
            it = localFilesInfo.erase(it);
        } else {
            ++it;
        }
    }
    for (auto &entry : remappedEntries) {
        auto [iter, inserted] = localFilesInfo.emplace(std::move(entry.first), std::move(entry.second));
        if (!inserted) {
            HILOGE("ApplyRestorePathMapping key conflict, restorePath=%{public}s", GetAnonyPath(iter->first).c_str());
        }
    }
}

void BackupExtExtension::FillFileInfosWithoutCmp(vector<struct ReportFileInfo> &allFiles,
                                                 vector<struct ReportFileInfo> &smallFiles,
                                                 vector<struct ReportFileInfo> &bigFiles,
                                                 UniqueFd incrementalFd)
{
    // restorePath 映射: 在每个 batch 读取后调用 ApplyRestorePathMapping,
    // 将兼容目录下的文件记录上 restorePath.
    HILOGI("Fill file info without cmp begin");
    BReportEntity storageRp(move(incrementalFd));
    unordered_map<string, struct ReportFileInfo> localFilesInfo;
    while (storageRp.GetStorageReportInfos(localFilesInfo)) {
        // 对刚读出的这批文件做兼容路径映射
        ApplyRestorePathMapping(localFilesInfo);
        for (auto localIter = localFilesInfo.begin(); localIter != localFilesInfo.end(); ++localIter) {
            const string &path = localIter->second.filePath;
            if (path.empty()) {
                HILOGE("GetStorageReportInfos failed");
                continue;
            }
            if (localIter->second.isIncremental && localIter->second.isDir) {
                smallFiles.emplace_back(localIter->second);
            }
            if (localIter->second.isDir) {
                allFiles.emplace_back(localIter->second);
                continue;
            }
            auto [res, fileHash] = BackupFileHash::HashWithSHA256(path);
            if (fileHash.empty()) {
                HILOGE("Do hash err, fileHash is empty, path: %{public}s", GetAnonyPath(path).c_str());
                continue;
            }
            localIter->second.hash = fileHash;
            if (ExtractFileExt(path) == "tar") {
                localIter->second.userTar = 1; // 1: default value, means true
            }
            // 此时 localIter->second.restorePath 已被 ApplyRestorePathMapping 设置
            allFiles.emplace_back(localIter->second);
            if (!localIter->second.isIncremental) {
                HILOGE("It's not incre, no need record %{public}s", GetAnonyPath(path).c_str());
                continue;
            }
            if (localIter->second.size <= BConstants::BIG_FILE_BOUNDARY) {
                smallFiles.emplace_back(localIter->second);
                continue;
            }
            bigFiles.emplace_back(localIter->second);
        }
        localFilesInfo.clear();
    }
}

void BackupExtExtension::FillFileInfosWithCmp(vector<struct ReportFileInfo> &allFiles,
                                              vector<struct ReportFileInfo> &smallFiles,
                                              vector<struct ReportFileInfo> &bigFiles,
                                              const unordered_map<string, struct ReportFileInfo> &cloudFiles,
                                              UniqueFd incrementalFd)
{
    HILOGI("Fill file info with cmp begin");
    BReportEntity storageRp(move(incrementalFd));
    unordered_map<string, struct ReportFileInfo> localFilesInfo;
    while (storageRp.GetStorageReportInfos(localFilesInfo)) {
        ApplyRestorePathMapping(localFilesInfo);
        CompareFiles(allFiles, smallFiles, bigFiles, cloudFiles, localFilesInfo);
        localFilesInfo.clear();
    }
}

void BackupExtExtension::CompareFiles(vector<struct ReportFileInfo> &allFiles,
                                      vector<struct ReportFileInfo> &smallFiles,
                                      vector<struct ReportFileInfo> &bigFiles,
                                      const unordered_map<string, struct ReportFileInfo> &cloudFiles,
                                      unordered_map<string, struct ReportFileInfo> &localFilesInfo)
{
    for (auto localIter = localFilesInfo.begin(); localIter != localFilesInfo.end(); ++localIter) {
        // 进行文件对比, 当后续使用 isUserTar 字段时需注意 字段解析函数
        const string &path = localIter->second.filePath;
        if (path.empty()) {
            HILOGE("GetStorageReportInfos failed");
            continue;
        }
        // 使用 map key 查找 cloudFiles, 因为兼容文件的 key 已被 ApplyRestorePathMapping 改写为 restorePath,
        // 而 cloud manifest 的 column 0 也存的是 restorePath(由 WriteFile 写入). 两者 key 一致才能匹配.
        auto it = cloudFiles.find(localIter->first);
        bool isExist = (it != cloudFiles.end());
        if (localIter->second.isIncremental && !isExist && localIter->second.isDir) {
            smallFiles.emplace_back(localIter->second);
        }
        if (localIter->second.isDir) {
            allFiles.emplace_back(localIter->second);
            continue;
        }
        bool isChange = !(isExist && localIter->second.size == it->second.size &&
            localIter->second.mtime == it->second.mtime);
        if (isChange) {
            auto [res, fileHash] = BackupFileHash::HashWithSHA256(path);
            if (fileHash.empty()) {
                HILOGE("Do hash err, fileHash is empty");
                continue;
            }
            localIter->second.hash = fileHash;
        } else {
            localIter->second.hash = it->second.hash;
        }

        if (ExtractFileExt(path) == "tar") {
            localIter->second.userTar = 1; // 1: default value, means true
        }

        allFiles.emplace_back(localIter->second);
        if (localIter->second.isIncremental && (!isExist ||
            it->second.hash != localIter->second.hash)) {
            // 在云空间简报里不存在或者hash不一致
            if (localIter->second.size <= BConstants::BIG_FILE_BOUNDARY) {
                smallFiles.emplace_back(localIter->second);
                continue;
            }
            bigFiles.emplace_back(localIter->second);
        }
    }
}

bool BackupExtExtension::IfCloudSpecialRestore(string tarName)
{
    unordered_map<string, struct ReportFileInfo> result;
    GetTarIncludes(tarName, result);
    if (result.empty()) {
        HILOGI("is not CloudSpecialRestore");
        return false;
    }
    HILOGI("is CloudSpecialRestore");
    return true;
}

ErrCode BackupExtExtension::CloudSpecialRestore(string tarName, string untarPath, off_t tarFileSize)
{
    unordered_map<string, struct ReportFileInfo> result;
    GetTarIncludes(tarName, result);
    if (isDebug_) {
        FillEndFileInfos(untarPath, result);
    }
    auto unPacketRes = UntarFile::GetInstance().IncrementalUnPacket(tarName, untarPath, result);
    ErrCode err = ERR_OK;
    err = std::get<FIRST_PARAM>(unPacketRes);
    DealIncreUnPacketResult(tarFileSize, tarName, unPacketRes);
    HILOGI("Application recovered successfully, package path is %{public}s", tarName.c_str());
    DeleteBackupIncrementalTars(tarName);
    return err;
}

void BackupExtExtension::RmBigFileReportForSpecialCloneCloud(const std::string &srcFileName)
{
    // 删除大文件的rp文件
    string reportFileName = GetReportFileName(srcFileName);
    std::unique_lock<std::mutex> lock(reportHashLock_);
    if (reportHashSrcPathMap_.empty()) {
        if (!RemoveFile(reportFileName)) {
            HILOGE("Failed to delete backup report %{public}s, err = %{public}d",
                GetAnonyPath(reportFileName).c_str(), errno);
        }
        return;
    }
    auto iter = reportHashSrcPathMap_.find(srcFileName);
    if (iter == reportHashSrcPathMap_.end()) {
        if (!RemoveFile(reportFileName)) {
            HILOGE("Failed to remove cuurent file report %{public}s, err = %{public}d",
                GetAnonyPath(reportFileName).c_str(), errno);
        }
        return;
    }
    std::string reportHashFilePath = iter->second;
    HILOGI("Will remove current reportHashFile, reportHashFilePath:%{public}s",
        GetAnonyPath(reportHashFilePath).c_str());
    if (!RemoveFile(reportHashFilePath)) {
        HILOGE("Failed to delete backup report %{public}s, err = %{public}d",
            GetAnonyPath(reportHashFilePath).c_str(), errno);
    }
    reportHashSrcPathMap_.erase(iter);
}

void BackupExtExtension::ScanAllDirsTask(const string &config, const PreScanResult &preScan)
{
    int64_t totalSize = 0;
    BJsonCachedEntity<BJsonEntityExtensionConfig> cachedEntity(config);
    auto cache = cachedEntity.Structuralize();
    DoBackupStart();
    int32_t err = ScanAllDirs(cache, totalSize, preScan);
    if (err != ERR_OK) {
        throw BError(BError::Codes::EXT_INVAL_ARG, "Failed to mkdir");
    }
    if (!RefreshDataSize(totalSize)) {
        throw BError(BError::Codes::EXT_INVAL_ARG, "Failed to RefreshDataSize");
    }
    bool isFwkStart;
    StartFwkTimer(isFwkStart);
    if (!isFwkStart) {
        HILOGE("Do backup, start fwk timer fail.");
        throw BError(BError::Codes::EXT_TIMER_ERROR, "Failed to start fwkTimer");
    }
}

void BackupExtExtension::AsyncDoBackup()
{
    // 预扫描结束到阶段2上报开始之间由预上报消费者继续上报；DoBackupTask 开始前通知其退出，
    // 消费者退出后由同池排队的 DoBackupTask 接管队列，避免上报空窗
    StopPreScanReport();
    auto dobackupTask = [obj {wptr<BackupExtExtension>(this)}]() {
        auto ptr = obj.promote();
        if (ptr == nullptr) {
            HILOGE("AsyncDoBackup: Ext extension handle have been released");
            return;
        }
        // 预上报消费者已退出（同池串行），恢复阶段2上报的限速
        ptr->sendRateAbort_.store(false);
        try {
            ptr->DoBackupTask();
            ptr->DoClear();
        } catch (...) {
            HILOGE("AsyncDoBackup: failed to do backup task");
            // 保证会话状态收尾，避免下一次备份在 WaitForPreviousSession 永久等待
            ptr->AppDone(BError(BError::Codes::EXT_INVAL_ARG).GetCode());
        }
    };
    doBackupPool_.AddTask([dobackupTask = std::move(dobackupTask)]() {
        try {
            dobackupTask();
        } catch (...) {
            HILOGE("Failed to add task to thread pool");
        }
    });
}

ErrCode BackupExtExtension::ReportBatchFiles(std::vector<std::shared_ptr<IFileInfo>> &tmpFiles,
    std::vector<std::shared_ptr<IFileInfo>> &allFiles)
{
    ErrCode subRet = ReportAppFileReadys(tmpFiles);
    allFiles.insert(allFiles.end(), tmpFiles.begin(), tmpFiles.end());
    if (subRet != ERR_OK) {
        HILOGE("report files ready fail, err=%{public}d", subRet);
        return static_cast<int>(BError::Codes::EXT_REPORT_FILE_READY_FAIL);
    }
    return ERR_OK;
}

int BackupExtExtension::ReportBackupFile(const std::shared_ptr<IFileInfo> &fileInfo,
                                         bool supportWithoutTar,
                                         int &fdNum,
                                         std::vector<std::shared_ptr<IFileInfo>> &allFiles,
                                         std::vector<std::shared_ptr<IFileInfo>> &tmpFiles)
{
    if (supportWithoutTar && !fileInfo->isAncoFile_) {
        tmpFiles.push_back(fileInfo);
        int ret = ERR_OK;
        if (tmpFiles.size() == static_cast<size_t>(GetBatchSize())) {
            FlushBackupBatch(supportWithoutTar, allFiles, tmpFiles, ret);
        }
        fdNum++;
        return ret;
    }

    ErrCode subRet = ReportAppFileReady(fileInfo, fdNum);
    if (ExtRuntimeConfig::GetInstance().IsSkipErrno(subRet)) {
        // 打开失败且命中跳过策略：不计入备份清单，也不作为失败上报
        subRet = ERR_OK;
    } else {
        allFiles.push_back(fileInfo);
        DoAppendFiles(std::vector<std::shared_ptr<IFileInfo>> {fileInfo}, supportWithoutTar);
    }
    if (subRet != ERR_OK) { // 后续错误码上报DFX
        HILOGE("report file ready fail, path=%{public}s, err=%{public}d",
            GetAnonyPath(fileInfo->filePath_).c_str(), subRet);
        return static_cast<int>(BError::Codes::EXT_REPORT_FILE_READY_FAIL);
    }
    return ERR_OK;
}

void BackupExtExtension::FlushBackupBatch(bool supportWithoutTar,
                                          std::vector<std::shared_ptr<IFileInfo>> &allFiles,
                                          std::vector<std::shared_ptr<IFileInfo>> &tmpFiles,
                                          int &ret)
{
    if (supportWithoutTar && !tmpFiles.empty()) {
        int batchRet = ReportBatchFiles(tmpFiles, allFiles);
        DoAppendFiles(tmpFiles, supportWithoutTar);
        tmpFiles.clear();
        // 批量上报成功时不能覆盖之前已经记录的失败码
        if (batchRet != ERR_OK) {
            ret = batchRet;
        }
    }
}

int BackupExtExtension::DoBackupTaskCore(std::vector<std::shared_ptr<IFileInfo>> &allFiles)
{
    bool supportWithoutTar = GetSupportWithoutTar();
    int fdNum = 0;
    auto startTime = std::chrono::system_clock::now();
    std::vector<std::shared_ptr<IFileInfo>> tmpFiles;
    if (!InitManageJsonFd()) {
        return static_cast<int>(BError::Codes::EXT_REPORT_FILE_READY_FAIL);
    }
    appendManageJsonError_.store(0);
    pendingAppendCount_.store(0);
    int ret = AppendPreScanReportedFiles(allFiles, supportWithoutTar);
    while (!ScanFileSingleton::GetInstance().IsProcessCompleted() ||
           ScanFileSingleton::GetInstance().HasFileReady()) {
        ScanFileSingleton::GetInstance().WaitForFiles();
        std::shared_ptr<IFileInfo> fileInfo = ScanFileSingleton::GetInstance().GetFileInfo();
        if (fileInfo == nullptr) {
            HILOGE("Get null file info!!");
            continue;
        }
        WaitToSendFd(startTime, fdNum);
        int fileRet = ReportBackupFile(fileInfo, supportWithoutTar, fdNum, allFiles, tmpFiles);
        if (fileRet != ERR_OK) {
            ret = fileRet;
        }
        RefreshTimeInfo(startTime, fdNum);
    }
    FlushBackupBatch(supportWithoutTar, allFiles, tmpFiles, ret);
    return ret;
}

void BackupExtExtension::DoBackupTask()
{
    std::vector<std::shared_ptr<IFileInfo>> allFiles;
    if (ScanFileSingleton::GetInstance().isAborted_.load()) {
        HILOGE("backup session aborted, skip reporting files");
        ScanFileSingleton::GetInstance().SetCompletedFlag(true);
        return;
    }
    HILOGI("supportWithoutTar is, %{public}d", GetSupportWithoutTar());
    int ret = DoBackupTaskCore(allFiles);
    WaitforFdAppendComplete(allFiles);
    if (appendManageJsonError_.load() != 0) {
        ret = appendManageJsonError_.load();
    }
    int indexRet = IndexFileReady(static_cast<int32_t>(allFiles.size())); // 无需WaitToSendFd，sendRate=0时克隆实际还可以继续接收数据
    if (indexRet != ERR_OK) {
        HILOGE("report app file ready fail, err=%{public}d", indexRet);
        ret = static_cast<int>(BError::Codes::EXT_REPORT_FILE_READY_FAIL);
    }

    DoBackupEnd();
    ScanFileSingleton::GetInstance().SetCompletedFlag(false);
    AppDone(ret);
    HILOGI("backup app done ret=%{public}d", ret);
}

ErrCode BackupExtExtension::GetIncrementalBackupFileHandle(int &fd, int &reportFd)
{
    auto [fdval, reportFdval] = GetIncrementalBackupFileHandle();
    fd = dup(fdval.Get());
    reportFd = dup(reportFdval.Get());
    return BError(BError::Codes::OK).GetCode();
}

tuple<UniqueFd, UniqueFd> BackupExtExtension::GetIncrementalBackupFileHandle()
{
    HITRACE_METER_NAME(HITRACE_TAG_FILEMANAGEMENT, __PRETTY_FUNCTION__);
    return {UniqueFd(BConstants::INVALID_FD_NUM), UniqueFd(BConstants::INVALID_FD_NUM)};
}

ErrCode BackupExtExtension::CleanBundleTempDir()
{
    HITRACE_METER_NAME(HITRACE_TAG_FILEMANAGEMENT, __PRETTY_FUNCTION__);
    HILOGI("BackupExtExtension::CleanBundleTempDir begin");
    if (extension_ == nullptr) {
        HILOGE("Failed to CleanBundleTempDir, extension is nullptr");
        return BError(BError::Codes::EXT_INVAL_ARG, "Extension is nullptr").GetCode();
    }
    if (extension_->GetExtensionAction() == BConstants::ExtensionAction::INVALID) {
        return BError(BError::Codes::EXT_INVAL_ARG, "Action is invalid").GetCode();
    }
    try {
        VerifyCaller();
        DoClearInner();
        return ERR_OK;
    } catch (...) {
        HILOGE("Failed to CleanBundleTempDir");
        return BError(BError::Codes::EXT_BROKEN_IPC).GetCode();
    }
}
std::function<void(ErrCode, const std::string)> BackupExtExtension::OnReleaseCallback(wptr<BackupExtExtension> obj)
{
    HILOGI("Begin get HandleOnReleaseCallback");
    return [obj](ErrCode errCode, std::string errMsg) {
        HILOGI("OnReleaseCallback: App onRelease end");
        auto extPtr = obj.promote();
        if (extPtr == nullptr) {
            HILOGE("Ext extension handle have been released");
            return;
        }
        if (extPtr->extension_ == nullptr) {
            HILOGE("Extension handle have been released");
            return;
        }
        if (extPtr->stopWaitOnRelease_.load()) {
            HILOGE("App onRelease timeout");
            return;
        }
        std::unique_lock<std::mutex> lock(extPtr->execOnReleaseLock_);
        extPtr->stopWaitOnRelease_.store(true);
        extPtr->execOnReleaseCon_.notify_all();
        HILOGI("Extension onRelease end, errCode: %{public}d, errInfo: %{public}s", errCode, errMsg.c_str());
    };
}

ErrCode BackupExtExtension::HandleOnRelease(int32_t scenario)
{
    try {
        HILOGI("HandleOnRelease Begin, scenario: %{public}d", scenario);
        VerifyCaller();
        std::unique_lock<std::mutex> onReleaseLock(onReleaseLock_);
        if (isOnReleased_.load()) {
            HILOGE("onRelease done, not need to do again");
            return ERR_OK;
        }
        auto task = [obj {wptr<BackupExtExtension>(this)}, scenario]() {
            auto extPtr = obj.promote();
            if (extPtr == nullptr || extPtr->extension_ == nullptr) {
                HILOGE("Call js onRelease failed, extensionPtr is empty");
                return;
            }
            auto callback = extPtr->OnReleaseCallback(obj);
            ErrCode ret = extPtr->extension_->OnRelease(callback, scenario);
            if (ret != ERR_OK) {
                HILOGE("Call onRelease failed, ret = %{public}d", ret);
            }
        };
        onReleaseTaskPool_.AddTask([task]() { task(); });
        HILOGI("Wait onRelease to do");
        std::unique_lock<std::mutex> lock(execOnReleaseLock_);
        execOnReleaseCon_.wait_for(lock, std::chrono::milliseconds(BConstants::APP_ON_RELEASE_MAX_TIMEOUT),
            [this] { return stopWaitOnRelease_.load(); });
        stopWaitOnRelease_.store(true);
        isOnReleased_.store(true);
        return ERR_OK;
    } catch (...) {
        HILOGE("Failed to HandleOnRelease");
        return BError(BError::Codes::EXT_BROKEN_IPC).GetCode();
    }
}

void BackupExtExtension::HandleExtDisconnect(bool isAppResultReport, ErrCode errCode)
{
    HILOGI("Begin, scenario:%{public}d, isAppResultReport:%{public}d, errCode:%{public}d", curScenario_,
        isAppResultReport, errCode);
    if (curScenario_ == BackupRestoreScenario::FULL_BACKUP) {
        AbortPreScan();
    }
    auto proxy = ServiceClient::GetInstance();
    if (proxy == nullptr) {
        HILOGE("Failed to obtain the ServiceClient handle");
        FinishBackupSession();
        return;
    }
    auto ret = proxy->HandleExtDisconnect(curScenario_, isAppResultReport, errCode);
    if (ret != ERR_OK) {
        HILOGE("Failed to HandleExtDisconnect. err = %{public}d", ret);
    }
    FinishBackupSession();
}

bool BackupExtExtension::HandleGetExtOnRelease()
{
    HILOGI("HandleGetExtOnRelease begin");
    auto proxy = ServiceClient::GetInstance();
    if (proxy == nullptr) {
        HILOGE("Failed to obtain the ServiceClient handle");
        return false;
    }
    bool isExtOnRelease = false;
    auto ret = proxy->GetExtOnRelease(isExtOnRelease);
    if (ret != ERR_OK) {
        HILOGE("Failed to GetExtOnRelease. err = %{public}d", ret);
    }
    return isExtOnRelease;
}

void BackupExtExtension::HandleExtOnRelease(bool isAppResultReport, ErrCode errCode)
{
    HILOGI("HandleExtOnRelease begin");
    int32_t scenario = static_cast<int32_t>(BConstants::ExtensionScenario::RESTORE);
    if (curScenario_ == BackupRestoreScenario::FULL_BACKUP ||
        curScenario_ == BackupRestoreScenario::INCREMENTAL_BACKUP) {
        scenario = static_cast<int32_t>(BConstants::ExtensionScenario::BACKUP);
    }
    auto task = [obj {wptr<BackupExtExtension>(this)}, scenario, isAppResultReport, errCode]() {
        auto extPtr = obj.promote();
        if (extPtr == nullptr || extPtr->extension_ == nullptr) {
            HILOGE("Call js onRelease failed, extensionPtr is empty");
            return;
        }
        {
            std::unique_lock<std::mutex> onReleaseLock(extPtr->onReleaseLock_);
            if (extPtr->isOnReleased_.load()) {
                HILOGE("onRelease done, not need to do again");
                return;
            }
            auto callback = extPtr->OnReleaseCallback(obj);
            // Keep the application call separate from the thread waiting for its timeout.
            extPtr->onReleaseTaskPool_.AddTask([extPtr, callback, scenario]() {
                if (extPtr->stopWaitOnRelease_.load()) {
                    return;
                }
                ErrCode ret = extPtr->extension_->OnRelease(callback, scenario);
                if (ret != ERR_OK) {
                    HILOGE("Call onRelease failed, ret = %{public}d", ret);
                }
            });
            std::unique_lock<std::mutex> lock(extPtr->execOnReleaseLock_);
            extPtr->execOnReleaseCon_.wait_for(lock, std::chrono::milliseconds(BConstants::APP_ON_RELEASE_MAX_TIMEOUT),
                [extPtr] { return extPtr->stopWaitOnRelease_.load(); });
            extPtr->stopWaitOnRelease_.store(true);
            extPtr->isOnReleased_.store(true);
        }
        extPtr->HandleExtDisconnect(isAppResultReport, errCode);
    };
    threadPool_.AddTask([task]() { task(); });
}

std::function<void(ErrCode, const std::string)> BackupExtExtension::GetComInfoCallback(wptr<BackupExtExtension> obj)
{
    HILOGI("Begin get GetComInfoCallback");
    return [obj](ErrCode errCode, std::string compatibilityInfo) {
        HILOGI("GetComInfoCallback: App getCompatibilityInfo end");
        auto extPtr = obj.promote();
        if (extPtr == nullptr) {
            HILOGE("Ext extension handle have been released");
            return;
        }
        if (extPtr->extension_ == nullptr) {
            HILOGE("Extension handle have been released");
            return;
        }
        if (extPtr->stopGetComInfo_.load()) {
            HILOGE("App getCompatibilityInfo timeout");
            return;
        }
        HILOGI("GetCompatibilityInfo end, errCode: %{public}d, compatibilityInfo size is %{public}zu",
            errCode, compatibilityInfo.size());
        std::unique_lock<std::mutex> lock(extPtr->getCompatibilityInfoLock_);
        extPtr->compatibilityInfo_ = compatibilityInfo;
        extPtr->stopGetComInfo_.store(true);
        extPtr->getCompatibilityInfoCon_.notify_all();
    };
}

ErrCode BackupExtExtension::HandleGetCompatibilityInfo(const string &extInfo, int32_t scenario, bool isExist,
    string &compatibilityInfo)
{
    try {
        HILOGI("Begin, scenario: %{public}d, extInfo size: %{public}zu", scenario, extInfo.size());
        VerifyCaller();
        if (!isExist) {
            SetClearDataFlag(isExist);
        }
        auto ptr = wptr<BackupExtExtension>(this);
        auto callback = GetComInfoCallback(ptr);
        ErrCode ret = ERR_OK;
        compatibilityInfo = "";
        if (scenario == BConstants::ExtensionScenario::BACKUP) {
            ret = extension_->GetBackupCompatibilityInfo(callback, extInfo);
        } else if (scenario == BConstants::ExtensionScenario::RESTORE) {
            ret = extension_->GetRestoreCompatibilityInfo(callback, extInfo);
        } else {
            return BError(BError::Codes::EXT_INVAL_ARG).GetCode();
        }
        if (ret != ERR_OK) {
            HILOGE("Call GetCompatibilityInfo failed, ret = %{public}d", ret);
            return ret;
        }
        HILOGI("wait GetCompatibilityInfo");
        std::unique_lock<std::mutex> lock(getCompatibilityInfoLock_);
        auto noTimeout = getCompatibilityInfoCon_.wait_for(lock,
            std::chrono::milliseconds(BConstants::APP_GETCOMINFO_MAX_TIMEOUT),
            [this] { return this->stopGetComInfo_.load(); });
        if (noTimeout) {
            compatibilityInfo = compatibilityInfo_;
        }
        HILOGI("getCompatibilityInfo size: %{public}zu", compatibilityInfo.size());
        return ret;
    } catch (...) {
        HILOGE("Failed to HandleGetCompatibilityInfo");
        return BError(BError::Codes::EXT_BROKEN_IPC).GetCode();
    }
}

void BackupExtExtension::GetScanDirList(vector<string>& pathInclude, string type,
                                        const BJsonEntityExtensionConfig &usrConfig, bool skipAncoFileList)
{
    if (extension_ == nullptr) {
        HILOGI("extension is nullptr.");
        return;
    }
    HILOGI("extension_->backupScene_:%{public}s, optionDir:%{public}d",
        extension_->backupScene_.c_str(), usrConfig.HasOptionDir());
    if (extension_->backupScene_ != "" && usrConfig.HasOptionDir()) {
        pathInclude = usrConfig.GetOptionDir(extension_->backupScene_, type);
        // 场景块缺省 preBackupIncludes 时回退根字段；场景块显式空数组返回空清单，不回退
        if (type == BConstants::PRE_BACKUP_INCLUDES && pathInclude.empty() &&
            !usrConfig.HasOptionDirField(extension_->backupScene_, type)) {
            pathInclude = usrConfig.GetPreBackupIncludes();
        }
    } else if (type == BConstants::INCLUDES) {
        pathInclude = usrConfig.GetIncludes();
    } else if (type == BConstants::PRE_BACKUP_INCLUDES) {
        pathInclude = usrConfig.GetPreBackupIncludes();
    } else {
        pathInclude = usrConfig.GetExcludes();
    }
    if (type == BConstants::PRE_BACKUP_INCLUDES) {
        pathInclude.erase(std::remove_if(pathInclude.begin(), pathInclude.end(),
            [](const std::string &dir) { return dir.empty() || !BDir::IsFilePathValid(dir); }),
            pathInclude.end());
    }
    if (!skipAncoFileList && extension_->ancoFileListClone_ == "1" && type == BConstants::INCLUDES) {
        HILOGI("GetScanDirList ancoFileListClone_ is 1");
        vector<std::string> ancoMediaFilePaths =
        CloneFileInfoBackupRdbstore::GetInstance(dbPath_)->QueryAncoMediaFile();
        pathInclude.insert(pathInclude.end(), std::make_move_iterator(ancoMediaFilePaths.begin()),
            std::make_move_iterator(ancoMediaFilePaths.end()));
    }
    if (type == BConstants::EXCLUDES) {
        auto excludeInfos = extension_->GetExcludeInfos();
        pathInclude.insert(pathInclude.end(), excludeInfos.begin(), excludeInfos.end());
    }
}

set<string> BackupExtExtension::DivideIncludesByCompatInfo(vector<string>& includes,
    const BJsonEntityExtensionConfig &usrConfig)
{
    std::unordered_map<std::string, std::string> dirMapping = usrConfig.GetCompatibleDirMapping();
    HILOGI("dirMapping config size:%{public}zu", dirMapping.size());
    if (dirMapping.size() == 0 || compatibleDirs_.size() == 0 || includes.size() == 0) {
        return {};
    }
    std::unordered_map<std::string, std::string> enabledCompatDirs;
    std::copy_if(dirMapping.begin(), dirMapping.end(), std::inserter(enabledCompatDirs, enabledCompatDirs.begin()),
        [this](const pair<const string, string>& item) {
            return compatibleDirs_.find(item.first) != compatibleDirs_.end();
        });
    if (enabledCompatDirs.size() == 0) {
        HILOGW("no compatibleDir enabled");
        return {};
    }
    set<string> compatibleIncludes;
    includes.erase(
        std::remove_if(includes.begin(), includes.end(), [&compatibleIncludes, enabledCompatDirs](const string& path) {
            auto it = enabledCompatDirs.find(path);
            if (it != enabledCompatDirs.end()) {
                compatibleIncludes.emplace(StringUtils::GenMappingDir(it->second, it->first));
                return true;
            }
            return false;
        }),
        includes.end()
    );
    return compatibleIncludes;
}

void BackupExtExtension::PathHasEl3OrEl4(const set<string> &includes, const vector<string> &excludes)
{
    if (appStatistic_->hasEl3OrEl4_.load()) {
        return;
    }
    static const vector<string> elPrefixes = {"/data/storage/el3/", "/data/storage/el4/"};
    bool allMatch = std::all_of(
        elPrefixes.begin(), elPrefixes.end(), [&](const string &path) { return BDir::IsDirsMatch(excludes, path); });
    if (allMatch) {
        return;
    }
    for (const auto &includePath : includes) {
        if (BDir::IsDirsMatch(excludes, includePath)) {
            continue;
        }
        uint32_t pathDepth = std::count(includePath.begin(), includePath.end(), '/');
        bool hasEl3OrEl4 = std::any_of(elPrefixes.begin(), elPrefixes.end(), [&](const std::string &prefix) {
            return includePath.find(prefix) == 0;
        });
        if (!hasEl3OrEl4 && pathDepth > HIERARCHY_OF_FILE_ENCRYPTION_TYPE) {
            continue;
        }
        appStatistic_->hasEl3OrEl4_.store(true);
        HILOGI("backupPath has el3 or el4");
        return;
    }
}

std::string BackupExtExtension::FileInfoToString(std::shared_ptr<IFileInfo> fileInfo)
{
    Json::Value value;
    std::string restorePath = fileInfo->GetRestorePath();
    std::string targetPath = restorePath.empty() ? fileInfo->filePath_ : restorePath;
    value["path"] = ShouldRenameToFullPathOnBackup(fileInfo) ? targetPath : fileInfo->filename_;
    value["st_mode"] = static_cast<uint64_t>(fileInfo->sta_.st_mode);
    value["st_atim"]["tv_sec"] = static_cast<int64_t>(fileInfo->sta_.st_atim.tv_sec);
    value["st_atim"]["tv_nsec"] = static_cast<int64_t>(fileInfo->sta_.st_atim.tv_nsec);
    value["st_mtim"]["tv_sec"] = static_cast<int64_t>(fileInfo->sta_.st_mtim.tv_sec);
    value["st_mtim"]["tv_nsec"] = static_cast<int64_t>(fileInfo->sta_.st_mtim.tv_nsec);
    Json::FastWriter writer;
    return writer.write(value);
}

bool BackupExtExtension::InitManageJsonFd()
{
    std::lock_guard<std::mutex> lock(manageJsonFdLock_);
    if (manageJsonFd_.Get() >= 0) {
        HILOGI("InitManageJsonFd: fd already initialized, fd=%{public}d", manageJsonFd_.Get());
    } else {
        string dirPath = ExtractFilePath(INDEX_FILE_BACKUP.data());
        if (!ForceCreateDirectory(dirPath.data())) {
            HILOGE("InitManageJsonFd: Failed to create directory, path=%{private}s, err=%{public}d", dirPath.c_str(),
                   errno);
            return false;
        }
    }
    (void)unlink(INDEX_FILE_BACKUP.data());
    int rawFd = open(INDEX_FILE_BACKUP.data(), O_RDWR | O_CREAT | O_TRUNC | O_UNCACHE, S_IRUSR | S_IWUSR);
    if (rawFd < 0) {
        HILOGE("InitManageJsonFd: Failed to open file, err=%{public}d", errno);
        return false;
    }

    manageJsonFd_ = UniqueFd(rawFd);
    // 每次会话重建 manage.json，首条记录前不再补逗号
    isFirstWrite_.store(true);
    ssize_t writeLen = write(manageJsonFd_.Get(), "[", 1);
    if (writeLen < 0 || writeLen != 1) {
        HILOGE("InitManageJsonFd: faild write [ , err=%{public}d", errno);
        manageJsonFd_ = UniqueFd();
        return false;
    }
    HILOGI("InitManageJsonFd: successfully opened fd=%{public}d", rawFd);
    return true;
}

void BackupExtExtension::CloseManageJsonFd()
{
    std::lock_guard<std::mutex> lock(manageJsonFdLock_);
    if (manageJsonFd_.Get() >= 0) {
        ssize_t writeLen = write(manageJsonFd_.Get(), "]", 1);
        if (writeLen < 0 || writeLen != 1) {
            HILOGE("CloseManageJsonFd: faild write end symbol ] , err=%{public}d", errno);
        }
        manageJsonFd_ = UniqueFd();
        HILOGD("CloseManageJsonFd: closed fd");
    } else {
        HILOGW("CloseManageJsonFd: file not find");
    }
}

void BackupExtExtension::DoAppendFiles(const std::vector<std::shared_ptr<IFileInfo>> &tmpFiles,
                                       bool isSupportWithoutTar)
{
    pendingAppendCount_.fetch_add(tmpFiles.size());
    auto task = [obj {wptr<BackupExtExtension>(this)}, tmpFiles, isSupportWithoutTar]() {
        auto ptr = obj.promote();
        if (ptr == nullptr) {
            HILOGE("DoAppendFiles: Ext extension handle have been released");
            return;
        }
        ptr->AppendFilesToManageJson(tmpFiles, isSupportWithoutTar);
    };
    manageJsonFilePool_.AddTask([task]() {
        try {
            task();
        } catch (...) {
            HILOGE("DoAppendFiles: Failed to add task to thread pool");
        }
    });
}

void BackupExtExtension::AppendFilesToManageJson(const std::vector<std::shared_ptr<IFileInfo>> &tmpFiles,
                                                 bool isSupportWithoutTar)
{
    std::unique_lock<std::mutex> lock(appendManageJsonLock_);
    auto pendingGuard = [this, n = tmpFiles.size()]() {
        size_t prev = pendingAppendCount_.fetch_sub(n);
        if (prev < n) {
            HILOGE("DoAppendFiles: pendingAppendCount_ underflow, prev=%{public}zu, sub=%{public}zu", prev, n);
        }
        initManageJsonCon_.notify_all();
    };
    std::unique_lock<std::mutex> fdLock(manageJsonFdLock_);
    {
        // 与 Init/CloseManageJsonFd 串行，避免会话切换时写入已关闭或复用的 fd
        if (manageJsonFd_.Get() < 0) {
            HILOGE("DoAppendFiles: fd not initialized, fd=%{public}d", manageJsonFd_.Get());
            appendManageJsonError_.store(static_cast<int>(BError::Codes::EXT_REPORT_FILE_READY_FAIL));
            fdLock.unlock();
            pendingGuard();
            return;
        }
        try {
            for (const auto &item : tmpFiles) {
                AppendFileToManageJson(item, isSupportWithoutTar);
            }
        } catch (...) {
            HILOGE("DoAppendFiles: AppendFileToManageJson exception");
            appendManageJsonError_.store(static_cast<int>(BError::Codes::EXT_REPORT_FILE_READY_FAIL));
            fdLock.unlock();
            pendingGuard();
            return;
        }
    }
    fdLock.unlock();
    pendingGuard();
}

void BackupExtExtension::AppendFileToManageJson(const std::shared_ptr<IFileInfo> &item, bool isSupportWithoutTar)
{
    Json::Value value;
    std::string restorePath = item->GetRestorePath();
    std::string targetPath = restorePath.empty() ? item->filePath_ : restorePath;
    value["fileName"] = ShouldRenameToFullPathOnBackup(item) ? targetPath : item->filename_;
    value["information"]["path"] = targetPath;
    value["isUserTar"] = item->isBigFile_ &&
        BJsonEntityExtManage::CheckUserTar(item->filePath_, item->sta_, item->isAncoFile_, isSupportWithoutTar);
    value["isBigFile"] = item->isBigFile_;
    value["isLongPath"] = item->isLongPath_;
    value["information"]["stat"] = BJsonEntityExtManage::Stat2JsonValue(item->sta_);
    Json::StreamWriterBuilder builder;
    builder["commentStyle"] = "None";
    builder["indentation"] = "";
    std::string jsonContent = Json::writeString(builder, value);
    if (isFirstWrite_) {
        isFirstWrite_.store(false);
    } else {
        jsonContent = ',' + jsonContent;
    }
    jsonContent += '\n';
    ssize_t writeLen = write(manageJsonFd_.Get(), jsonContent.data(), jsonContent.size());
    if (writeLen < 0 || writeLen != static_cast<ssize_t>(jsonContent.size())) {
        HILOGE("DoAppendFiles: write failed, err=%{public}d, written=%{public}zd, expected=%{public}zu", errno,
               writeLen, jsonContent.size());
        appendManageJsonError_.store(static_cast<int>(BError::Codes::EXT_REPORT_FILE_READY_FAIL));
    }
}

void BackupExtExtension::WaitforFdAppendComplete(std::vector<std::shared_ptr<IFileInfo>> &files)
{
    std::unique_lock<std::mutex> lock {appendManageJsonLock_};
    auto waitStatus = initManageJsonCon_.wait_for(
        lock, std::chrono::seconds(MANAGE_JSON_GENERATE_MAX_TIMEOUT), [obj {wptr<BackupExtExtension>(this)}, files]() {
            auto ptr = obj.promote();
            if (ptr == nullptr) {
                HILOGE("WaitforFdAppendComplete: Ext extension handle have been released");
                return true;
            }
            if (ptr->pendingAppendCount_.load() == 0) {
                return true;
            }
            return false;
        });
    if (!waitStatus) {
        HILOGE("WaitforFdAppendComplete: generate manageJson timeout");
    }
    CloseManageJsonFd();
}
} // namespace OHOS::FileManagement::Backup
// LCOV_EXCL_BR_STOP
