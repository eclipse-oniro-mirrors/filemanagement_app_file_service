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

#include "geturifrompathwithextname_fuzzer.h"

#include <cstddef>
#include <cstdint>
#include <fuzzer/FuzzedDataProvider.h>
#include <string>

#include "common_func.h"

namespace OHOS {
constexpr size_t MIN_SIZE = 2;
constexpr size_t MAX_STRING_LENGTH = 256;


/*
 * The input is split into two strings which are fed to
 * CommonFunc::GetUriFromPathWithExtName(path, extensionName):
 *   data[0]                    : length of the path part (mod size)
 *   data[1 .. 1 + pathLen)     : path
 *   data[1 + pathLen .. size)  : extensionName
 */
bool FuzzGetUriFromPathWithExtName(const uint8_t *data, size_t size)
{
    if ((data == nullptr) || (size < MIN_SIZE)) {
        return false;
    }

    FuzzedDataProvider fdp(data, size);
    std::string path = fdp.ConsumeRandomLengthString(MAX_STRING_LENGTH);
    std::string extensionName = fdp.ConsumeRemainingBytesAsString();

    OHOS::AppFileService::CommonFunc::GetUriFromPathWithExtName(path, extensionName);
    return true;
}
} // namespace OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    /* Run your code on data */
    OHOS::FuzzGetUriFromPathWithExtName(data, size);
    return 0;
}
