/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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

#ifndef OHOS_FILEMGMT_BACKUP_BACKUP_INCREMENTAL_DATA_H
#define OHOS_FILEMGMT_BACKUP_BACKUP_INCREMENTAL_DATA_H

#include <memory>
#include <string>
#include <unistd.h>
#include <utility>

#include "parcel.h"
#include "unique_fd.h"

namespace OHOS::FileManagement::Backup {
struct BIncrementalData : public Parcelable {
    std::string bundleName;
    int64_t lastIncrementalTime = 0;
    std::shared_ptr<UniqueFd> manifestFd;
    std::string backupParameters;
    int32_t backupPriority = 0;

    BIncrementalData() = default;
    BIncrementalData(std::string name, int64_t nTime, UniqueFd fd = UniqueFd(-1),
        std::string parameters = "", int32_t priority = 0)
        : bundleName(std::move(name)),
          lastIncrementalTime(nTime),
          manifestFd(std::make_shared<UniqueFd>(std::move(fd))),
          backupParameters(std::move(parameters)),
          backupPriority(priority)
    {
    }
    ~BIncrementalData() override = default;

    bool ReadFromParcel(Parcel &parcel);
    bool Marshalling(Parcel &parcel) const override;
    static BIncrementalData *Unmarshalling(Parcel &parcel);
};

inline UniqueFd DuplicateManifestFd(int32_t fd)
{
    if (fd < 0) {
        return UniqueFd(-1);
    }
    return UniqueFd(dup(fd));
}
} // namespace OHOS::FileManagement::Backup

#endif // OHOS_FILEMGMT_BACKUP_BACKUP_INCREMENTAL_DATA_H
