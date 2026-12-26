/*
 * Copyright (c) 2022-2025 Huawei Device Co., Ltd.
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

#include <sstream>
#include "iremote_object.h"
#include "b_error/b_error.h"
#include "b_error/b_excep_utils.h"
#include "b_radar/b_radar.h"
#include "b_resources/b_constants.h"
#include "filemgmt_libhilog.h"
#include "iservice_registry.h"
#include "service_client.h"
#include "system_ability_definition.h"
#include "svc_death_recipient.h"
#include "hitrace_meter.h"

namespace OHOS::FileManagement::Backup {
using namespace std;

ServiceClient::ServiceClient() = default;

ServiceClient::~ServiceClient() = default;

bool ServiceClient::CheckServiceProxy()
{
    return GetServiceProxyPointer() != nullptr;
}

sptr<IService> ServiceClient::GetServiceProxyPointer()
{
    HITRACE_METER_NAME(HITRACE_TAG_FILEMANAGEMENT, __PRETTY_FUNCTION__);
    unique_lock<mutex> lock(proxyMutex_);
    return serviceProxy_;
}

sptr<IRemoteObject> ServiceClient::LoadBackupSa()
{
    auto samgr = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
    if (!samgr) {
        HILOGE("Get an empty samgr");
        return nullptr;
    }
    sptr<ServiceProxyLoadCallback> loadCallback = sptr(new ServiceProxyLoadCallback());
    int32_t ret = samgr->LoadSystemAbility(FILEMANAGEMENT_BACKUP_SERVICE_SA_ID, loadCallback);
    if (ret != ERR_OK) {
        HILOGE("Failed to Load systemAbility, systemAbilityId:%{private}d, ret code:%{public}d",
               FILEMANAGEMENT_BACKUP_SERVICE_SA_ID, ret);
        return nullptr;
    }
    sptr<IRemoteObject> remoteObject;
    if (!loadCallback->WaitLoadResult(BConstants::BACKUP_LOADSA_TIMEOUT_MS, remoteObject)) {
        HILOGE("Load backup sa timeout");
        AppRadar::Info info("", "", "\"reason\":\"Load backup sa timeout\"");
        AppRadar::GetInstance().RecordBackupFuncRes(info, "ServiceClient::GetInstance",
            AppRadar::GetInstance().GetUserId(), BizStageBackup::BIZ_STAGE_BOOT_BACKUP_SA_FAIL,
            BError(BError::Codes::SA_BROKEN_IPC).GetCode());
        return nullptr;
    }
    if (remoteObject == nullptr) {
        HILOGE("Load backup sa failed");
        return nullptr;
    }
    return remoteObject;
}

sptr<IService> ServiceClient::GetInstance()
{
    HITRACE_METER_NAME(HITRACE_TAG_FILEMANAGEMENT, __PRETTY_FUNCTION__);
    unique_lock<mutex> getInstanceLock(getInstanceMutex_);
    {
        unique_lock<mutex> lock(proxyMutex_);
        if (serviceProxy_ != nullptr) {
            return serviceProxy_;
        }
    }
    sptr<IRemoteObject> remoteObject = LoadBackupSa();
    if (remoteObject == nullptr) {
        return nullptr;
    }
    sptr<IService> proxy = iface_cast<IService>(remoteObject);
    if (proxy == nullptr || proxy->AsObject() == nullptr) {
        HILOGE("Failed to get service proxy or remote object");
        return nullptr;
    }
    sptr<SvcDeathRecipient> recipient = CreateDeathRecipient();
    if (recipient == nullptr || !remoteObject->AddDeathRecipient(recipient)) {
        HILOGE("AddDeathRecipient failed");
        return nullptr;
    }
    {
        unique_lock<mutex> lock(proxyMutex_);
        serviceProxy_ = proxy;
        deathRecipient_ = recipient;
    }
    return proxy;
}

void ServiceClient::InvaildInstance()
{
    HITRACE_METER_NAME(HITRACE_TAG_FILEMANAGEMENT, __PRETTY_FUNCTION__);
    HILOGI("Invalid Instance");
    sptr<IService> oldProxy;
    sptr<SvcDeathRecipient> oldRecipient;
    {
        unique_lock<mutex> lock(proxyMutex_);
        oldProxy = serviceProxy_;
        oldRecipient = deathRecipient_;
        serviceProxy_ = nullptr;
        deathRecipient_ = nullptr;
    }
    ServiceClient::RemoveDeathRecipient(oldProxy, oldRecipient);
}

void ServiceClient::InvalidInstanceForRemote(const wptr<IRemoteObject> &remoteObj)
{
    auto remote = remoteObj.promote();
    if (remote == nullptr) {
        return;
    }
    unique_lock<mutex> lock(proxyMutex_);
    if (serviceProxy_ == nullptr || serviceProxy_->AsObject() != remote) {
        return;
    }
    HILOGI("Backup service died, invalidate service proxy");
    serviceProxy_ = nullptr;
    deathRecipient_ = nullptr;
}

sptr<SvcDeathRecipient> ServiceClient::CreateDeathRecipient()
{
    auto callback = [](const wptr<IRemoteObject> &remoteObj) {
        ServiceClient::InvalidInstanceForRemote(remoteObj);
    };
    return sptr(new SvcDeathRecipient(callback));
}

void ServiceClient::RemoveDeathRecipient(const sptr<IService> &proxy, const sptr<SvcDeathRecipient> &recipient)
{
    if (proxy == nullptr || recipient == nullptr) {
        return;
    }
    auto remoteObj = proxy->AsObject();
    if (remoteObj != nullptr) {
        remoteObj->RemoveDeathRecipient(recipient);
    }
}

void ServiceClient::ServiceProxyLoadCallback::FinishLoad(const sptr<IRemoteObject> &remoteObject)
{
    unique_lock<mutex> lock(callbackMutex_);
    remoteObject_ = remoteObject;
    finished_ = true;
    callbackCv_.notify_one();
}

bool ServiceClient::ServiceProxyLoadCallback::WaitLoadResult(int32_t timeoutMs,
                                                              sptr<IRemoteObject> &remoteObject)
{
    unique_lock<mutex> lock(callbackMutex_);
    bool waitStatus = callbackCv_.wait_for(lock, std::chrono::milliseconds(timeoutMs),
                                           [this]() { return finished_; });
    if (!waitStatus) {
        return false;
    }
    remoteObject = remoteObject_;
    return true;
}

void ServiceClient::ServiceProxyLoadCallback::OnLoadSystemAbilitySuccess(int32_t systemAbilityId,
                                                                         const OHOS::sptr<IRemoteObject> &remoteObject)
{
    HITRACE_METER_NAME(HITRACE_TAG_FILEMANAGEMENT, __PRETTY_FUNCTION__);
    HILOGI("Load backup sa success, systemAbilityId: %{public}d, remoteObject result:%{public}s", systemAbilityId,
           (remoteObject != nullptr) ? "true" : "false");
    if (systemAbilityId != FILEMANAGEMENT_BACKUP_SERVICE_SA_ID || remoteObject == nullptr) {
        FinishLoad(nullptr);
        return;
    }
    FinishLoad(remoteObject);
}

void ServiceClient::ServiceProxyLoadCallback::OnLoadSystemAbilityFail(int32_t systemAbilityId)
{
    HITRACE_METER_NAME(HITRACE_TAG_FILEMANAGEMENT, __PRETTY_FUNCTION__);
    HILOGE("Load backup sa failed, systemAbilityId:%{private}d", systemAbilityId);
    AppRadar::Info info("", "", "\"reason\":\"Load backup sa fail\"");
    AppRadar::GetInstance().RecordBackupFuncRes(info, "ServiceProxyLoadCallback::OnLoadSystemAbilityFail",
        AppRadar::GetInstance().GetUserId(), BizStageBackup::BIZ_STAGE_BOOT_BACKUP_SA_FAIL,
        BError(BError::Codes::SA_BROKEN_IPC).GetCode());
    FinishLoad(nullptr);
}
} // namespace OHOS::FileManagement::Backup
