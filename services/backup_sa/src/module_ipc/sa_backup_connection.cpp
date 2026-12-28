/*
 * Copyright (c) 2022-2024 Huawei Device Co., Ltd.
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

#include "module_ipc/sa_backup_connection.h"
#include "b_anony/b_anony.h"
#include "b_error/b_error.h"
#include "b_error/b_excep_utils.h"
#include "filemgmt_libhilog.h"
#include "system_ability_definition.h"

namespace OHOS::FileManagement::Backup {
using namespace std;

ErrCode SABackupConnection::ConnectBackupSAExt(std::string bundleName, std::string extension, std::string extInfo)
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        bundleName_ = bundleName;
        extension_ = extension;
        extInfo_ = extInfo;
        saId_ = std::atoi(bundleName.c_str());
    }
    return LoadBackupSAExt();
}

ErrCode SABackupConnection::DisconnectBackupSAExt()
{
    HILOGI("called begin");
    int32_t saId = BConstants::BACKUP_DEFAULT_SA_ID;
    std::string bundleName;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!isLoaded_.load() || !isConnected_.load() || !proxy_) {
            HILOGD("No need to unload, connect first");
            return BError(BError::Codes::OK);
        }
        isConnected_.store(false);
        isLoaded_.store(false);
        proxy_ = nullptr;
        bundleName = bundleName_;
        saId = saId_;
        string().swap(bundleName_);
        saId_ = BConstants::BACKUP_DEFAULT_SA_ID;
        loadAttemptNum_.store(0);
    }
    sptr<ISystemAbilityManager> samgrProxy = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
        if (!samgrProxy) {
        HILOGE("SamgrProxy is nullptr");
        return BError(BError::Codes::SA_EXT_ERR_SAMGR);
    }
    int32_t result = samgrProxy->UnloadSystemAbility(saId);
    if (result != ERR_OK) {
        HILOGE("UnloadSA, UnloadSystemAbility %{public}s result: %{public}d", bundleName.c_str(), result);
    }
    return BError(BError::Codes::OK);
}

bool SABackupConnection::IsSAExtConnected()
{
    HILOGI("called begin");
    std::lock_guard<std::mutex> lock(mutex_);
    return isConnected_.load();
}

sptr<ILocalAbilityManager> SABackupConnection::GetBackupSAExtProxy()
{
    std::lock_guard<std::mutex> lock(mutex_);
    return proxy_;
}

ErrCode SABackupConnection::LoadBackupSAExt()
{
    if (proxy_ && isConnected_.load()) {
        HILOGI("SA %{public}d is running.", saId_);
        onConnectedCb_(bundleName_);
        return BError(BError::Codes::OK);
    }
    vector<ISystemAbilityManager::SaExtensionInfo> saExtentionInfos;
    sptr<ISystemAbilityManager> samgrProxy = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
    if (!samgrProxy) {
        HILOGE("SamgrProxy is nullptr");
        return BError(BError::Codes::SA_EXT_ERR_SAMGR);
    }
    int32_t ret = samgrProxy->GetRunningSaExtensionInfoList(extension_, saExtentionInfos);
    if (ret != ERR_OK) {
        HILOGE("GetExtensionSaIds err, ret %{public}d.", ret);
        return BError(BError::Codes::SA_EXT_ERR_SAMGR);
    }
    for (ISystemAbilityManager::SaExtensionInfo saExtentionInfo : saExtentionInfos) {
        if (saExtentionInfo.saId == saId_) {
            {
                std::lock_guard<std::mutex> lock(mutex_);
                isConnected_.store(true);
                isLoaded_.store(false);
                proxy_ = iface_cast<ILocalAbilityManager>(saExtentionInfo.processObj);
            }
            HILOGI("Get running sa proxy success.");
            onConnectedCb_(bundleName_);
            return BError(BError::Codes::OK);
        }
    }
    if (loadAttemptNum_.load() >= BConstants::BACKUP_SA_LOAD_MAX_ATTEMPTS) {
        HILOGI("SA %{public}d load attempts exhausted", saId_);
        onDiedCb_(bundleName_);
        return BError(BError::Codes::SA_EXT_RELOAD_FAIL);
    }
    return LoadBackupSAExtInner();
}

ErrCode SABackupConnection::LoadBackupSAExtInner()
{
    sptr<ISystemAbilityManager> samgrProxy = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
    if (!samgrProxy) {
        HILOGE("SamgrProxy is nullptr");
        return BError(BError::Codes::SA_EXT_ERR_SAMGR);
    }
    sptr<SALoadCallback> loadCallback(new SALoadCallback());
    if (loadCallback == nullptr) {
        HILOGE("loadCallback is nullptr");
        return BError(BError::Codes::SA_INVAL_ARG);
    }
    // 每次发起加载前递增，失败或超时路径也会消耗一次尝试次数
    loadAttemptNum_.fetch_add(1);
    int32_t ret = samgrProxy->LoadSystemAbility(saId_, loadCallback);
    if (ret != ERR_OK) {
        HILOGE("Failed to Load systemAbility, systemAbility:%{public}d. ret code:%{public}d", saId_, ret);
        return LoadBackupSAExt();
    }
    unique_lock<mutex> lock(mutex_);
    isLoaded_.store(true);
    auto waitStatus =
        loadCallback->proxyConVar_.wait_for(lock, std::chrono::milliseconds(BConstants::BACKUP_LOADSA_TIMEOUT_MS),
                                            [loadCallback]() { return loadCallback->isLoadFinished_.load(); });
    if (!waitStatus) {
        HILOGE("Load sa %{public}d timeout", saId_);
        isConnected_.store(false);
        lock.unlock();
        return LoadBackupSAExt();
    }
    if (!loadCallback->isLoadSuccess_.load()) {
        HILOGE("Load sa %{public}d failed", saId_);
        isConnected_.store(false);
        lock.unlock();
        return LoadBackupSAExt();
    }
    isConnected_.store(true);
    lock.unlock();
    return LoadBackupSAExt();
}

bool SABackupConnection::InputParaSet(MessageParcel &data)
{
    HILOGI("SA:%{public}d, extInfo:%{public}s, extInfo size:%{public}zu", saId_,
        GetAnonyString(extInfo_).c_str(), extInfo_.size());
    if (extension_ == BConstants::EXTENSION_BACKUP) {
        if (!data.WriteString(extInfo_)) {
            HILOGE("InputParaSet WriteString failed sa: %{public}d, extInfo: %{public}s, extension: %{public}s",
                saId_, GetAnonyString(extInfo_).c_str(), extension_.c_str());
            return false;
        }
        return true;
    } else if (extension_ == BConstants::EXTENSION_RESTORE) {
        if (!data.WriteFileDescriptor(fd_) || !data.WriteString(extInfo_)) {
            HILOGE("InputParaSet WriteString failed sa: %{public}d, extension: %{public}s",
                saId_, extension_.c_str());
            return false;
        }
        return true;
    }

    HILOGD("SABackupExtentionPara InFunc sa: %{public}d, extension: %{public}s", saId_, extension_.c_str());
    return false;
}

bool SABackupConnection::OutputParaGet(MessageParcel &reply)
{
    parcel_.ClearFileDescriptor();
    if (!parcel_.Append(reply)) {
        HILOGE("OutputParaGet append failed sa is %{public}d, extension: %{public}s", saId_, extension_.c_str());
        return false;
    }
    HILOGD("SABackupExtentionPara OutFunc sa is %{public}d, extension: %{public}s", saId_, extension_.c_str());
    return true;
}

ErrCode SABackupConnection::CallBackupSA()
{
    auto task = [this]() {
        HILOGI("called begin");
        sptr<ILocalAbilityManager> localProxy;
        int32_t saId = BConstants::BACKUP_DEFAULT_SA_ID;
        std::string bundleName;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            localProxy = proxy_;
            saId = saId_;
            bundleName = bundleName_;
        }
        if (localProxy) {
            HILOGI("SA backup called begin");
            int32_t ret = localProxy->SystemAbilityExtProc(BConstants::EXTENSION_BACKUP, saId, this);
            HILOGI("SA backup done %{public}d", ret);
            int fd = parcel_.ReadFileDescriptor();
            std::string result = parcel_.ReadString();
            onBackupCb_(bundleName, fd, result, ret);
        }
    };

    threadPool_.AddTask([task]() {
        try {
            task();
        } catch (...) {
            HILOGE("Failed to add task to thread pool");
        }
    });
    return BError(BError::Codes::OK);
}

ErrCode SABackupConnection::CallRestoreSA(UniqueFd fd)
{
    fd_ = move(fd);
    auto task = [this]() {
        HILOGI("called begin");
        sptr<ILocalAbilityManager> localProxy;
        int32_t saId = BConstants::BACKUP_DEFAULT_SA_ID;
        std::string bundleName;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            localProxy = proxy_;
            saId = saId_;
            bundleName = bundleName_;
        }
        if (localProxy) {
            HILOGI("SA restore called begin");
            int32_t ret = localProxy->SystemAbilityExtProc(BConstants::EXTENSION_RESTORE, saId, this);
            HILOGI("SA restore done %{public}d", ret);
            std::string result = parcel_.ReadString();
            onRestoreCb_(bundleName, result, ret);
        }
    };

    threadPool_.AddTask([task]() {
        try {
            task();
        } catch (...) {
            HILOGE("Failed to add task to thread pool");
        }
    });
    return BError(BError::Codes::OK);
}

void SABackupConnection::SALoadCallback::OnLoadSystemAbilitySuccess(int32_t systemAbilityId,
                                                                    const OHOS::sptr<IRemoteObject> &remoteObject)
{
    HILOGI("Load backup sa success, systemAbilityId: %{public}d, remoteObject result:%{public}s", systemAbilityId,
           (remoteObject != nullptr) ? "true" : "false");
    if (remoteObject == nullptr) {
        isLoadSuccess_.store(false);
        isLoadFinished_.store(true);
        proxyConVar_.notify_one();
        return;
    }
    isLoadSuccess_.store(true);
    isLoadFinished_.store(true);
    proxyConVar_.notify_one();
}

void SABackupConnection::SALoadCallback::OnLoadSystemAbilityFail(int32_t systemAbilityId)
{
    HILOGE("Load backup sa failed, systemAbilityId:%{public}d", systemAbilityId);
    isLoadSuccess_.store(false);
    isLoadFinished_.store(true);
    proxyConVar_.notify_one();
}
} // namespace OHOS::FileManagement::Backup
