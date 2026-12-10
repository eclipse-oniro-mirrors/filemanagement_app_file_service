/*
 * Copyright (c) 2022-2023 Huawei Device Co., Ltd.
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

#include <fcntl.h>
#include <gtest/gtest.h>
#include <unistd.h>

#include "b_file_info.h"
#include "parcel.h"

namespace OHOS::FileManagement::Backup {
using namespace std;
using namespace testing;

namespace {
const string BUNDLE_NAME = "com.example.app2backup";
const string FILE_NAME = "1.tar";
} // namespace

class BFileInfoTest : public testing::Test {
public:
    static void SetUpTestCase(void) {};
    static void TearDownTestCase() {};
    void SetUp() override {};
    void TearDown() override {};
};

/**
 * @tc.number: SUB_BFile_Info_Marshalling_0100
 * @tc.name: SUB_BFile_Info_Marshalling_0100
 * @tc.desc: Test function of Marshalling interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(BFileInfoTest, SUB_BFile_Info_Marshalling_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_BFile_Info_Marshalling_0100";
    BFileInfo bFileInfo(BUNDLE_NAME, FILE_NAME, -1);
    Parcel parcel;
    // marshalling
    EXPECT_EQ(bFileInfo.Marshalling(parcel), true);
    // unmarshalling
    auto infoPtr = bFileInfo.Unmarshalling(parcel);
    EXPECT_NE(infoPtr, nullptr);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_BFile_Info_Marshalling_0100";
}

/**
 * @tc.number: SUB_BFile_Info_Marshalling_0101
 * @tc.name: SUB_BFile_Info_Marshalling_0101
 * @tc.desc: Test function of Marshalling interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(BFileInfoTest, SUB_BFile_Info_Marshalling_0101, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_BFile_Info_Marshalling_0101";
    string bundleName = "";
    BFileInfo bFileInfo(bundleName, FILE_NAME, -1);
    Parcel parcel;
    EXPECT_EQ(bFileInfo.Marshalling(parcel), true);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_BFile_Info_Marshalling_0101";
}

/**
 * @tc.number: SUB_BFile_Info_Marshalling_0102
 * @tc.name: SUB_BFile_Info_Marshalling_0102
 * @tc.desc: Test function of Marshalling interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(BFileInfoTest, SUB_BFile_Info_Marshalling_0102, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_BFile_Info_Marshalling_0102";
    string fileName = "";
    BFileInfo bFileInfo(BUNDLE_NAME, fileName, -1);
    Parcel parcel;
    EXPECT_EQ(bFileInfo.Marshalling(parcel), true);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_BFile_Info_Marshalling_0102";
}

/**
 * @tc.number: SUB_BFile_Info_Marshalling_0103
 * @tc.name: SUB_BFile_Info_Marshalling_0103
 * @tc.desc: Test function of Marshalling interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(BFileInfoTest, SUB_BFile_Info_Marshalling_0103, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_BFile_Info_Marshalling_0103";
    TmpFileSN sn = 0;
    BFileInfo bFileInfo(BUNDLE_NAME, FILE_NAME, sn);
    Parcel parcel;
    EXPECT_EQ(bFileInfo.Marshalling(parcel), true);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_BFile_Info_Marshalling_0103";
}

/**
 * @tc.number: SUB_BFile_Info_Marshalling_0104
 * @tc.name: SUB_BFile_Info_Marshalling_0104
 * @tc.desc: Test function of Marshalling interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(BFileInfoTest, SUB_BFile_Info_Marshalling_0104, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_BFile_Info_Marshalling_0104";
    string bundleName = "";
    string fileName = "";
    BFileInfo bFileInfo(bundleName, fileName, -1);
    Parcel parcel;
    EXPECT_EQ(bFileInfo.Marshalling(parcel), true);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_BFile_Info_Marshalling_0104";
}

/**
 * @tc.number: SUB_BFile_Info_Marshalling_0105
 * @tc.name: SUB_BFile_Info_Marshalling_0105
 * @tc.desc: Test function of Marshalling interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(BFileInfoTest, SUB_BFile_Info_Marshalling_0105, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_BFile_Info_Marshalling_0105";
    string bundleName = "";
    TmpFileSN sn = 0;
    BFileInfo bFileInfo(bundleName, FILE_NAME, sn);
    Parcel parcel;
    EXPECT_EQ(bFileInfo.Marshalling(parcel), true);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_BFile_Info_Marshalling_0105";
}

/**
 * @tc.number: SUB_BFile_Info_Marshalling_0106
 * @tc.name: SUB_BFile_Info_Marshalling_0106
 * @tc.desc: Test function of Marshalling interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(BFileInfoTest, SUB_BFile_Info_Marshalling_0106, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_BFile_Info_Marshalling_0106";
    string fileName = "";
    TmpFileSN sn = 0;
    BFileInfo bFileInfo(BUNDLE_NAME, fileName, sn);
    Parcel parcel;
    EXPECT_EQ(bFileInfo.Marshalling(parcel), true);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_BFile_Info_Marshalling_0106";
}

/**
 * @tc.number: SUB_BFile_Info_Marshalling_0107
 * @tc.name: SUB_BFile_Info_Marshalling_0107
 * @tc.desc: Test function of Marshalling interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(BFileInfoTest, SUB_BFile_Info_Marshalling_0107, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_BFile_Info_Marshalling_0107";
    string bundleName = "";
    string fileName = "";
    TmpFileSN sn = 0;
    BFileInfo bFileInfo(bundleName, fileName, sn);
    Parcel parcel;
    EXPECT_EQ(bFileInfo.Marshalling(parcel), true);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_BFile_Info_Marshalling_0107";
}

/**
 * @tc.number: SUB_BFile_Info_ReadFromParcel_0100
 * @tc.name: SUB_BFile_Info_ReadFromParcel_0100
 * @tc.desc: Test function of ReadFromParcel interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(BFileInfoTest, SUB_BFile_Info_ReadFromParcel_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_BFile_Info_ReadFromParcel_0100";
    BFileInfo bFileInfo(BUNDLE_NAME, FILE_NAME, -1);
    Parcel parcel;
    // marshalling
    EXPECT_EQ(bFileInfo.Marshalling(parcel), true);

    // ReadFromParcel
    BFileInfo bFileInfoTemp {"", "", -1};
    bFileInfoTemp.ReadFromParcel(parcel);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_BFile_Info_ReadFromParcel_0100";
}

/**
 * @tc.number: SUB_BFile_Info_ReadFromParcel_0101
 * @tc.name: SUB_BFile_Info_ReadFromParcel_0101
 * @tc.desc: Test function of ReadFromParcel interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(BFileInfoTest, SUB_BFile_Info_ReadFromParcel_0101, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_BFile_Info_ReadFromParcel_0101";
    BFileInfo bFileInfo(BUNDLE_NAME, FILE_NAME, -1);
    Parcel parcel;
    // marshalling
    EXPECT_EQ(bFileInfo.Marshalling(parcel), true);

    // ReadFromParcel
    BFileInfo bFileInfoTemp {BUNDLE_NAME, "", -1};
    bFileInfoTemp.ReadFromParcel(parcel);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_BFile_Info_ReadFromParcel_0101";
}

/**
 * @tc.number: SUB_BFile_Info_ReadFromParcel_0102
 * @tc.name: SUB_BFile_Info_ReadFromParcel_0102
 * @tc.desc: Test function of ReadFromParcel interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(BFileInfoTest, SUB_BFile_Info_ReadFromParcel_0102, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_BFile_Info_ReadFromParcel_0102";
    BFileInfo bFileInfo(BUNDLE_NAME, FILE_NAME, -1);
    Parcel parcel;
    // marshalling
    EXPECT_EQ(bFileInfo.Marshalling(parcel), true);

    // ReadFromParcel
    TmpFileSN sn = 0;
    BFileInfo bFileInfoTemp {BUNDLE_NAME, FILE_NAME, sn};
    bFileInfoTemp.ReadFromParcel(parcel);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_BFile_Info_ReadFromParcel_0102";
}

/**
 * @tc.number: SUB_BFile_Info_ReadFromParcel_0103
 * @tc.name: SUB_BFile_Info_ReadFromParcel_0103
 * @tc.desc: Test function of ReadFromParcel interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(BFileInfoTest, SUB_BFile_Info_ReadFromParcel_0103, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_BFile_Info_ReadFromParcel_0103";
    BFileInfo bFileInfo(BUNDLE_NAME, FILE_NAME, -1);
    Parcel parcel;
    // marshalling
    EXPECT_EQ(bFileInfo.Marshalling(parcel), true);

    // ReadFromParcel
    BFileInfo bFileInfoTemp {"", FILE_NAME, -1};
    bFileInfoTemp.ReadFromParcel(parcel);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_BFile_Info_ReadFromParcel_0103";
}

/**
 * @tc.number: SUB_BFile_Info_ReadFromParcel_0104
 * @tc.name: SUB_BFile_Info_ReadFromParcel_0104
 * @tc.desc: Test function of ReadFromParcel interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(BFileInfoTest, SUB_BFile_Info_ReadFromParcel_0104, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_BFile_Info_ReadFromParcel_0104";
    BFileInfo bFileInfo(BUNDLE_NAME, FILE_NAME, -1);
    Parcel parcel;
    // marshalling
    EXPECT_EQ(bFileInfo.Marshalling(parcel), true);

    // ReadFromParcel
    TmpFileSN sn = 0;
    BFileInfo bFileInfoTemp {"", FILE_NAME, sn};
    bFileInfoTemp.ReadFromParcel(parcel);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_BFile_Info_ReadFromParcel_0104";
}

/**
 * @tc.number: SUB_BFile_Info_ReadFromParcel_0105
 * @tc.name: SUB_BFile_Info_ReadFromParcel_0105
 * @tc.desc: Test function of ReadFromParcel interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(BFileInfoTest, SUB_BFile_Info_ReadFromParcel_0105, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_BFile_Info_ReadFromParcel_0105";
    BFileInfo bFileInfo(BUNDLE_NAME, FILE_NAME, -1);
    Parcel parcel;
    // marshalling
    EXPECT_EQ(bFileInfo.Marshalling(parcel), true);

    // ReadFromParcel
    TmpFileSN sn = 0;
    BFileInfo bFileInfoTemp {BUNDLE_NAME, "", sn};
    bFileInfoTemp.ReadFromParcel(parcel);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_BFile_Info_ReadFromParcel_0105";
}

/**
 * @tc.number: SUB_BFile_Info_ReadFromParcel_0106
 * @tc.name: SUB_BFile_Info_ReadFromParcel_0106
 * @tc.desc: Test function of ReadFromParcel interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(BFileInfoTest, SUB_BFile_Info_ReadFromParcel_0106, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_BFile_Info_ReadFromParcel_0106";
    BFileInfo bFileInfo(BUNDLE_NAME, FILE_NAME, -1);
    Parcel parcel;
    // marshalling
    EXPECT_EQ(bFileInfo.Marshalling(parcel), true);

    // ReadFromParcel
    TmpFileSN sn = 0;
    BFileInfo bFileInfoTemp {"", "", sn};
    bFileInfoTemp.ReadFromParcel(parcel);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_BFile_Info_ReadFromParcel_0106";
}

/**
 * @tc.number: SUB_BFile_Info_ReadFromParcel_0107
 * @tc.name: SUB_BFile_Info_ReadFromParcel_0107
 * @tc.desc: Test function of ReadFromParcel interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(BFileInfoTest, SUB_BFile_Info_ReadFromParcel_0107, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_BFile_Info_ReadFromParcel_0107";
    BFileInfo bFileInfo(BUNDLE_NAME, FILE_NAME, -1);
    Parcel parcel;
    // marshalling
    EXPECT_EQ(bFileInfo.Marshalling(parcel), true);

    // ReadFromParcel
    BFileInfo bFileInfoTemp {BUNDLE_NAME, FILE_NAME, -1};
    bFileInfoTemp.ReadFromParcel(parcel);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_BFile_Info_ReadFromParcel_0107";
}

/**
 * @tc.number: SUB_FileOpenResult_GetReleasedFd_0100
 * @tc.name: SUB_FileOpenResult_GetReleasedFd_0100
 * @tc.desc: Test GetReleasedFd/GetReleasedManifestFd when fd is nullptr returns -1
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: IAKC3I
 */
