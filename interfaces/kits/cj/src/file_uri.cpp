/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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

#include "file_uri.h"

#include <unistd.h>

// The innerkits header shares the name "file_uri.h" with this directory, and
// quote-include prefers the current directory, so reference the native one by
// its unique relative path.
#include "../../../innerkits/native/file_uri/include/file_uri.h"

#include "common_func.h"
#include "log.h"
#include "sandbox_helper.h"

using namespace std;

namespace OHOS {
namespace CJSystemapi {
namespace FileUri {

const std::string FILE_SCHEME_PREFIX = "file://";
string FileUriImpl::GetName()
{
    return fileUri_->GetName();
}

string FileUriImpl::GetPath()
{
    // Delegate to the native GetRealPath() (the same function behind the
    // ArkTS "path" property) so cross-app, media and network authorities are
    // mapped instead of being dropped.
    return fileUri_->GetRealPath();
}

string FileUriImpl::ToString()
{
    return fileUri_->ToString();
}

FileUriImpl::FileUriImpl(const string &uriOrPath)
    : fileUri_(std::make_unique<OHOS::AppFileService::ModuleFileUri::FileUri>(uriOrPath))
{}

FileUriImpl::~FileUriImpl() = default;

}
}  // namespace CJSystemapi
}  // namespace OHOS