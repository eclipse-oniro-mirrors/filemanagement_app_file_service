/**
 * Copyright (c) 2026-2026 Huawei Device Co., Ltd.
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
#include "backup_path_utils.h"
#include <cerrno>
#include <string>
#include <system_error>
#include <sys/stat.h>
#include "b_error/b_error.h"
#include "b_resources/b_constants.h"
#include "b_utils/string_utils.h"

namespace OHOS::FileManagement::Backup {
std::string BackupPathUtils::GetRestoreTempPath(const std::string &bundleName, const std::string &hashName)
{
    std::string path = std::string(BConstants::PATH_BUNDLE_BACKUP_HOME).append(BConstants::SA_BUNDLE_BACKUP_RESTORE);
    if (bundleName == BConstants::BUNDLE_FILE_MANAGER) {
        if (StringUtils::IsAncoFile(hashName)) {
            path = BConstants::GetAncoRestoreDir(bundleName);
        } else {
            if (mkdir(std::string(BConstants::PATH_FILEMANAGE_BACKUP_HOME).data(), S_IRWXU) && errno != EEXIST) {
                std::string str =
                    std::string("Failed to create .backup folder.").append(std::generic_category().message(errno));
                throw BError(BError::Codes::EXT_INVAL_ARG, str);
            }
            path = std::string(BConstants::PATH_FILEMANAGE_BACKUP_HOME).append(BConstants::SA_BUNDLE_BACKUP_RESTORE);
        }
    } else if (bundleName == BConstants::BUNDLE_MEDIAL_DATA) {
        path = std::string(BConstants::PATH_MEDIALDATA_BACKUP_HOME).append(BConstants::SA_BUNDLE_BACKUP_RESTORE);
        if (StringUtils::IsAncoFile(hashName)) {
            path = BConstants::GetAncoRestoreDir(bundleName);
        }
    }
    return path;
}

std::string BackupPathUtils::GetRestoreTempPath(const std::string &bundleName)
{
    return GetRestoreTempPath(bundleName, "");
}

std::string BackupPathUtils::GetMigrateFullPath(const std::string &bundleName, const std::string &fileName)
{
    std::string path = GetRestoreTempPath(bundleName, "");
    std::string restoreTag(BConstants::SA_BUNDLE_BACKUP_RESTORE);
    auto pos = fileName.find(restoreTag);
    std::string suffix = (pos != std::string::npos) ? fileName.substr(pos + restoreTag.length()) : "";
    return suffix.empty() ? path : path + suffix;
}
} // namespace OHOS::FileManagement::Backup