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

#include "b_utils/bundle_log_reporter.h"

#include "b_utils/bundle_fingerprint.h"
#include "filemgmt_libhilog.h"

namespace OHOS::FileManagement::Backup {
using namespace std;

namespace {
// hilog 单条上限 4096 字节，此处取 1000 以留足余量给日志前缀与格式化字符
constexpr size_t BUNDLE_LOG_CHUNK_SIZE = 1000;
// 分片内相邻条目之间的逗号分隔符长度
constexpr size_t BUNDLE_LOG_SEPARATOR_SIZE = 1;
} // namespace

BundleLogReporter::BundleLogReporter(const char *stage, bool useFingerprint)
    : stage_(stage == nullptr ? "" : stage), useFingerprint_(useFingerprint)
{}

size_t BundleLogReporter::GetCategoryIndex(const string &category)
{
    for (size_t i = 0; i < categories_.size(); ++i) {
        if (categories_[i].first == category) {
            return i;
        }
    }
    // 首次出现的分类自动登记，调用方无需预先声明分类集合
    categories_.emplace_back(category, CategoryState());
    return categories_.size() - 1;
}

void BundleLogReporter::Emit(const string &category, const string &bundleName)
{
    size_t index = GetCategoryIndex(category);
    categories_[index].second.count++;
    AppendEntry(index, useFingerprint_ ? BundleFingerprint::Generate(bundleName) : bundleName);
}

void BundleLogReporter::AppendEntry(size_t categoryIndex, const string &entry)
{
    CategoryState &state = categories_[categoryIndex].second;
    size_t appendedSize = entry.size() + (state.chunk.empty() ? 0 : BUNDLE_LOG_SEPARATOR_SIZE);
    // 仅在条目边界处切分，保证单条数据不会被拆到两条日志中
    if (!state.chunk.empty() && state.chunk.size() + appendedSize > BUNDLE_LOG_CHUNK_SIZE) {
        FlushChunk(categoryIndex);
    }
    if (!state.chunk.empty()) {
        state.chunk.append(",");
    }
    state.chunk.append(entry);
}

void BundleLogReporter::FlushChunk(size_t categoryIndex)
{
    if (categoryIndex >= categories_.size()) {
        HILOGE("Invalid category index:%{public}zu, total:%{public}zu", categoryIndex, categories_.size());
        return;
    }
    CategoryState &state = categories_[categoryIndex].second;
    if (state.chunk.empty()) {
        return;
    }
    HILOGI("%{public}s, reason:%{public}s, part:%{public}zu, data:%{public}s", stage_,
           categories_[categoryIndex].first.c_str(), ++state.partIndex, state.chunk.c_str());
    state.chunk.clear();
}

void BundleLogReporter::Report()
{
    size_t total = 0;
    for (size_t i = 0; i < categories_.size(); ++i) {
        total += categories_[i].second.count;
        FlushChunk(i);
    }
    HILOGI("%{public}s, total:%{public}zu", stage_, total);
}
} // namespace OHOS::FileManagement::Backup