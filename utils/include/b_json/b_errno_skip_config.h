/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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

#ifndef OHOS_FILEMGMT_BACKUP_B_ERRNO_SKIP_CONFIG_H
#define OHOS_FILEMGMT_BACKUP_B_ERRNO_SKIP_CONFIG_H

#include <cstdint>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>

#include "json/json.h"

namespace OHOS::FileManagement::Backup {
/**
 * @brief 扩展打开文件错误码跳过配置
 *
 * 配置由 enhanceService 下发，SA 侧解析后按应用取出需跳过的错误码列表，结构如下：
 * @code
 * {
 *     "errnoSkipConfig": [
 *         {"errno": 2,  "bundleNames": ["com.example.a"]},
 *         {"errno": 13, "bundleNames": []}
 *     ]
 * }
 * @endcode
 * 每个分组表示打开文件返回对应 errno 时跳过该文件：
 * - bundleNames 非空时，仅这些包名跳过；
 * - bundleNames 为空数组时，所有应用都跳过；
 * - 同一包名可出现在多个分组中，跳过集合取并集。
 *
 * 配置缺失或非法时为空配置，即保持原有“打开失败即上报错误”的行为。
 */
class BErrnoSkipConfig {
public:
    BErrnoSkipConfig() = default;
    ~BErrnoSkipConfig() = default;

    /**
     * @brief 用 json 重置配置
     *
     * @param configJson SA 透传的配置内容
     * @return 解析出至少一个有效分组返回 true；内容为空或非法时清空并返回 false
     * @note 解析失败时返回 false，并以空配置整体替换现有内容
     */
    bool RefreshFromJson(const std::string &configJson);

    /**
     * @brief 获取应用打开文件时需要跳过的错误码集合
     *
     * @param bundleName 应用包名
     * @return 需跳过的错误码集合；未配置时为空集合
     */
    std::set<int32_t> GetSkipErrno(const std::string &bundleName) const;

private:
    /**
     * @brief 单个错误码分组的配置
     */
    struct ErrnoGroup {
        // 该 errno 是否对所有应用生效，对应 bundleNames 为空数组
        bool allBundles {false};
        // 该 errno 需要跳过的具体包名
        std::unordered_set<std::string> bundleNames;
    };

    /**
     * @brief 解析配置分组数组
     *
     * @param value 分组数组节点
     * @param groups errno 到分组配置的映射
     * @return 解析出至少一个有效分组返回 true
     */
    static bool Parse(const Json::Value &value, std::unordered_map<int32_t, ErrnoGroup> &groups);

    /**
     * @brief 解析单个分组
     *
     * @param item 分组节点
     * @param groups errno 到分组配置的映射
     * @return 解析成功返回 true
     */
    static bool ParseGroup(const Json::Value &item, std::unordered_map<int32_t, ErrnoGroup> &groups);

    /**
     * @brief 判断分组是否命中指定包名
     *
     * @param group 分组配置
     * @param bundleName 应用包名
     * @return 命中返回 true
     */
    static bool Hit(const ErrnoGroup &group, const std::string &bundleName);

    // errno 到分组配置的映射
    std::unordered_map<int32_t, ErrnoGroup> groups_;
};
} // namespace OHOS::FileManagement::Backup

#endif // OHOS_FILEMGMT_BACKUP_B_ERRNO_SKIP_CONFIG_H