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

#include "ext_runtime_config.h"

#include <shared_mutex>
#include <utility>

#include "b_resources/b_constants.h"
#include "filemgmt_libhilog.h"

namespace OHOS::FileManagement::Backup {
using namespace std;

ExtRuntimeConfig &ExtRuntimeConfig::GetInstance()
{
    // 进程级唯一实例，首次调用时构造；析构私有且不清理资源，无需担心退出顺序
    static ExtRuntimeConfig instance;
    return instance;
}

void ExtRuntimeConfig::InitFromWant(const AAFwk::Want &want)
{
    // Want 中未下发该参数时返回空列表，此时仅保留默认的无权限错误码
    LoadSkipErrno(want.GetIntArrayParam(BConstants::EXTENSION_SKIP_ERRNO_PARA));
}

void ExtRuntimeConfig::LoadSkipErrno(const vector<int> &errnoList)
{
    set<int32_t> skipErrno(errnoList.begin(), errnoList.end());
    string errnoStr;
    for (int32_t errnoValue : skipErrno) {
        errnoStr.append(to_string(errnoValue)).append(" ");
    }
    unique_lock<shared_mutex> autoLock(mutex_);
    skipErrno_ = std::move(skipErrno);
    HILOGI("Skip errno loaded:[%{public}s]", errnoStr.c_str());
}

bool ExtRuntimeConfig::IsSkipErrno(int32_t errCode) const
{
    // 无权限错误码为原有默认跳过项，下发列表在其基础上追加
    if (errCode == BConstants::ERRNO_NO_PERMISSION) {
        return true;
    }
    shared_lock<shared_mutex> autoLock(mutex_);
    return skipErrno_.count(errCode) > 0;
}

void ExtRuntimeConfig::ClearSkipErrno()
{
    unique_lock<shared_mutex> autoLock(mutex_);
    skipErrno_.clear();
}

set<int32_t> ExtRuntimeConfig::GetSkipErrno() const
{
    shared_lock<shared_mutex> autoLock(mutex_);
    return skipErrno_;
}
} // namespace OHOS::FileManagement::Backup