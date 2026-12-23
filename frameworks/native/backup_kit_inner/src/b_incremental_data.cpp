/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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

#include "backup_incremental_data.h"

#include "filemgmt_libhilog.h"
#include "message_parcel.h"

namespace OHOS::FileManagement::Backup {
using namespace std;

bool BIncrementalData::Marshalling(Parcel &parcel) const
{
    auto messageParcel = static_cast<MessageParcel *>(&parcel);
    if (!messageParcel) {
        HILOGE("Failed to cast parcel to MessageParcel");
        return false;
    }

    if (!messageParcel->WriteString(bundleName) || !messageParcel->WriteInt64(lastIncrementalTime) ||
        !messageParcel->WriteString(backupParameters) || !messageParcel->WriteInt32(backupPriority)) {
        HILOGE("Failed");
        return false;
    }

    int isManifestFdValid = (manifestFd != nullptr && manifestFd->Get() >= 0) ? 1 : 0;
    if (!messageParcel->WriteInt32(isManifestFdValid)) {
        HILOGE("Failed to write manifest file descriptor validity");
        return false;
    }
    if (isManifestFdValid) {
        if (!messageParcel->WriteFileDescriptor(manifestFd->Get())) {
            HILOGE("Failed to write manifest file descriptor: fd=%d", manifestFd->Get());
            return false;
        }
    }

    return true;
}

bool BIncrementalData::ReadFromParcel(Parcel &parcel)
{
    auto messageParcel = static_cast<MessageParcel *>(&parcel);
    if (!messageParcel) {
        HILOGE("Failed to cast parcel to MessageParcel");
        return false;
    }

    if (!messageParcel->ReadString(bundleName) || !messageParcel->ReadInt64(lastIncrementalTime) ||
        !messageParcel->ReadString(backupParameters) || !messageParcel->ReadInt32(backupPriority)) {
        HILOGE("Failed");
        return false;
    }

    int manifestFdVal = -1;
    int isManifestFdValid = 0;
    if (!messageParcel->ReadInt32(isManifestFdValid)) {
        HILOGE("Failed to read manifest file descriptor validity");
        return false;
    }
    if (isManifestFdValid) {
        manifestFdVal = messageParcel->ReadFileDescriptor();
        if (manifestFdVal < 0) {
            HILOGE("Failed to read manifest file descriptor from parcel");
            return false;
        }
        manifestFd = std::make_shared<UniqueFd>(manifestFdVal);
    } else {
        manifestFd = nullptr;
    }

    return true;
}

BIncrementalData *BIncrementalData::Unmarshalling(Parcel &parcel)
{
    try {
        auto result = make_unique<BIncrementalData>();
        if (!result->ReadFromParcel(parcel)) {
            return nullptr;
        }
        return result.release();
    } catch (const bad_alloc &e) {
        HILOGE("Failed to unmarshall BIncrementalData because of %{public}s", e.what());
    }
    return nullptr;
}
} // namespace OHOS::FileManagement::Backup
