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
#ifndef OHOS_FILEMGMT_BACKUP_PATH_UTILS_H
#define OHOS_FILEMGMT_BACKUP_PATH_UTILS_H

#include <string>

namespace OHOS::FileManagement::Backup {
class BackupPathUtils {
public:
    static std::string GetRestoreTempPath(const std::string &bundleName);
    static std::string GetRestoreTempPath(const std::string &bundleName, const std::string &hashName);
    static std::string GetMigrateFullPath(const std::string &bundleName, const std::string &fileName);
};
} // namespace OHOS::FileManagement::Backup
#endif // OHOS_FILEMGMT_BACKUP_PATH_UTILS_H