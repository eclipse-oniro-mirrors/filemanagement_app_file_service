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

#include "b_utils/b_bundle_fingerprint.h"

#include <cstdint>

namespace OHOS::FileManagement::Backup {
using namespace std;

namespace {
// FNV-1a 32 位 hash 的初始值与质数乘子，参见 RFC 草案 draft-eastlake-fnv
constexpr uint32_t FNV1A_OFFSET_BASIS = 0x811C9DC5;
constexpr uint32_t FNV1A_PRIME = 0x01000193;
constexpr size_t HEX_DIGIT_COUNT = sizeof(uint32_t) * 2;
constexpr size_t HEX_NIBBLE_BITS = 4;
constexpr uint32_t HEX_NIBBLE_MASK = 0xF;

uint32_t Fnv1a32(const string &data)
{
    uint32_t hash = FNV1A_OFFSET_BASIS;
    for (unsigned char byte : data) {
        hash ^= static_cast<uint32_t>(byte);
        // 乘法进位溢出是 FNV 固有语义，先用 64 位运算再截断低 32 位，
        // 结果与标准一致，同时避开 unsigned-integer-overflow 检查误报
        hash = static_cast<uint32_t>(static_cast<uint64_t>(hash) * FNV1A_PRIME);
    }
    return hash;
}

void AppendHexSuffix(uint32_t hash, string &out)
{
    static const char digits[] = "0123456789abcdef";
    out.reserve(out.size() + HEX_DIGIT_COUNT);
    for (size_t shift = HEX_DIGIT_COUNT; shift > 0; --shift) {
        size_t index = (hash >> ((shift - 1) * HEX_NIBBLE_BITS)) & HEX_NIBBLE_MASK;
        out.push_back(digits[index]);
    }
}
} // namespace

string BBundleFingerprint::Generate(const string &bundleName)
{
    if (bundleName.empty()) {
        return "";
    }
    string fingerprint;
    AppendHexSuffix(Fnv1a32(bundleName), fingerprint);
    return fingerprint;
}
} // namespace OHOS::FileManagement::Backup