/*
 * Copyright (c) 2025-2026 Huawei Device Co., Ltd.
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

#ifndef OHOS_FILEMGMT_BACKUP_B_BUNDLE_FINGERPRINT_H
#define OHOS_FILEMGMT_BACKUP_B_BUNDLE_FINGERPRINT_H

#include <string>

namespace OHOS::FileManagement::Backup {

/**
 * @brief 包名指纹生成器，将包名映射为定长 8 位十六进制串，如 "9568400f"。
 *
 * 用于在 DFX 日志中以低体积标识包名集合，指纹不可逆。
 */
class BBundleFingerprint {
public:
    /**
     * @brief 生成包名指纹
     *
     * @param bundleName 包名
     *
     * @return std::string 8 位小写十六进制串，bundleName 为空时返回空串
     */
    static std::string Generate(const std::string &bundleName);
};

} // namespace OHOS::FileManagement::Backup
#endif // OHOS_FILEMGMT_BACKUP_B_BUNDLE_FINGERPRINT_H