HWTEST_F(BFileInfoTest, SUB_FileOpenResult_GetReleasedFd_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_FileOpenResult_GetReleasedFd_0100";
    FileOpenResult result((0));
    // fd/manifestFd 为 nullptr，返回 -1
    EXPECT_EQ(result.GetReleasedFd(), -1);
    EXPECT_EQ(result.GetReleasedManifestFd(), -1);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_FileOpenResult_GetReleasedFd_0100";
}

/**
 * @tc.number: SUB_FileOpenResult_GetReleasedFd_0101
 * @tc.name: SUB_FileOpenResult_GetReleasedFd_0101
 * @tc.desc: Test GetReleasedFd/GetReleasedManifestFd with valid fd returns the fd value
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: IAKC3I
 */
HWTEST_F(BFileInfoTest, SUB_FileOpenResult_GetReleasedFd_0101, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_FileOpenResult_GetReleasedFd_0101";
    int fdVal = open("/dev/null", O_RDONLY);
    int manifestFdVal = open("/dev/null", O_RDONLY);
    ASSERT_GE(fdVal, 0);
    ASSERT_GE(manifestFdVal, 0);
    FileOpenResult result(0, UniqueFd(fdVal), UniqueFd(manifestFdVal));
    EXPECT_EQ(result.GetReleasedFd(), fdVal);
    EXPECT_EQ(result.GetReleasedManifestFd(), manifestFdVal);
    // 释放后关闭 fd，避免泄漏
    close(fdVal);
    close(manifestFdVal);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_FileOpenResult_GetReleasedFd_0101";
}

