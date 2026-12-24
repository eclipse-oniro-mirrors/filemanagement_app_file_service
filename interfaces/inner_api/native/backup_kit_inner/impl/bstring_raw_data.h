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

#ifndef OHOS_FILEMGMT_BACKUP_BSTRING_RAW_DATA_H
#define OHOS_FILEMGMT_BACKUP_BSTRING_RAW_DATA_H

#include <errno.h>
#include <string>
#include "securec.h"

namespace OHOS::FileManagement::Backup {

constexpr size_t MAX_IPC_STRING_SIZE = 16 * 1024 * 1024; // 16M
struct BStringRawData {
    uint32_t size = 0;
    const void *data = nullptr;
    std::string serializedData;

    int32_t Marshalling(const std::string &in)
    {
        if (in.length() > MAX_IPC_STRING_SIZE) {
            return EINVAL;
        }
        uint32_t length = in.length();
        serializedData.resize(sizeof(length) + length);
        if (memcpy_s(serializedData.data(), serializedData.size(), &length, sizeof(length)) != 0) {
            return EINVAL;
        }
        if (length > 0 && memcpy_s(serializedData.data() + sizeof(length), length, in.data(), length) != 0) {
            return EINVAL;
        }
 
        data = reinterpret_cast<const void *>(serializedData.data());
        size = serializedData.length();
        return 0;
    }

    int32_t Unmarshalling(std::string &out) const
    {
        constexpr uint32_t headerLen = sizeof(uint32_t);
        if (data == nullptr || size < headerLen || size > MAX_IPC_STRING_SIZE + headerLen) {
            return EINVAL;
        }
        uint32_t length = 0;
        if (memcpy_s(&length, headerLen, data, headerLen) != 0) {
 
            return EINVAL;
        }
        if (length == 0 || length > MAX_IPC_STRING_SIZE || length + headerLen != size) {
            return EINVAL;
        }
        out.assign(static_cast<const char *>(data) + headerLen, length);
        return 0;
    }

    int32_t RawDataCpy(const void *readdata)
    {
        if (readdata == nullptr || size == 0 || size > MAX_IPC_STRING_SIZE + sizeof(uint32_t)) {
            return EINVAL;
        }
        serializedData.assign(static_cast<const char *>(readdata), size);
        data = reinterpret_cast<const void *>(serializedData.data());
        return 0;
    }
};
} // namespace OHOS::FileManagement::Backup

#endif
