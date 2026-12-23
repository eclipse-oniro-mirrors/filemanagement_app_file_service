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
#include <map>
#include <string>
#include <unistd.h>
#include <utility>
#include <vector>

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
          manifestFd(fd.Get() < 0 ? nullptr : std::make_shared<UniqueFd>(std::move(fd))),
          backupParameters(std::move(parameters)),
          backupPriority(priority)
    {
    }
    ~BIncrementalData() override = default;

    int32_t GetManifestFd() const
    {
        return manifestFd ? manifestFd->Get() : -1;
    }

    bool ReadFromParcel(Parcel &parcel);
    bool Marshalling(Parcel &parcel) const override;
    static BIncrementalData *Unmarshalling(Parcel &parcel);
};

using ManifestFdOwnerMap = std::map<int32_t, std::shared_ptr<UniqueFd>>;

/**
 * @brief Take ownership of a manifest descriptor handed over by the caller.
 *
 * The descriptor is owned by the framework from this point on and is closed
 * when the returned owner (and every copy of it) is destroyed. Repeated
 * descriptors in one batch share one owner so they are closed only once.
 *
 * @param fd Descriptor handed over by the caller.
 * @param ownedFds Owners already created for the current batch.
 * @return Owning descriptor, or nullptr when the input is invalid.
 */
inline std::shared_ptr<UniqueFd> AdoptManifestFd(int32_t fd, ManifestFdOwnerMap &ownedFds)
{
    if (fd < 0) {
        return nullptr;
    }
    auto it = ownedFds.find(fd);
    if (it != ownedFds.end()) {
        return it->second;
    }
    auto ownedFd = std::make_shared<UniqueFd>(fd);
    ownedFds.emplace(fd, ownedFd);
    return ownedFd;
}

/**
 * @brief Drop the manifest descriptors carried by a list of records.
 *
 * @param incrementalDataList Records to sanitize.
 */
inline void ResetIncrementalDataFds(std::vector<BIncrementalData> &incrementalDataList)
{
    for (auto &data : incrementalDataList) {
        data.manifestFd.reset();
    }
}
} // namespace OHOS::FileManagement::Backup

#endif // OHOS_FILEMGMT_BACKUP_BACKUP_INCREMENTAL_DATA_H