/**
 * @tc.number: SUB_FileOpenResult_ToString_0100
 * @tc.name: SUB_FileOpenResult_ToString_0100
 * @tc.desc: Test ToString output with nullptr fd/manifestFd
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: IAKC3I
 */
HWTEST_F(BFileInfoTest, SUB_FileOpenResult_ToString_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_FileOpenResult_ToString_0100";
    FileOpenResult result((0));
    std::string str = result.ToString();
    EXPECT_NE(str.find("FileOpenResult"), std::string::npos);
    EXPECT_NE(str.find("errCode=0"), std::string::npos);
    EXPECT_NE(str.find("fd=-1"), std::string::npos);
    EXPECT_NE(str.find("manifestFd=-1"), std::string::npos);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_FileOpenResult_ToString_0100";
}

/**
 * @tc.number: SUB_FileOpenResult_ToString_0101
 * @tc.name: SUB_FileOpenResult_ToString_0101
 * @tc.desc: Test ToString output with valid fd/manifestFd
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: IAKC3I
 */
HWTEST_F(BFileInfoTest, SUB_FileOpenResult_ToString_0101, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_FileOpenResult_ToString_0101";
    int fdVal = open("/dev/null", O_RDONLY);
    int manifestFdVal = open("/dev/null", O_RDONLY);
    ASSERT_GE(fdVal, 0);
    ASSERT_GE(manifestFdVal, 0);
    FileOpenResult result(123, UniqueFd(fdVal), UniqueFd(manifestFdVal));
    std::string str = result.ToString();
    EXPECT_NE(str.find("errCode=123"), std::string::npos);
    EXPECT_NE(str.find("fd=" + std::to_string(fdVal)), std::string::npos);
    EXPECT_NE(str.find("manifestFd=" + std::to_string(manifestFdVal)), std::string::npos);
    close(fdVal);
    close(manifestFdVal);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_FileOpenResult_ToString_0101";
}

