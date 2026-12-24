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
 
#include <gtest/gtest.h>

#include "bstring_raw_data.h"

namespace OHOS::FileManagement::Backup {
using namespace std;

namespace {
constexpr uint32_t HEADER_LEN = sizeof(uint32_t);
const string SENTINEL = "SENTINEL";

string BuildSerialized(const string &payload)
{
    uint32_t length = static_cast<uint32_t>(payload.length());
    string buf(HEADER_LEN + length, '\0');
    memcpy_s(buf.data(), buf.size(), &length, HEADER_LEN);
    if (length > 0) {
        memcpy_s(buf.data() + HEADER_LEN, length, payload.data(), length);
    }
    return buf;
}
} // namespace

class BStringRawDataTest : public testing::Test {
public:
    static void SetUpTestCase(void) {};
    static void TearDownTestCase() {};
    void SetUp() override {};
    void TearDown() override {};
};

/**
 * @tc.number: SUB_BStringRawData_Marshalling_0100
 * @tc.name: SUB_BStringRawData_Marshalling_0100
 * @tc.desc: Marshalling normal input produces 4-byte length header plus payload.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: finding488
 */
HWTEST_F(BStringRawDataTest, SUB_BStringRawData_Marshalling_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BStringRawDataTest-begin SUB_BStringRawData_Marshalling_0100";
    BStringRawData raw;
    const string in = "hello bstring raw data";
    EXPECT_EQ(raw.Marshalling(in), 0);
    EXPECT_EQ(raw.size, HEADER_LEN + in.length());
    ASSERT_NE(raw.data, nullptr);
    const string expected = BuildSerialized(in);
    ASSERT_EQ(raw.serializedData.size(), expected.size());
    EXPECT_EQ(memcmp(raw.serializedData.data(), expected.data(), expected.size()), 0);
    GTEST_LOG_(INFO) << "BStringRawDataTest-end SUB_BStringRawData_Marshalling_0100";
}

/**
 * @tc.number: SUB_BStringRawData_Marshalling_0101
 * @tc.name: SUB_BStringRawData_Marshalling_0101
 * @tc.desc: Marshalling empty input succeeds and produces header only.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: finding488
 */
HWTEST_F(BStringRawDataTest, SUB_BStringRawData_Marshalling_0101, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BStringRawDataTest-begin SUB_BStringRawData_Marshalling_0101";
    BStringRawData raw;
    const string in;
    EXPECT_EQ(raw.Marshalling(in), 0);
    EXPECT_EQ(raw.size, HEADER_LEN);
    const uint32_t header = 0;
    ASSERT_EQ(raw.serializedData.size(), HEADER_LEN);
    EXPECT_EQ(memcmp(raw.serializedData.data(), &header, HEADER_LEN), 0);
    GTEST_LOG_(INFO) << "BStringRawDataTest-end SUB_BStringRawData_Marshalling_0101";
}

/**
 * @tc.number: SUB_BStringRawData_Marshalling_0102
 * @tc.name: SUB_BStringRawData_Marshalling_0102
 * @tc.desc: Marshalling input larger than 16MB is rejected with EINVAL and no data is produced.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: finding488
 */
HWTEST_F(BStringRawDataTest, SUB_BStringRawData_Marshalling_0102, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BStringRawDataTest-begin SUB_BStringRawData_Marshalling_0102";
    BStringRawData raw;
    const string in(MAX_IPC_STRING_SIZE + 1, 'a');
    EXPECT_EQ(raw.Marshalling(in), EINVAL);
    EXPECT_EQ(raw.size, 0u);
    EXPECT_EQ(raw.data, nullptr);
    EXPECT_TRUE(raw.serializedData.empty());
    GTEST_LOG_(INFO) << "BStringRawDataTest-end SUB_BStringRawData_Marshalling_0102";
}

/**
 * @tc.number: SUB_BStringRawData_Marshalling_0103
 * @tc.name: SUB_BStringRawData_Marshalling_0103
 * @tc.desc: Marshalling input of exactly 16MB is accepted at the boundary.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: finding488
 */
HWTEST_F(BStringRawDataTest, SUB_BStringRawData_Marshalling_0103, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BStringRawDataTest-begin SUB_BStringRawData_Marshalling_0103";
    BStringRawData raw;
    const string in(MAX_IPC_STRING_SIZE, 'a');
    EXPECT_EQ(raw.Marshalling(in), 0);
    EXPECT_EQ(raw.size, HEADER_LEN + MAX_IPC_STRING_SIZE);
    GTEST_LOG_(INFO) << "BStringRawDataTest-end SUB_BStringRawData_Marshalling_0103";
}

/**
 * @tc.number: SUB_BStringRawData_Unmarshalling_0100
 * @tc.name: SUB_BStringRawData_Unmarshalling_0100
 * @tc.desc: Unmarshalling restores the original binary payload after Marshalling.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: finding488
 */
HWTEST_F(BStringRawDataTest, SUB_BStringRawData_Unmarshalling_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BStringRawDataTest-begin SUB_BStringRawData_Unmarshalling_0100";
    BStringRawData raw;
    string in(256, '\0');
    for (size_t i = 0; i < in.length(); i++) {
        in[i] = static_cast<char>(i);
    }
    ASSERT_EQ(raw.Marshalling(in), 0);
    string out = SENTINEL;
    EXPECT_EQ(raw.Unmarshalling(out), 0);
    EXPECT_EQ(out, in);
    GTEST_LOG_(INFO) << "BStringRawDataTest-end SUB_BStringRawData_Unmarshalling_0100";
}

/**
 * @tc.number: SUB_BStringRawData_Unmarshalling_0101
 * @tc.name: SUB_BStringRawData_Unmarshalling_0101
 * @tc.desc: Unmarshalling rejects null data.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: finding488
 */
HWTEST_F(BStringRawDataTest, SUB_BStringRawData_Unmarshalling_0101, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BStringRawDataTest-begin SUB_BStringRawData_Unmarshalling_0101";
    BStringRawData raw;
    raw.size = 8;
    raw.data = nullptr;
    string out = SENTINEL;
    EXPECT_EQ(raw.Unmarshalling(out), EINVAL);
    EXPECT_EQ(out, SENTINEL);
    GTEST_LOG_(INFO) << "BStringRawDataTest-end SUB_BStringRawData_Unmarshalling_0101";
}

/**
 * @tc.number: SUB_BStringRawData_Unmarshalling_0102
 * @tc.name: SUB_BStringRawData_Unmarshalling_0102
 * @tc.desc: Unmarshalling rejects size smaller than the 4-byte header.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: finding488
 */
HWTEST_F(BStringRawDataTest, SUB_BStringRawData_Unmarshalling_0102, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BStringRawDataTest-begin SUB_BStringRawData_Unmarshalling_0102";
    const string buf = BuildSerialized("abcd");
    BStringRawData raw;
    raw.data = buf.data();
    raw.size = HEADER_LEN - 1;
    string out = SENTINEL;
    EXPECT_EQ(raw.Unmarshalling(out), EINVAL);
    EXPECT_EQ(out, SENTINEL);
    GTEST_LOG_(INFO) << "BStringRawDataTest-end SUB_BStringRawData_Unmarshalling_0102";
}

/**
 * @tc.number: SUB_BStringRawData_Unmarshalling_0103
 * @tc.name: SUB_BStringRawData_Unmarshalling_0103
 * @tc.desc: Unmarshalling rejects size larger than 16MB plus header without copying payload.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: finding488
 */
HWTEST_F(BStringRawDataTest, SUB_BStringRawData_Unmarshalling_0103, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BStringRawDataTest-begin SUB_BStringRawData_Unmarshalling_0103";
    const string buf = BuildSerialized("abcd");
    BStringRawData raw;
    raw.data = buf.data();
    raw.size = MAX_IPC_STRING_SIZE + HEADER_LEN + 1;
    string out = SENTINEL;
    EXPECT_EQ(raw.Unmarshalling(out), EINVAL);
    EXPECT_EQ(out, SENTINEL);
    GTEST_LOG_(INFO) << "BStringRawDataTest-end SUB_BStringRawData_Unmarshalling_0103";
}

/**
 * @tc.number: SUB_BStringRawData_Unmarshalling_0104
 * @tc.name: SUB_BStringRawData_Unmarshalling_0104
 * @tc.desc: Unmarshalling rejects a declared length of zero.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: finding488
 */
HWTEST_F(BStringRawDataTest, SUB_BStringRawData_Unmarshalling_0104, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BStringRawDataTest-begin SUB_BStringRawData_Unmarshalling_0104";
    const string buf(HEADER_LEN, '\0');
    BStringRawData raw;
    raw.data = buf.data();
    raw.size = HEADER_LEN;
    string out = SENTINEL;
    EXPECT_EQ(raw.Unmarshalling(out), EINVAL);
    EXPECT_EQ(out, SENTINEL);
    GTEST_LOG_(INFO) << "BStringRawDataTest-end SUB_BStringRawData_Unmarshalling_0104";
}

/**
 * @tc.number: SUB_BStringRawData_Unmarshalling_0105
 * @tc.name: SUB_BStringRawData_Unmarshalling_0105
 * @tc.desc: Unmarshalling rejects a declared length larger than 16MB without copying payload.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: finding488
 */
HWTEST_F(BStringRawDataTest, SUB_BStringRawData_Unmarshalling_0105, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BStringRawDataTest-begin SUB_BStringRawData_Unmarshalling_0105";
    const uint32_t hugeLength = MAX_IPC_STRING_SIZE + 1;
    string buf(HEADER_LEN, '\0');
    memcpy_s(buf.data(), buf.size(), &hugeLength, HEADER_LEN);
    BStringRawData raw;
    raw.data = buf.data();
    raw.size = HEADER_LEN + 4;
    string out = SENTINEL;
    EXPECT_EQ(raw.Unmarshalling(out), EINVAL);
    EXPECT_EQ(out, SENTINEL);
    GTEST_LOG_(INFO) << "BStringRawDataTest-end SUB_BStringRawData_Unmarshalling_0105";
}

/**
 * @tc.number: SUB_BStringRawData_Unmarshalling_0106
 * @tc.name: SUB_BStringRawData_Unmarshalling_0106
 * @tc.desc: Unmarshalling rejects trailing garbage bytes where length plus header differs from size.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: finding488
 */
HWTEST_F(BStringRawDataTest, SUB_BStringRawData_Unmarshalling_0106, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BStringRawDataTest-begin SUB_BStringRawData_Unmarshalling_0106";
    const string payload = "ab";
    string buf = BuildSerialized(payload);
    buf += "cd"; // trailing garbage
    BStringRawData raw;
    raw.data = buf.data();
    raw.size = static_cast<uint32_t>(buf.size());
    string out = SENTINEL;
    EXPECT_EQ(raw.Unmarshalling(out), EINVAL);
    EXPECT_EQ(out, SENTINEL);
    GTEST_LOG_(INFO) << "BStringRawDataTest-end SUB_BStringRawData_Unmarshalling_0106";
}

/**
 * @tc.number: SUB_BStringRawData_RawDataCpy_0100
 * @tc.name: SUB_BStringRawData_RawDataCpy_0100
 * @tc.desc: RawDataCpy copies a valid buffer which can then be restored by Unmarshalling.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: finding488
 */
HWTEST_F(BStringRawDataTest, SUB_BStringRawData_RawDataCpy_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BStringRawDataTest-begin SUB_BStringRawData_RawDataCpy_0100";
    const string payload = "raw copy payload";
    const string buf = BuildSerialized(payload);
    BStringRawData raw;
    raw.size = static_cast<uint32_t>(buf.size());
    EXPECT_EQ(raw.RawDataCpy(buf.data()), 0);
    string out = SENTINEL;
    EXPECT_EQ(raw.Unmarshalling(out), 0);
    EXPECT_EQ(out, payload);
    GTEST_LOG_(INFO) << "BStringRawDataTest-end SUB_BStringRawData_RawDataCpy_0100";
}

/**
 * @tc.number: SUB_BStringRawData_RawDataCpy_0101
 * @tc.name: SUB_BStringRawData_RawDataCpy_0101
 * @tc.desc: RawDataCpy rejects a null source pointer.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: finding488
 */
HWTEST_F(BStringRawDataTest, SUB_BStringRawData_RawDataCpy_0101, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BStringRawDataTest-begin SUB_BStringRawData_RawDataCpy_0101";
    BStringRawData raw;
    raw.size = 8;
    EXPECT_EQ(raw.RawDataCpy(nullptr), EINVAL);
    EXPECT_TRUE(raw.serializedData.empty());
    GTEST_LOG_(INFO) << "BStringRawDataTest-end SUB_BStringRawData_RawDataCpy_0101";
}

/**
 * @tc.number: SUB_BStringRawData_RawDataCpy_0102
 * @tc.name: SUB_BStringRawData_RawDataCpy_0102
 * @tc.desc: RawDataCpy rejects a zero size.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: finding488
 */
HWTEST_F(BStringRawDataTest, SUB_BStringRawData_RawDataCpy_0102, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BStringRawDataTest-begin SUB_BStringRawData_RawDataCpy_0102";
    const string buf = BuildSerialized("abcd");
    BStringRawData raw;
    raw.size = 0;
    EXPECT_EQ(raw.RawDataCpy(buf.data()), EINVAL);
    EXPECT_TRUE(raw.serializedData.empty());
    GTEST_LOG_(INFO) << "BStringRawDataTest-end SUB_BStringRawData_RawDataCpy_0102";
}

/**
 * @tc.number: SUB_BStringRawData_RawDataCpy_0103
 * @tc.name: SUB_BStringRawData_RawDataCpy_0103
 * @tc.desc: RawDataCpy rejects size larger than 16MB plus header and leaves serializedData untouched.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: finding488
 */
HWTEST_F(BStringRawDataTest, SUB_BStringRawData_RawDataCpy_0103, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BStringRawDataTest-begin SUB_BStringRawData_RawDataCpy_0103";
    const string buf = BuildSerialized("abcd");
    BStringRawData raw;
    raw.serializedData = SENTINEL;
    raw.size = MAX_IPC_STRING_SIZE + HEADER_LEN + 1;
    EXPECT_EQ(raw.RawDataCpy(buf.data()), EINVAL);
    EXPECT_EQ(raw.serializedData, SENTINEL);
    GTEST_LOG_(INFO) << "BStringRawDataTest-end SUB_BStringRawData_RawDataCpy_0103";
}
} // namespace OHOS::FileManagement::Backup