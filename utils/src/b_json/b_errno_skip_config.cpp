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

#include "b_json/b_errno_skip_config.h"

#include <memory>
#include <string>
#include <utility>

#include "b_resources/b_constants.h"
#include "filemgmt_libhilog.h"
#include "json/reader.h"
#include "json/value.h"

namespace OHOS::FileManagement::Backup {
using namespace std;

bool BErrnoSkipConfig::ParseGroup(const Json::Value &item, unordered_map<int32_t, ErrnoGroup> &groups)
{
    if (!item.isObject() || !item.isMember(BConstants::ERRNO_SKIP_ERRNO_JSON) ||
        !item[BConstants::ERRNO_SKIP_ERRNO_JSON].isInt() ||
        !item.isMember(BConstants::ERRNO_SKIP_BUNDLE_NAMES_JSON) ||
        !item[BConstants::ERRNO_SKIP_BUNDLE_NAMES_JSON].isArray()) {
        return false;
    }
    int32_t errnoValue = item[BConstants::ERRNO_SKIP_ERRNO_JSON].asInt();
    if (errnoValue <= 0) {
        return false;
    }

    const Json::Value &names = item[BConstants::ERRNO_SKIP_BUNDLE_NAMES_JSON];
    // 空数组表示所有应用都跳过该错误码
    if (names.empty()) {
        groups[errnoValue].allBundles = true;
        return true;
    }
    ErrnoGroup &group = groups[errnoValue];
    for (const Json::Value &name : names) {
        // 注意 asString().empty() 才是判空串，Value::empty() 只判断容器是否为空
        if (!name.isString() || name.asString().empty()) {
            continue;
        }
        if (group.bundleNames.size() >= BConstants::MAX_ERRNO_SKIP_BUNDLE_COUNT) {
            break;
        }
        group.bundleNames.emplace(name.asString());
    }
    // 数组内无合法包名时该分组不生效，避免留下空分组让调用方误判解析成功
    if (group.bundleNames.empty()) {
        if (!group.allBundles) {
            groups.erase(errnoValue);
        }
        return false;
    }
    return true;
}

bool BErrnoSkipConfig::Parse(const Json::Value &value, unordered_map<int32_t, ErrnoGroup> &groups)
{
    if (!value.isArray()) {
        return false;
    }
    bool parsed = false;
    for (const Json::Value &item : value) {
        parsed = ParseGroup(item, groups) || parsed;
    }
    return parsed;
}

bool BErrnoSkipConfig::RefreshFromJson(const string &configJson)
{
    unordered_map<int32_t, ErrnoGroup> groups;
    bool ok = false;
    if (!configJson.empty()) {
        Json::Value root;
        Json::CharReaderBuilder builder;
        builder["collectComments"] = false;
        std::unique_ptr<Json::CharReader> reader(builder.newCharReader());
        const char *begin = configJson.data();
        const char *end = begin + configJson.size();
        if (reader != nullptr && reader->parse(begin, end, &root, nullptr) && root.isObject() &&
            root.isMember(BConstants::ERRNO_SKIP_CONFIG_KEY)) {
            ok = Parse(root[BConstants::ERRNO_SKIP_CONFIG_KEY], groups);
        }
    }

    groups_ = std::move(groups);
    HILOGI("Refresh errno skip config %{public}s, group:%{public}zu", ok ? "ok" : "fail", groups_.size());
    return ok;
}

bool BErrnoSkipConfig::Hit(const ErrnoGroup &group, const string &bundleName)
{
    return group.allBundles || group.bundleNames.count(bundleName) > 0;
}

set<int32_t> BErrnoSkipConfig::GetSkipErrno(const string &bundleName) const
{
    set<int32_t> skipErrno;
    if (bundleName.empty()) {
        return skipErrno;
    }
    for (const auto &item : groups_) {
        if (Hit(item.second, bundleName)) {
            skipErrno.emplace(item.first);
        }
    }
    return skipErrno;
}
} // namespace OHOS::FileManagement::Backup