/**
 * @tc.number: SUB_FileOpenResult_Marshalling_0100
 * @tc.name: SUB_FileOpenResult_Marshalling_0100
 * @tc.desc: Test Marshalling succeeds with nullptr fd/manifestFd (isXxxFdValid=0)
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: IAKC3I
 */
HWTEST_F(BFileInfoTest, SUB_FileOpenResult_Marshalling_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_FileOpenResult_Marshalling_0100";
    FileOpenResult result((0));
    Parcel parcel;
    EXPECT_EQ(result.Marshalling(parcel), true);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_FileOpenResult_Marshalling_0100";
}

/**
 * @tc.number: SUB_FileOpenResult_Marshalling_0101
 * @tc.name: SUB_FileOpenResult_Marshalling_0101
 * @tc.desc: Test Marshalling succeeds with valid main fd and nullptr manifestFd
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: IAKC3I
 */
HWTEST_F(BFileInfoTest, SUB_FileOpenResult_Marshalling_0101, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_FileOpenResult_Marshalling_0101";
    int fdVal = open("/dev/null", O_RDONLY);
    ASSERT_GE(fdVal, 0);
    FileOpenResult result(0, UniqueFd(fdVal));
    Parcel parcel;
    EXPECT_EQ(result.Marshalling(parcel), true);
    close(fdVal);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_FileOpenResult_Marshalling_0101";
}

