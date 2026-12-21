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

#include <gtest/gtest.h>

#include <set>
#include <string>

#include "b_utils/b_bundle_fingerprint.h"

namespace OHOS::FileManagement::Backup {
using namespace std;

class BBundleFingerprintTest : public testing::Test {
public:
    static void SetUpTestCase(void) {};
    static void TearDownTestCase() {};
    void SetUp() {};
    void TearDown() {};
};

/**
 * @tc.number: B_BUNDLE_FINGERPRINT_GENERATE_0100
 * @tc.name: B_BUNDLE_FINGERPRINT_GENERATE_0100
 * @tc.desc: 测试 BBundleFingerprint::Generate 输出定长的 FNV-1a 32 位十六进制指纹
 * @tc.size: SMALL
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BBundleFingerprintTest, B_BUNDLE_FINGERPRINT_GENERATE_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BBundleFingerprintTest-begin B_BUNDLE_FINGERPRINT_GENERATE_0100";
    string fingerprint = BBundleFingerprint::Generate("com.ohos.calendar");
    // 定长 8 位，全部为小写十六进制字符
    EXPECT_EQ(fingerprint.size(), 8);
    EXPECT_EQ(fingerprint.find_first_not_of("0123456789abcdef"), string::npos);
    GTEST_LOG_(INFO) << "BBundleFingerprintTest-end B_BUNDLE_FINGERPRINT_GENERATE_0100";
}

/**
 * @tc.number: B_BUNDLE_FINGERPRINT_GENERATE_0110
 * @tc.name: B_BUNDLE_FINGERPRINT_GENERATE_0110
 * @tc.desc: 测试指纹与 FNV-1a 32 标准值一致，锁定算法参数不被改错
 * @tc.size: SMALL
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BBundleFingerprintTest, B_BUNDLE_FINGERPRINT_GENERATE_0110, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BBundleFingerprintTest-begin B_BUNDLE_FINGERPRINT_GENERATE_0110";
    // 期望值由 FNV-1a 32 标准定义（offset basis 0x811C9DC5、prime 0x01000193）独立算出
    EXPECT_EQ(BBundleFingerprint::Generate("a"), "e40c292c");
    EXPECT_EQ(BBundleFingerprint::Generate("foobar"), "bf9cf968");
    EXPECT_EQ(BBundleFingerprint::Generate("com.ohos.calendar"), "9568400f");
    EXPECT_EQ(BBundleFingerprint::Generate("com.ohos.memo"), "b403df13");
    EXPECT_EQ(BBundleFingerprint::Generate("com.example.myapp"), "bb583d39");
    EXPECT_EQ(BBundleFingerprint::Generate("org.example.myapp"), "4fe6e63e");
    GTEST_LOG_(INFO) << "BBundleFingerprintTest-end B_BUNDLE_FINGERPRINT_GENERATE_0110";
}

/**
 * @tc.number: B_BUNDLE_FINGERPRINT_GENERATE_0200
 * @tc.name: B_BUNDLE_FINGERPRINT_GENERATE_0200
 * @tc.desc: 测试 BBundleFingerprint::Generate 对空包名与单段包名的处理
 * @tc.size: SMALL
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BBundleFingerprintTest, B_BUNDLE_FINGERPRINT_GENERATE_0200, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BBundleFingerprintTest-begin B_BUNDLE_FINGERPRINT_GENERATE_0200";
    // 空包名返回空串
    EXPECT_EQ(BBundleFingerprint::Generate(""), "");
    // 无分隔符的包名同样输出定长指纹
    EXPECT_EQ(BBundleFingerprint::Generate("calendar").size(), 8);
    GTEST_LOG_(INFO) << "BBundleFingerprintTest-end B_BUNDLE_FINGERPRINT_GENERATE_0200";
}

/**
 * @tc.number: B_BUNDLE_FINGERPRINT_GENERATE_0300
 * @tc.name: B_BUNDLE_FINGERPRINT_GENERATE_0300
 * @tc.desc: 测试 BBundleFingerprint::Generate 对特殊字符包名输出的稳定长度
 * @tc.size: SMALL
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BBundleFingerprintTest, B_BUNDLE_FINGERPRINT_GENERATE_0300, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BBundleFingerprintTest-begin B_BUNDLE_FINGERPRINT_GENERATE_0300";
    // 连续分隔符、首尾分隔符、仅分隔符组成的包名均输出定长指纹
    EXPECT_EQ(BBundleFingerprint::Generate("a..b").size(), 8);
    EXPECT_EQ(BBundleFingerprint::Generate(".a.b.").size(), 8);
    EXPECT_EQ(BBundleFingerprint::Generate("...").size(), 8);
    // 内容不同的输入应得到不同指纹
    EXPECT_NE(BBundleFingerprint::Generate("a..b"), BBundleFingerprint::Generate(".a.b."));
    GTEST_LOG_(INFO) << "BBundleFingerprintTest-end B_BUNDLE_FINGERPRINT_GENERATE_0300";
}

/**
 * @tc.number: B_BUNDLE_FINGERPRINT_GENERATE_0400
 * @tc.name: B_BUNDLE_FINGERPRINT_GENERATE_0400
 * @tc.desc: 测试 BBundleFingerprint::Generate 的确定性与区分度
 * @tc.size: SMALL
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BBundleFingerprintTest, B_BUNDLE_FINGERPRINT_GENERATE_0400, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BBundleFingerprintTest-begin B_BUNDLE_FINGERPRINT_GENERATE_0400";
    // 同一输入必须稳定输出，保证多次备份日志可比对
    EXPECT_EQ(BBundleFingerprint::Generate("com.ohos.calendar"), BBundleFingerprint::Generate("com.ohos.calendar"));
    // 同前缀、仅末段不同的包名必须被区分开
    EXPECT_NE(BBundleFingerprint::Generate("com.ohos.calendar"), BBundleFingerprint::Generate("com.ohos.memo"));
    // 前缀不同但长度相同的包名同样必须区分开
    EXPECT_NE(BBundleFingerprint::Generate("com.example.myapp"), BBundleFingerprint::Generate("org.example.myapp"));
    GTEST_LOG_(INFO) << "BBundleFingerprintTest-end B_BUNDLE_FINGERPRINT_GENERATE_0400";
}

/**
 * @tc.number: B_BUNDLE_FINGERPRINT_GENERATE_0500
 * @tc.name: B_BUNDLE_FINGERPRINT_GENERATE_0500
 * @tc.desc: 测试 BBundleFingerprint::Generate 在批量包名下的体积收敛效果
 * @tc.size: SMALL
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BBundleFingerprintTest, B_BUNDLE_FINGERPRINT_GENERATE_0500, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BBundleFingerprintTest-begin B_BUNDLE_FINGERPRINT_GENERATE_0500";
    constexpr size_t bundleCount = 200;
    size_t rawTotal = 0;
    size_t fingerprintTotal = 0;
    for (size_t i = 0; i < bundleCount; ++i) {
        string name = "com.vendor.app" + to_string(i);
        rawTotal += name.size();
        fingerprintTotal += BBundleFingerprint::Generate(name).size();
    }
    // 指纹总长显著小于原始包名总长
    EXPECT_LT(fingerprintTotal, rawTotal);
    GTEST_LOG_(INFO) << "BBundleFingerprintTest-end B_BUNDLE_FINGERPRINT_GENERATE_0500";
}

/**
 * @tc.number: B_BUNDLE_FINGERPRINT_GENERATE_0600
 * @tc.name: B_BUNDLE_FINGERPRINT_GENERATE_0600
 * @tc.desc: 测试批量结构化包名下指纹的唯一性，验证 FNV-1a 32 位的碰撞抵抗能力
 * @tc.size: SMALL
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BBundleFingerprintTest, B_BUNDLE_FINGERPRINT_GENERATE_0600, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BBundleFingerprintTest-begin B_BUNDLE_FINGERPRINT_GENERATE_0600";
    // 构造易碰撞的输入：同一厂商前缀、仅末段递增，模拟真实设备的包名分布
    constexpr size_t bundleCount = 1000;
    set<string> fingerprints;
    for (size_t i = 0; i < bundleCount; ++i) {
        fingerprints.insert(BBundleFingerprint::Generate("com.vendor.app" + to_string(i)));
    }
    // 全部指纹互不相同，说明 32 位 hash 在该量级下无碰撞
    EXPECT_EQ(fingerprints.size(), bundleCount);
    GTEST_LOG_(INFO) << "BBundleFingerprintTest-end B_BUNDLE_FINGERPRINT_GENERATE_0600";
}
} // namespace OHOS::FileManagement::Backup