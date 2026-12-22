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

#ifndef OHOS_FILEMGMT_BACKUP_B_BUNDLE_LOG_REPORTER_H
#define OHOS_FILEMGMT_BACKUP_B_BUNDLE_LOG_REPORTER_H

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace OHOS::FileManagement::Backup {

/**
 * @brief 包名分类日志打印器，按分类名累积包名，达到分片阈值即输出
 *
 * 分类由首次 Add 的类别名自动登记，调用方无需预定义分类数量。
 * 支持指纹模式与明文模式，由构造参数控制；指纹模式下输出定长十六进制串，
 * 体积小且不可逆，适合大规模包名集合的维测输出。
 */
class BundleLogReporter {
public:
    /**
     * @brief 构造打印器
     *
     * @param stage 日志场景标识，通常传入调用方的 __FUNCTION__
     * @param useFingerprint true 时输出包名指纹，false 时输出完整包名
     */
    BundleLogReporter(const char *stage, bool useFingerprint);

    /**
     * @brief 发出一个包名到指定分类，累积达到分片阈值时立即输出该分片
     *
     * @param category 分类名，首次出现时自动登记，如 "unsupportedApp"
     * @param bundleName 包名，为空时按指纹模式规则输出空串占位
     */
    void Emit(const std::string &category, const std::string &bundleName);

    /**
     * @brief 输出各分类尚未满阈值的残余分片，并汇总总条数
     */
    void Report();

private:
    // 单个分类的累积状态：待输出分片、累计条数、已输出分片序号
    struct CategoryState {
        std::string chunk;
        size_t count = 0;
        size_t partIndex = 0;
    };

    // 查找分类下标，不存在时自动登记
    size_t GetCategoryIndex(const std::string &category);

    // 边拼接边判断阈值，仅在条目边界处切分，保证单条数据不被拆到两条日志中
    void AppendEntry(size_t categoryIndex, const std::string &entry);

    // 输出并清空指定分类的待输出分片
    void FlushChunk(size_t categoryIndex);

    std::vector<std::pair<std::string, CategoryState>> categories_;
    const char *stage_;
    bool useFingerprint_;
};

} // namespace OHOS::FileManagement::Backup
#endif // OHOS_FILEMGMT_BACKUP_B_BUNDLE_LOG_REPORTER_H