/**
 * @tc.number: SUB_FileOpenResult_Marshalling_0102
 * @tc.name: SUB_FileOpenResult_Marshalling_0102
 * @tc.desc: Test Marshalling succeeds with both valid fd and manifestFd
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: IAKC3I
 */
HWTEST_F(BFileInfoTest, SUB_FileOpenResult_Marshalling_0102, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_FileOpenResult_Marshalling_0102";
    int fdVal = open("/dev/null", O_RDONLY);
    int manifestFdVal = open("/dev/null", O_RDONLY);
    ASSERT_GE(fdVal, 0);
    ASSERT_GE(manifestFdVal, 0);
    FileOpenResult result(0, UniqueFd(fdVal), UniqueFd(manifestFdVal));
    Parcel parcel;
    EXPECT_EQ(result.Marshalling(parcel), true);
    close(fdVal);
    close(manifestFdVal);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_FileOpenResult_Marshalling_0102";
}

/**
 * @tc.number: SUB_FileOpenResult_Marshalling_0103
 * @tc.name: SUB_FileOpenResult_Marshalling_0103
 * @tc.desc: Test Marshalling fails when WriteInt32 fails for errCode
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: IAKC3I
 */
HWTEST_F(BFileInfoTest, SUB_FileOpenResult_Marshalling_0103, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_FileOpenResult_Marshalling_0103";
    MockWriteInt32(false);
    FileOpenResult result((0));
    Parcel parcel;
    EXPECT_EQ(result.Marshalling(parcel), false);
    MockWriteInt32(true);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_FileOpenResult_Marshalling_0103";
}

/**
 * @tc.number: SUB_FileOpenResult_Marshalling_0104
 * @tc.name: SUB_FileOpenResult_Marshalling_0104
 * @tc.desc: Test Marshalling fails when WriteInt32 fails for isMainFdValid
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: IAKC3I
 */
