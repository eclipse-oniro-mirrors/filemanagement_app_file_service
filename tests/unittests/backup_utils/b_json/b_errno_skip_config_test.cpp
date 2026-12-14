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

#include <cerrno>
#include <set>
#include <string>

#include <gtest/gtest.h>

#include "b_json/b_errno_skip_config.h"
#include "b_resources/b_constants.h"

namespace OHOS::FileManagement::Backup {
using namespace std;
using namespace testing;

namespace {
const string BUNDLE_A = "com.example.a";
const string BUNDLE_B = "com.example.b";

// 只让 com.example.a 跳过 errno 2，所有应用跳过 errno 13
const string VALID_JSON =
    R"({"errnoSkipConfig":[{"errno":2,"bundleNames":["com.example.a"]},{"errno":13,"bundleNames":[]}]})";
} // namespace

class BErrnoSkipConfigTest : public testing::Test {
public:
    static void SetUpTestCase(void) {};
    static void TearDownTestCase(void) {};
    void SetUp() override {};
    void TearDown() override {};

protected:
    BErrnoSkipConfig config_;
};

/**
 * @tc.number: SUB_B_Errno_Skip_Config_0100
 * @tc.name: B_Errno_Skip_Config_0100
 * @tc.desc: 测试按包名获取需跳过的错误码集合
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(BErrnoSkipConfigTest, B_Errno_Skip_Config_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BErrnoSkipConfigTest-begin B_Errno_Skip_Config_0100";
    ASSERT_TRUE(config_.RefreshFromJson(VALID_JSON));

    // com.example.a：仅跳过 2，13 对所有应用生效
    set<int32_t> skipA = config_.GetSkipErrno(BUNDLE_A);
    EXPECT_EQ(skipA.count(BConstants::ERRNO_FILE_NOT_FOUND), 1);
    EXPECT_EQ(skipA.count(EACCES), 1);

    // com.example.b：未在 2 的分组中，只跳过对所有应用生效的 13
    set<int32_t> skipB = config_.GetSkipErrno(BUNDLE_B);
    EXPECT_EQ(skipB.count(BConstants::ERRNO_FILE_NOT_FOUND), 0);
    EXPECT_EQ(skipB.count(EACCES), 1);

    // 空包名返回空集合
    EXPECT_TRUE(config_.GetSkipErrno("").empty());
    GTEST_LOG_(INFO) << "BErrnoSkipConfigTest-end B_Errno_Skip_Config_0100";
}

/**
 * @tc.number: SUB_B_Errno_Skip_Config_0200
 * @tc.name: B_Errno_Skip_Config_0200
 * @tc.desc: 测试同包名可跳过多个错误码，未配置的错误码不在集合中
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(BErrnoSkipConfigTest, B_Errno_Skip_Config_0200, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BErrnoSkipConfigTest-begin B_Errno_Skip_Config_0200";
    const string json = R"({"errnoSkipConfig":[
        {"errno":2,"bundleNames":["com.example.a"]},
        {"errno":13,"bundleNames":["com.example.a"]}
    ]}})";
    ASSERT_TRUE(config_.RefreshFromJson(json));
    set<int32_t> skipA = config_.GetSkipErrno(BUNDLE_A);
    EXPECT_EQ(skipA.size(), 2);
    EXPECT_EQ(skipA.count(BConstants::ERRNO_FILE_NOT_FOUND), 1);
    EXPECT_EQ(skipA.count(EACCES), 1);
    // 未配置的错误码不在集合中
    EXPECT_EQ(skipA.count(EIO), 0);
    GTEST_LOG_(INFO) << "BErrnoSkipConfigTest-end B_Errno_Skip_Config_0200";
}

/**
 * @tc.number: SUB_B_Errno_Skip_Config_0300
 * @tc.name: B_Errno_Skip_Config_0300
 * @tc.desc: 测试同一 errno 多组取并集，存在空数组时对所有应用生效
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(BErrnoSkipConfigTest, B_Errno_Skip_Config_0300, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BErrnoSkipConfigTest-begin B_Errno_Skip_Config_0300";
    const string json = R"({"errnoSkipConfig":[
        {"errno":2,"bundleNames":["com.example.a"]},
        {"errno":2,"bundleNames":["com.example.b"]}
    ]}})";
    ASSERT_TRUE(config_.RefreshFromJson(json));
    EXPECT_EQ(config_.GetSkipErrno(BUNDLE_A).count(BConstants::ERRNO_FILE_NOT_FOUND), 1);
    EXPECT_EQ(config_.GetSkipErrno(BUNDLE_B).count(BConstants::ERRNO_FILE_NOT_FOUND), 1);
    EXPECT_EQ(config_.GetSkipErrno("com.example.c").count(BConstants::ERRNO_FILE_NOT_FOUND), 0);

    // 同一 errno 再加一个空数组分组，对该 errno 所有应用生效
    const string jsonAll = R"({"errnoSkipConfig":[
        {"errno":2,"bundleNames":["com.example.a"]},
        {"errno":2,"bundleNames":[]}
    ]}})";
    ASSERT_TRUE(config_.RefreshFromJson(jsonAll));
    EXPECT_EQ(config_.GetSkipErrno("com.example.c").count(BConstants::ERRNO_FILE_NOT_FOUND), 1);
    GTEST_LOG_(INFO) << "BErrnoSkipConfigTest-end B_Errno_Skip_Config_0300";
}

/**
 * @tc.number: SUB_B_Errno_Skip_Config_0400
 * @tc.name: B_Errno_Skip_Config_0400
 * @tc.desc: 测试空内容、非法 json、结构错误时返回空集合
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(BErrnoSkipConfigTest, B_Errno_Skip_Config_0400, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BErrnoSkipConfigTest-begin B_Errno_Skip_Config_0400";
    EXPECT_FALSE(config_.RefreshFromJson(""));
    EXPECT_TRUE(config_.GetSkipErrno(BUNDLE_A).empty());

    EXPECT_FALSE(config_.RefreshFromJson("{invalid"));
    EXPECT_TRUE(config_.GetSkipErrno(BUNDLE_A).empty());

    // 外层不是数组
    EXPECT_FALSE(config_.RefreshFromJson(R"({"errnoSkipConfig":{"errno":2}})"));
    // 缺失外层字段
    EXPECT_FALSE(config_.RefreshFromJson(R"([{"errno":2,"bundleNames":["com.example.a"]}])"));
    // 缺 errno
    EXPECT_FALSE(config_.RefreshFromJson(R"({"errnoSkipConfig":[{"bundleNames":["com.example.a"]}]})"));
    // 缺 bundleNames
    EXPECT_FALSE(config_.RefreshFromJson(R"({"errnoSkipConfig":[{"errno":2}]})"));
    // errno 非正整数
    EXPECT_FALSE(config_.RefreshFromJson(R"({"errnoSkipConfig":[{"errno":0,"bundleNames":["com.example.a"]}]})"));
    EXPECT_FALSE(config_.RefreshFromJson(R"({"errnoSkipConfig":[{"errno":-1,"bundleNames":["com.example.a"]}]})"));
    EXPECT_TRUE(config_.GetSkipErrno(BUNDLE_A).empty());
    GTEST_LOG_(INFO) << "BErrnoSkipConfigTest-end B_Errno_Skip_Config_0400";
}

/**
 * @tc.number: SUB_B_Errno_Skip_Config_0500
 * @tc.name: B_Errno_Skip_Config_0500
 * @tc.desc: 测试非法元素被过滤、重复项去重，以及重新加载整体替换
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(BErrnoSkipConfigTest, B_Errno_Skip_Config_0500, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BErrnoSkipConfigTest-begin B_Errno_Skip_Config_0500";
    const string json = R"({"errnoSkipConfig":[
        {"errno":2,"bundleNames":["com.example.a","","com.example.a",123,null]}
    ]}})";
    ASSERT_TRUE(config_.RefreshFromJson(json));
    EXPECT_EQ(config_.GetSkipErrno(BUNDLE_A).count(BConstants::ERRNO_FILE_NOT_FOUND), 1);
    EXPECT_TRUE(config_.GetSkipErrno(BUNDLE_B).empty());

    // 重新加载后旧配置被替换
    ASSERT_TRUE(config_.RefreshFromJson(
        R"({"errnoSkipConfig":[{"errno":2,"bundleNames":["com.example.b"]}]})"));
    EXPECT_TRUE(config_.GetSkipErrno(BUNDLE_A).empty());
    EXPECT_EQ(config_.GetSkipErrno(BUNDLE_B).count(BConstants::ERRNO_FILE_NOT_FOUND), 1);

    // 解析失败时清空
    EXPECT_FALSE(config_.RefreshFromJson("{invalid"));
    EXPECT_TRUE(config_.GetSkipErrno(BUNDLE_B).empty());
    GTEST_LOG_(INFO) << "BErrnoSkipConfigTest-end B_Errno_Skip_Config_0500";
}
/**
 * @tc.number: SUB_B_Errno_Skip_Config_0600
 * @tc.name: B_Errno_Skip_Config_0600
 * @tc.desc: 测试分组内只有非法元素时不生效，且不覆盖已有的全体生效同 errno 分组
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(BErrnoSkipConfigTest, B_Errno_Skip_Config_0600, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BErrnoSkipConfigTest-begin B_Errno_Skip_Config_0600";
    // 分组内只有非法元素：该分组不生效
    EXPECT_FALSE(config_.RefreshFromJson(R"({"errnoSkipConfig":[{"errno":2,"bundleNames":[123,null,""]}]})"));
    EXPECT_TRUE(config_.GetSkipErrno(BUNDLE_A).empty());

    // 已有全体生效分组时，后一个全非法分组不影响前一个分组
    const string json = R"({"errnoSkipConfig":[
        {"errno":13,"bundleNames":[]},
        {"errno":13,"bundleNames":[123]}
    ]}})";
    EXPECT_TRUE(config_.RefreshFromJson(json));
    EXPECT_EQ(config_.GetSkipErrno(BUNDLE_A).count(EACCES), 1);
    EXPECT_EQ(config_.GetSkipErrno(BUNDLE_B).count(EACCES), 1);
    GTEST_LOG_(INFO) << "BErrnoSkipConfigTest-end B_Errno_Skip_Config_0600";
}
} // namespace OHOS::FileManagement::Backup