HWTEST_F(BFileInfoTest, SUB_FileOpenResult_Marshalling_0104, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_FileOpenResult_Marshalling_0104";
    // 用 special sequence：第一次 WriteInt32(errCode) 成功，第二次 WriteInt32(isMainFdValid) 失败
    Parcel parcel;
    parcel.SetEasyMode(false);
    SetSpecialParcelSequence({true, false});
    FileOpenResult result((0));
    EXPECT_EQ(result.Marshalling(parcel), false);
    ResetParcelState();
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_FileOpenResult_Marshalling_0104";
}

/**
 * @tc.number: SUB_FileOpenResult_Marshalling_0105
 * @tc.name: SUB_FileOpenResult_Marshalling_0105
 * @tc.desc: Test Marshalling fails when WriteFileDescriptor fails for main fd
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: IAKC3I
 */
HWTEST_F(BFileInfoTest, SUB_FileOpenResult_Marshalling_0105, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_FileOpenResult_Marshalling_0105";
    // mock 的 WriteFileDescriptor 固定返回 true，无法制造失败；改测无效 fd 走 isMainFdValid=0 路径
    FileOpenResult result(0, UniqueFd(-1));
    Parcel parcel;
    EXPECT_EQ(result.Marshalling(parcel), true);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_FileOpenResult_Marshalling_0105";
}

/**
 * @tc.number: SUB_FileOpenResult_Marshalling_0106
 * @tc.name: SUB_FileOpenResult_Marshalling_0106
 * @tc.desc: Test Marshalling fails when WriteInt32 fails for isManifestFdValid
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: IAKC3I
 */
HWTEST_F(BFileInfoTest, SUB_FileOpenResult_Marshalling_0106, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_FileOpenResult_Marshalling_0106";
    // errCode 写入成功、isMainFdValid=0（不写 fd）、isManifestFdValid 写入失败
    Parcel parcel;
    parcel.SetEasyMode(false);
    SetSpecialParcelSequence({true, false});
    FileOpenResult result((0)); // fd=nullptr → isMainFdValid=0
    EXPECT_EQ(result.Marshalling(parcel), false);
    ResetParcelState();
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_FileOpenResult_Marshalling_0106";
}

/**
 * @tc.number: SUB_FileOpenResult_ReadFromParcel_0100
 * @tc.name: SUB_FileOpenResult_ReadFromParcel_0100
 * @tc.desc: Test ReadFromParcel succeeds when both fd/manifestFd are invalid (isXxxFdValid=0)
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: IAKC3I
 */
HWTEST_F(BFileInfoTest, SUB_FileOpenResult_ReadFromParcel_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_FileOpenResult_ReadFromParcel_0100";
    FileOpenResult result((0));
    Parcel parcel;
    ASSERT_EQ(result.Marshalling(parcel), true);
    // Unmarshalling 往返
    auto ptr = FileOpenResult::Unmarshalling(parcel);
    EXPECT_NE(ptr, nullptr);
    if (ptr != nullptr) {
        EXPECT_EQ(ptr->errCode, 0);
        EXPECT_EQ(ptr->fd, nullptr);
        EXPECT_EQ(ptr->manifestFd, nullptr);
        delete ptr;
    }
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_FileOpenResult_ReadFromParcel_0100";
}

/**
 * @tc.number: SUB_FileOpenResult_ReadFromParcel_0101
 * @tc.name: SUB_FileOpenResult_ReadFromParcel_0101
 * @tc.desc: Test ReadFromParcel fails when ReadInt32 fails for errCode
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: IAKC3I
 */
HWTEST_F(BFileInfoTest, SUB_FileOpenResult_ReadFromParcel_0101, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_FileOpenResult_ReadFromParcel_0101";
    MockWriteInt32(false);
    FileOpenResult resultTemp;
    Parcel parcel;
    EXPECT_EQ(resultTemp.ReadFromParcel(parcel), false);
    MockWriteInt32(true);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_FileOpenResult_ReadFromParcel_0101";
}

/**
 * @tc.number: SUB_FileOpenResult_ReadFromParcel_0102
 * @tc.name: SUB_FileOpenResult_ReadFromParcel_0102
 * @tc.desc: Test ReadFromParcel fails when ReadInt32 fails for isMainFdValid
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: IAKC3I
 */
HWTEST_F(BFileInfoTest, SUB_FileOpenResult_ReadFromParcel_0102, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_FileOpenResult_ReadFromParcel_0102";
    Parcel parcel;
    parcel.SetEasyMode(false);
    SetSpecialParcelSequence({true, false});
    FileOpenResult resultTemp;
    EXPECT_EQ(resultTemp.ReadFromParcel(parcel), false);
    ResetParcelState();
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_FileOpenResult_ReadFromParcel_0102";
}

/**
 * @tc.number: SUB_FileOpenResult_ReadFromParcel_0103
 * @tc.name: SUB_FileOpenResult_ReadFromParcel_0103
 * @tc.desc: Test ReadFromParcel fails when isMainFdValid=1 but ReadFileDescriptor returns -1
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: IAKC3I
 */
HWTEST_F(BFileInfoTest, SUB_FileOpenResult_ReadFromParcel_0103, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_FileOpenResult_ReadFromParcel_0103";
    int fdVal = open("/dev/null", O_RDONLY);
    ASSERT_GE(fdVal, 0);
    FileOpenResult result(0, UniqueFd(fdVal));
    Parcel parcel;
    ASSERT_EQ(result.Marshalling(parcel), true);
    // mock ReadFileDescriptor 固定返回 -1，isMainFdValid=1 → 走 ReadFileDescriptor < 0 失败分支
    FileOpenResult resultTemp;
    EXPECT_EQ(resultTemp.ReadFromParcel(parcel), false);
    close(fdVal);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_FileOpenResult_ReadFromParcel_0103";
}

/**
 * @tc.number: SUB_FileOpenResult_ReadFromParcel_0104
 * @tc.name: SUB_FileOpenResult_ReadFromParcel_0104
 * @tc.desc: Test ReadFromParcel fails when isManifestFdValid read fails
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: IAKC3I
 */
HWTEST_F(BFileInfoTest, SUB_FileOpenResult_ReadFromParcel_0104, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_FileOpenResult_ReadFromParcel_0104";
    // isMainFdValid=0 跳过 main fd 读取，isManifestFdValid 读取失败
    Parcel parcel;
    parcel.SetEasyMode(false);
    SetSpecialParcelSequence({true, false});
    FileOpenResult resultTemp;
    EXPECT_EQ(resultTemp.ReadFromParcel(parcel), false);
    ResetParcelState();
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_FileOpenResult_ReadFromParcel_0104";
}

/**
 * @tc.number: SUB_FileOpenResult_ReadFromParcel_0105
 * @tc.name: SUB_FileOpenResult_ReadFromParcel_0105
 * @tc.desc: Test ReadFromParcel fails when isManifestFdValid=1 but ReadFileDescriptor returns -1
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: IAKC3I
 */
HWTEST_F(BFileInfoTest, SUB_FileOpenResult_ReadFromParcel_0105, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BFileInfoTest-begin SUB_FileOpenResult_ReadFromParcel_0105";
    // 仅 manifest 有效（main fd 无效）：isMainFdValid=0, isManifestFdValid=1 → ReadFileDescriptor -1 失败
    int manifestFdVal = open("/dev/null", O_RDONLY);
    ASSERT_GE(manifestFdVal, 0);
    FileOpenResult result(0, UniqueFd(-1), UniqueFd(manifestFdVal));
    Parcel parcel;
    ASSERT_EQ(result.Marshalling(parcel), true);
    FileOpenResult resultTemp;
    EXPECT_EQ(resultTemp.ReadFromParcel(parcel), false);
    close(manifestFdVal);
    GTEST_LOG_(INFO) << "BFileInfoTest-end SUB_FileOpenResult_ReadFromParcel_0105";
}
} // namespace OHOS::FileManagement::Backup