/*
 * Copyright (c) 2023 Huawei Device Co., Ltd.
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

#include <fcntl.h>
#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "accesstoken_kit.h"
#include "ipc_skeleton.h"
#include "parameter.h"
#include "uri.h"

#include "common_func.h"
#include "file_share.h"
#include "log.h"

using namespace std;
using namespace OHOS::Security::AccessToken;
using namespace OHOS::AppFileService;

namespace {
const string BUNDLE_A = "com.example.filesharea";
const string FULL_MOUNT_ENABLE_PARAMETER = "const.filemanager.full_mount.enable";
} // namespace

string CommonFunc::GetSelfBundleName()
{
    return BUNDLE_A;
}

namespace OHOS::AppFileService::ModuleFileUri {
string filePath = "/data/app/el2/100/base/com.example.fileshareb/files/";
class FileUriTest : public testing::Test {
public:
    static void SetUpTestCase(void);
    static void TearDownTestCase();
    void SetUp() {};
    void TearDown() {};
};

void FileUriTest::SetUpTestCase()
{
    GTEST_LOG_(INFO) << "SetUpTestCase enter";
    string cmdMkdir = string("mkdir -p ") + filePath;
    system(cmdMkdir.c_str());
    string touchFile = string("touch ") + filePath + "test.txt";
    system(touchFile.c_str());
}

void FileUriTest::TearDownTestCase()
{
    GTEST_LOG_(INFO) << "TearDownTestCase enter";
    string rmDir = string("rm -r ") + filePath;
    system(rmDir.c_str());
}

/**
 * @tc.name: CommonFunc_GetUriFromPathWithExtName_0010
 * @tc.desc: Test GetUriFromPathWithExtName as the first GetUriFromPath family call in this process,
 *           so that g_bundleName is still empty and GetSelfBundleName() is invoked.
 *           NOTE: this case must stay the first executed case of the binary, otherwise the
 *           g_bundleName cache would already be warmed by other cases and the branch would
 *           not be taken.
 *           Covers branch: g_bundleName == "" -> GetSelfBundleName()
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(FileUriTest, CommonFunc_GetUriFromPathWithExtName_0010, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin CommonFunc_GetUriFromPathWithExtName_0010";
    std::string normalPath = "/data/app/el2/100/base/com.example.app/files/first.txt";
    std::string uri = CommonFunc::GetUriFromPathWithExtName(normalPath, "");
    EXPECT_EQ(uri, "file://" + BUNDLE_A + normalPath);
    GTEST_LOG_(INFO) << "FileUriTest-end CommonFunc_GetUriFromPathWithExtName_0010";
}

/**
 * @tc.name: file_uri_test_0000
 * @tc.desc: Test function of ToString() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I7LW57
 */
HWTEST_F(FileUriTest, File_uri_ToString_0000, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_ToString_0000";

    string fileStr = "/data/storage/el2/base/files/test.txt";
    string uri = "file://" + BUNDLE_A + fileStr;
    FileUri fileUri(fileStr);
    EXPECT_EQ(fileUri.ToString(), uri);

    FileUri fileUri2(uri);
    EXPECT_EQ(fileUri2.ToString(), uri);
    GTEST_LOG_(INFO) << "FileUriTest-end File_uri_ToString_0000";
}

/**
 * @tc.name: file_uri_test_0001
 * @tc.desc: Test function of GetName() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I7LW57
 */
HWTEST_F(FileUriTest, File_uri_GetName_0000, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetName_0000";

    string fileStr = "/data/storage/el2/base/files/test.txt";
    string uri = "file://" + BUNDLE_A + fileStr;
    FileUri fileUri(fileStr);
    string name = fileUri.GetName();
    EXPECT_EQ(name, "test.txt");

    string fileStr2 = "/data/storage/el2/base/files/test.txt/";
    string uri2 = "file://" + BUNDLE_A + fileStr;
    FileUri fileUri2(fileStr2);
    EXPECT_EQ(fileUri2.GetName(), "");
    GTEST_LOG_(INFO) << "FileUriTest-end File_uri_GetName_0000";
}

/**
 * @tc.name: file_uri_test_0002
 * @tc.desc: Test function of GetPath() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I7LW57
 */
HWTEST_F(FileUriTest, File_uri_GetPath_0000, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPath_0000";
    string fileStr = "/data/storage/el2/base/files/test.txt";
    string uri = "file://" + BUNDLE_A + fileStr;
    FileUri fileUri(uri);
    string path = fileUri.GetPath();
    EXPECT_EQ(path, fileStr);

    string uri2 = "file://media/Photo/12/IMG_12345_999999/test.jpg";
    FileUri fileUri2(uri2);
    path = fileUri2.GetPath();
    EXPECT_EQ(path, "/Photo/12/IMG_12345_999999");

    string uri4 = "file://media/Photo/12/IMG_12345_999999";
    FileUri fileUri4(uri4);
    EXPECT_EQ(fileUri2.GetPath(), "/Photo/12/IMG_12345_999999");
    GTEST_LOG_(INFO) << "FileUriTest-end File_uri_GetPath_0000";
}

/**
 * @tc.name: file_uri_test_0003
 * @tc.desc: Test function of GetPath() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I7LW57
 */
HWTEST_F(FileUriTest, File_uri_GetPath_0001, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPath_0001";
    string fileStr = "/Documents/test.txt";
    string uri = "file://" + BUNDLE_A + fileStr;
    FileUri fileUri(uri);
    string path = fileUri.GetRealPath();
    EXPECT_EQ(path, fileStr);

    string fileStrPath = "docs/storage/Users/currentUser/Documents/1.txt";
    string fileStrRealPath = "/storage/Users/currentUser/Documents/1.txt";
    string uri2 = "file://" + fileStrPath;
    FileUri fileUri2(uri2);
    path.clear();
    path = fileUri2.GetRealPath();
    EXPECT_EQ(path, fileStrRealPath);
    GTEST_LOG_(INFO) << "FileUriTest-end File_uri_GetPath_0001";
}

/**
 * @tc.name: file_uri_test_0004
 * @tc.desc: Test function of GetPath() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I7LW57
 */
HWTEST_F(FileUriTest, File_uri_GetPath_0002, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPath_0002";
    string fileStr = "/data/storage/el2/base/files/test.txt";
    string bundleB = "com.demo.b";
    string uri = "file://" + bundleB + fileStr;
    string rltStr = "/storage/Users/currentUser/appdata/el2/base/" + bundleB + "/files/test.txt";
    FileUri fileUri(uri);
    string path = fileUri.GetRealPath();
    EXPECT_EQ(path, rltStr);
    GTEST_LOG_(INFO) << "FileUriTest-end File_uri_GetPath_0002";
}

/**
 * @tc.name: file_uri_test_0005
 * @tc.desc: Test function of GetPath() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I7LW57
 */
HWTEST_F(FileUriTest, File_uri_GetPath_0003, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPath_0003";
    string bundleB = "com.example.fileshareb";
    string actStr = "/data/storage/el2/base/files/test.txt";
    string uri = "file://" + bundleB + actStr;

    string rltStr = "/storage/Users/currentUser/appdata/el2/base/" + bundleB + "/files/test.txt";
    FileUri fileUri(uri);
    string path = fileUri.GetRealPath();
    EXPECT_EQ(path, rltStr);

    GTEST_LOG_(INFO) << "FileUriTest-end File_uri_GetPath_0003";
}

/**
 * @tc.name: file_uri_test_0006
 * @tc.desc: Test function of GetPath() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I7LW57
 */
HWTEST_F(FileUriTest, File_uri_GetPath_0004, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPath_0004";
    string fileStr = "/data/storage/el2/base/files/test.txt";
    string uri = "file://" + fileStr;
    FileUri fileUri(uri);
    EXPECT_EQ(fileUri.ToString(), uri);
    EXPECT_EQ(fileUri.GetName(), "test.txt");
    EXPECT_EQ(fileUri.GetPath(), fileStr);
    EXPECT_EQ(fileUri.GetRealPath(), fileStr);
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPath_0004";
}
/**
 * @tc.name: file_uri_test_0007
 * @tc.desc: Test function of GetPath() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I7LW57
 */
HWTEST_F(FileUriTest, File_uri_GetPath_0005, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPath_0005";
    string fileStr = "/data/storage/el2/media/Photo/12/IMG_12345_999999/test.jpg";
    string uri = "file://media/Photo/12/IMG_12345_999999/test.jpg";
    FileUri fileUri(uri);
    EXPECT_EQ(fileUri.GetRealPath(), fileStr);
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPath_0005";
}
/**
 * @tc.name: file_uri_test_0008
 * @tc.desc: Test function of GetPath() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I7LW57
 */
HWTEST_F(FileUriTest, File_uri_GetPath_0006, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPath_0006";
    string fileStr = "file://docs/storage/Users/currentUser/Documents/1.txt?networkid=xxx";
    string rltStr = "/data/storage/el2/share/r/xxx/docs/storage/Users/currentUser/Documents/1.txt";
    FileUri fileUri(fileStr);
    string path = fileUri.GetRealPath();
    EXPECT_EQ(path, rltStr);
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPath_0006";
}
/**
 * @tc.name: file_uri_test_0009
 * @tc.desc: Test function of GetPath() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I7LW57
 */
HWTEST_F(FileUriTest, File_uri_GetPath_0007, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPath_0007";
    string fileStr = "/mnt/data/fuse/1.txt";
    string bundleB = "com.ohos.dlpmanager";
    string uri = "file://" + bundleB + fileStr;
    string rltStr = "/mnt/data/fuse/1.txt";
    FileUri fileUri(uri);
    string path = fileUri.GetRealPath();
    EXPECT_EQ(path, rltStr);
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPath_0007";
}
/**
 * @tc.name: file_uri_test_00010
 * @tc.desc: Test function of GetPath() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I7LW57
 */
HWTEST_F(FileUriTest, File_uri_GetPath_0008, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPath_0008";
    string fileStr = "/data/appdata/el2/base/files/test.txt";
    string bundleB = "com.demo.b";
    string uri = "file://" + bundleB + fileStr;
    string rltStr = "";
    FileUri fileUri(uri);
    string path = fileUri.GetRealPath();
    EXPECT_EQ(path, rltStr);
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPath_0008";
}

/**
 * @tc.name: file_uri_test_00011
 * @tc.desc: Test function of GetPath() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I7LW57
 */
HWTEST_F(FileUriTest, File_uri_GetPath_0009, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPath_0009";
    string uri = "file://docs/storage/Users/currentUser/Documents/1.txt?networkid=***";
    string fileStr = "/data/storage/el2/share/r/***/docs/storage/Users/currentUser/Documents/1.txt";
    FileUri fileUri(uri);
    EXPECT_EQ(fileUri.GetRealPath(), fileStr);
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPath_0009";
}
/**
 * @tc.name: file_uri_test_00012
 * @tc.desc: Test function of GetPath() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I7LW57
 */
HWTEST_F(FileUriTest, File_uri_GetPath_0010, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPath_0010";
    string uri = "file://docs/storage/Users/currentUser/Documents/1.txt?networkid=";
    string fileStr = "/data/storage/el2/share/r/docs/storage/Users/currentUser/Documents/1.txt";
    FileUri fileUri(uri);
    EXPECT_EQ(fileUri.GetRealPath(), fileStr);
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPath_0010";
}

/**
 * @tc.name: file_uri_test_0000
 * @tc.desc: Test function of GetPathBySA() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I7LW57
 */
HWTEST_F(FileUriTest, File_uri_GetPathBySA_0000, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPathBySA_0000";
    string fileStr = "/data/storage/el2/base/files/test.txt";
    string bundleB = "com.demo.b";
    string uri = "file://" + bundleB + fileStr;
    string rltStr = "/storage/Users/currentUser/appdata/el2/base/" + bundleB + "/files/test.txt";
    FileUri fileUri(uri);
    string path = fileUri.GetRealPathBySA("");
    EXPECT_EQ(path, rltStr);
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPathBySA_0000";
}
/**
 * @tc.name: file_uri_test_0001
 * @tc.desc: Test function of GetPathBySA() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I7LW57
 */
HWTEST_F(FileUriTest, File_uri_GetPathBySA_0001, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPathBySA_0001";
    string fileStr = "/data/storage/el2/base/files/test.txt";
    string bundleB = "com.demo.b";
    string uri = "file://" + bundleB + fileStr;
    string rltStr = "/data/storage/el2/base/files/test.txt";
    FileUri fileUri(uri);
    string path = fileUri.GetRealPathBySA("com.demo.b");
    EXPECT_EQ(path, rltStr);
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPathBySA_0001";
}
/**
 * @tc.name: file_uri_test_0002
 * @tc.desc: Test function of GetPathBySA() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I7LW57
 */
HWTEST_F(FileUriTest, File_uri_GetPathBySA_0002, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPathBySA_0002";
    string fileStr = "/storage/Users/currentUser/Documents/1.txt";
    string bundleB = "docs";
    string uri = "file://" + bundleB + fileStr;
    string rltStr = "/storage/Users/currentUser/Documents/1.txt";
    FileUri fileUri(uri);
    string path = fileUri.GetRealPathBySA("");
    EXPECT_EQ(path, rltStr);
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPathBySA_0002";
}
/**
 * @tc.name: file_uri_test_0003
 * @tc.desc: Test function of GetPathBySA() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I7LW57
 */
HWTEST_F(FileUriTest, File_uri_GetPathBySA_0003, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPathBySA_0003";
    string fileStr = "/storage/Users/currentUser/Documents/1.txt";
    string bundleB = "docs";
    string uri = "file://" + bundleB + fileStr;
    string rltStr = "/storage/Users/currentUser/Documents/1.txt";
    FileUri fileUri(uri);
    string path = fileUri.GetRealPathBySA("com.demo.b");
    EXPECT_EQ(path, rltStr);
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPathBySA_0003";
}
/**
 * @tc.name: file_uri_test_0004
 * @tc.desc: Test function of GetPathBySA() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I7LW57
 */
HWTEST_F(FileUriTest, File_uri_GetPathBySA_0004, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPathBySA_0004";
    string fileStr = "/mnt/data/fuse/1.txt";
    string bundleB = "com.ohos.dlpmanager";
    string uri = "file://" + bundleB + fileStr;
    string rltStr = "/mnt/data/fuse/1.txt";
    FileUri fileUri(uri);
    string path = fileUri.GetRealPathBySA("");
    EXPECT_EQ(path, rltStr);
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPathBySA_0004";
}
/**
 * @tc.name: file_uri_test_0005
 * @tc.desc: Test function of GetPathBySA() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I7LW57
 */
HWTEST_F(FileUriTest, File_uri_GetPathBySA_0005, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPathBySA_0005";
    string fileStr = "/data/storage/el2/base/files/test.txt";
    string bundleB = "com.ohos.dlpmanager";
    string uri = "file://" + bundleB + fileStr;
    string rltStr = "/storage/Users/currentUser/appdata/el2/base/" + bundleB + "/files/test.txt";
    FileUri fileUri(uri);
    string path = fileUri.GetRealPathBySA("");
    EXPECT_EQ(path, rltStr);
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPathBySA_0005";
}
/**
 * @tc.name: file_uri_test_0006
 * @tc.desc: Test function of GetPathBySA() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I7LW57
 */
HWTEST_F(FileUriTest, File_uri_GetPathBySA_0006, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPathBySA_0006";
    string fileStr = "/data/data/el2/base/files/test.txt";
    string bundleB = "com.ohos.dlpmanager";
    string uri = "file://" + bundleB + fileStr;
    string rltStr = "";
    FileUri fileUri(uri);
    string path = fileUri.GetRealPathBySA("");
    EXPECT_EQ(path, rltStr);
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPathBySA_0006";
}

/**
 * @tc.name: File_uri_GetPathBySA_0007
 * @tc.desc: Test function of GetPath() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I7LW57
 */
HWTEST_F(FileUriTest, File_uri_GetPathBySA_0007, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPathBySA_0007";
    string fileStr = "";
    string uri = "file://com.example.demoa/data/storage/el2/base%()test.jpg";
    FileUri fileUri(uri);
    EXPECT_EQ(fileUri.GetRealPathBySA(), fileStr);
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPathBySA_0007";
}

/**
 * @tc.name: File_uri_GetPathBySA_0008
 * @tc.desc: Test function of GetPath() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I7LW57
 */
HWTEST_F(FileUriTest, File_uri_GetPathBySA_0008, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPathBySA_0008";
    string fileStr = "";
    string uri = "file://com.example.demoa/data/storage/el2/base/files/%你好test.jpg";
    FileUri fileUri(uri);
    EXPECT_EQ(fileUri.GetRealPathBySA(), fileStr);
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPathBySA_0008";
}

/**
 * @tc.name: File_uri_GetPathBySA_0009
 * @tc.desc: Test function of GetPath() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I7LW57
 */
HWTEST_F(FileUriTest, File_uri_GetPathBySA_0009, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPathBySA_0009";
    string fileStr = "";
    string uri = "file://com.example.demoa/data/storage/el2%/base/files/test.jpg";
    FileUri fileUri(uri);
    EXPECT_EQ(fileUri.GetRealPathBySA(), fileStr);
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPathBySA_0009";
}

/**
 * @tc.name: File_uri_GetPathBySA_0010
 * @tc.desc: Test function of GetPath() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I7LW57
 */
HWTEST_F(FileUriTest, File_uri_GetPathBySA_0010, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPathBySA_0010";
    string fileStr = "";
    string uri = "file://com.example.demoa/data/storage/el2/base%#files/test.jpg";
    FileUri fileUri(uri);
    EXPECT_EQ(fileUri.GetRealPathBySA(), fileStr);
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetPathBySA_0010";
}

/**
 * @tc.name: File_uri_GetFullDirectoryUri_0000
 * @tc.desc: Test function of GetFullDirectoryUri() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require:
 */
HWTEST_F(FileUriTest, File_uri_GetFullDirectoryUri_0000, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetFullDirectoryUri_0000";
    string fileStr = "/data/test/remote_file_share_test.txt";
    FileUri fileUriObject(fileStr);
    string fileDirectoryUri = "file://" + BUNDLE_A + "/data/test";
    EXPECT_EQ(fileUriObject.GetFullDirectoryUri(), fileDirectoryUri);
    string folderStr = "/data/test";
    string folderUri = "file://" + BUNDLE_A + folderStr;
    FileUri folderUriObject(folderUri);
    string folderDirectoryUri = "file://" + BUNDLE_A + folderStr;
    EXPECT_EQ(folderUriObject.GetFullDirectoryUri(), folderDirectoryUri);
    GTEST_LOG_(INFO) << "FileUriTest-end File_uri_GetPath_0000";
}
/**
 * @tc.name: file_uri_test_0008
 * @tc.desc: Test function of GetFullDirectoryUri() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require:
 */
HWTEST_F(FileUriTest, File_uri_GetFullDirectoryUri_0001, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetFullDirectoryUri_0001";
    std::string fileUri0 = "file://docs/storage/Users/currentUser/../test../test1";
    std::string fileUri1 = "file://docs/storage/Users/currentUser/test../../test";
    std::string fileUri2 = "file://docs/storage/Users/currentUser/test../../";
    std::string fileUri3 = "file://docs/storage/Users/currentUser/test../test../..";
    std::string fileUri4 = "file://docs/storage/Users/currentUser/test/..test/..";
    FileUri fileUriObject0(fileUri0);
    EXPECT_EQ(fileUriObject0.GetFullDirectoryUri(), "");
    FileUri fileUriObject1(fileUri1);
    EXPECT_EQ(fileUriObject1.GetFullDirectoryUri(), "");
    FileUri fileUriObject2(fileUri2);
    EXPECT_EQ(fileUriObject2.GetFullDirectoryUri(), "");
    FileUri fileUriObject3(fileUri3);
    EXPECT_EQ(fileUriObject3.GetFullDirectoryUri(), "");
    FileUri fileUriObject4(fileUri4);
    EXPECT_EQ(fileUriObject4.GetFullDirectoryUri(), "");
    GTEST_LOG_(INFO) << "FileUriTest-end File_uri_GetPath_0001";
}

/**
 * @tc.name: file_uri_test_0009
 * @tc.desc: Test function of CheckUriFormat() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require:
 */
HWTEST_F(FileUriTest, File_uri_CheckUriFormat_0000, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_CheckUriFormat_0000";
    std::string fileUri0 = "file://docs/storage/Users/currentUser/../test../test1";
    std::string fileUri1 = "file://docs/storage/Users/currentUser/test../../test";
    std::string fileUri2 = "file://docs/storage/Users/currentUser/test../../";
    std::string fileUri3 = "file://docs/storage/Users/currentUser/test../test../..";
    std::string fileUri4 = "file://docs/storage/Users/currentUser/test/..test/..";
    std::string fileUri5 = "file://docs/storage/Users/currentUser/test/test../test";
    std::string fileUri6 = "file://docs/storage/Users/currentUser/test../test../test";
    std::string fileUri7 = "file://docs/storage/Users/currentUser/test../test../test../..test";
    FileUri fileUriObject0(fileUri0);
    EXPECT_FALSE(fileUriObject0.CheckUriFormat(fileUri0));
    FileUri fileUriObject1(fileUri1);
    EXPECT_FALSE(fileUriObject1.CheckUriFormat(fileUri1));
    FileUri fileUriObject2(fileUri2);
    EXPECT_FALSE(fileUriObject2.CheckUriFormat(fileUri2));
    FileUri fileUriObject3(fileUri3);
    EXPECT_FALSE(fileUriObject3.CheckUriFormat(fileUri3));
    FileUri fileUriObject4(fileUri4);
    EXPECT_FALSE(fileUriObject4.CheckUriFormat(fileUri4));
    FileUri fileUriObject5(fileUri5);
    EXPECT_TRUE(fileUriObject5.CheckUriFormat(fileUri5));
    FileUri fileUriObject6(fileUri6);
    EXPECT_TRUE(fileUriObject6.CheckUriFormat(fileUri6));
    FileUri fileUriObject7(fileUri7);
    EXPECT_TRUE(fileUriObject7.CheckUriFormat(fileUri7));
    GTEST_LOG_(INFO) << "FileUriTest-end File_uri_CheckUriFormat_0000";
}

/**
 * @tc.name: file_uri_test_0010
 * @tc.desc: Test function of GetUriFromPath() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require:
 */
HWTEST_F(FileUriTest, File_uri_GetUriFromPath_0010, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetUriFromPath_0010";
    std::string fileUri0 = "/storage/Users/currentUser/../test../test1";
    std::string fileUri1 = "/storage/Users/currentUser/test../../test";
    std::string fileUri2 = "/storage/Users/currentUser/test../../";
    std::string fileUri3 = "/storage/Users/currentUser/test../test../..";
    std::string fileUri4 = "/storage/Users/currentUser/test/..test/..";
    std::string fileUri5 = "/storage/Users/currentUser/test/test../test";
    std::string fileUri6 = "/storage/Users/currentUser/test../test../test";
    std::string fileUri7 = "/storage/Users/currentUser/test../test../test../..test";
    FileUri fileUriObject0(fileUri0);
    EXPECT_EQ(fileUriObject0.ToString(), "");
    FileUri fileUriObject1(fileUri1);
    EXPECT_EQ(fileUriObject1.ToString(), "");
    FileUri fileUriObject2(fileUri2);
    EXPECT_EQ(fileUriObject2.ToString(), "");
    FileUri fileUriObject3(fileUri3);
    EXPECT_EQ(fileUriObject3.ToString(), "");
    FileUri fileUriObject4(fileUri4);
    EXPECT_EQ(fileUriObject4.ToString(), "");
    FileUri fileUriObject5(fileUri5);
    EXPECT_EQ(fileUriObject5.ToString(), "file://docs/storage/Users/currentUser/test/test../test");
    FileUri fileUriObject6(fileUri6);
    EXPECT_EQ(fileUriObject6.ToString(), "file://docs/storage/Users/currentUser/test../test../test");
    FileUri fileUriObject7(fileUri7);
    EXPECT_EQ(fileUriObject7.ToString(), "file://docs/storage/Users/currentUser/test../test../test../..test");
    GTEST_LOG_(INFO) << "FileUriTest-end File_uri_GetUriFromPath_0010";
}

/**
 * @tc.name: File_uri_IsRemoteUri_0000
 * @tc.desc: Test function of IsRemoteUri() interface for SUCCESS.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require:
 */
HWTEST_F(FileUriTest, File_uri_IsRemoteUri_0000, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetFullDirectoryUri_0000";
    string fileStr = "file://" + BUNDLE_A + "/data/test";
    FileUri fileUriObject(fileStr);
    EXPECT_EQ(fileUriObject.IsRemoteUri(), false);

    string fileStr2 = "file://" + BUNDLE_A + "/data/test?networkid=";
    FileUri fileUriObject2(fileStr2);
    EXPECT_EQ(fileUriObject2.IsRemoteUri(), false);

    string fileStr3 = "file://" + BUNDLE_A + "/data/test?networkid=123456/";
    FileUri fileUriObject3(fileStr3);
    EXPECT_EQ(fileUriObject3.IsRemoteUri(), false);

    string fileStr4 = "file://" + BUNDLE_A + "/data/test?networkid=123456";
    FileUri fileUriObject4(fileStr4);
    EXPECT_EQ(fileUriObject4.IsRemoteUri(), true);
    GTEST_LOG_(INFO) << "FileUriTest-end File_uri_GetPath_0000";
}

/**
 * @tc.name: File_uri_GetUriFromPath_External_0000
 * @tc.desc: Test function of GetUriFromPath() for /storage/external path.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require:
 */
HWTEST_F(FileUriTest, File_uri_GetUriFromPath_External_0000, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetUriFromPath_External_0000";
    std::string path = "/storage/external/test.txt";
    std::string expectedUri = "file://docs/storage/External/test.txt";
    FileUri fileUri(path);
    EXPECT_EQ(fileUri.ToString(), expectedUri);
    GTEST_LOG_(INFO) << "FileUriTest-end File_uri_GetUriFromPath_External_0000";
}

/**
 * @tc.name: File_uri_GetUriFromPath_External_0001
 * @tc.desc: Test function of GetUriFromPath() for /storage/external path with subdirectories.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require:
 */
HWTEST_F(FileUriTest, File_uri_GetUriFromPath_External_0001, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetUriFromPath_External_0001";
    std::string path = "/storage/external/Photos/test.jpg";
    std::string expectedUri = "file://docs/storage/External/Photos/test.jpg";
    FileUri fileUri(path);
    EXPECT_EQ(fileUri.ToString(), expectedUri);
    GTEST_LOG_(INFO) << "FileUriTest-end File_uri_GetUriFromPath_External_0001";
}

/**
 * @tc.name: File_uri_GetUriFromPath_CurrentUser_0000
 * @tc.desc: Test function of GetUriFromPath() for /storage/users/currentuser path.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require:
 */
HWTEST_F(FileUriTest, File_uri_GetUriFromPath_CurrentUser_0000, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetUriFromPath_CurrentUser_0000";
    std::string path = "/storage/users/currentuser/Documents/file.txt";
    std::string expectedUri = "file://docs/storage/Users/currentUser/Documents/file.txt";
    FileUri fileUri(path);
    EXPECT_EQ(fileUri.ToString(), expectedUri);
    GTEST_LOG_(INFO) << "FileUriTest-end File_uri_GetUriFromPath_CurrentUser_0000";
}

/**
 * @tc.name: File_uri_GetUriFromPath_CurrentUser_0001
 * @tc.desc: Test function of GetUriFromPath() for /storage/users/currentuser path with appdata.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require:
 */
HWTEST_F(FileUriTest, File_uri_GetUriFromPath_CurrentUser_0001, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetUriFromPath_CurrentUser_0001";
    std::string path = "/storage/users/currentuser/appdata/el2/base/com.example.app/test.txt";
    std::string expectedUri = "file://com.example.app/data/storage/el2/base/test.txt";
    FileUri fileUri(path);
    EXPECT_EQ(fileUri.ToString(), expectedUri);
    GTEST_LOG_(INFO) << "FileUriTest-end File_uri_GetUriFromPath_CurrentUser_0001";
}

/**
 * @tc.name: File_uri_GetUriFromPath_CurrentUser_0002
 * @tc.desc: Test function of GetUriFromPath() for /storage/users/currentuser path with appdata and subdirectories.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require:
 */
HWTEST_F(FileUriTest, File_uri_GetUriFromPath_CurrentUser_0002, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetUriFromPath_CurrentUser_0002";
    std::string path = "/storage/users/currentuser/appdata/el2/base/com.example.app/files/subdir/test.txt";
    std::string expectedUri = "file://com.example.app/data/storage/el2/base/files/subdir/test.txt";
    FileUri fileUri(path);
    EXPECT_EQ(fileUri.ToString(), expectedUri);
    GTEST_LOG_(INFO) << "FileUriTest-end File_uri_GetUriFromPath_CurrentUser_0002";
}

/**
 * @tc.name: File_uri_GetUriFromPath_CurrentUser_0003
 * @tc.desc: Test function of GetUriFromPath() for /storage/users/currentuser path with different encryption level.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require:
 */
HWTEST_F(FileUriTest, File_uri_GetUriFromPath_CurrentUser_0003, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetUriFromPath_CurrentUser_0003";
    std::string path = "/storage/users/currentuser/appdata/el1/database/com.example.app/data.db";
    std::string expectedUri = "file://com.example.app/data/storage/el1/database/data.db";
    FileUri fileUri(path);
    EXPECT_EQ(fileUri.ToString(), expectedUri);
    GTEST_LOG_(INFO) << "FileUriTest-end File_uri_GetUriFromPath_CurrentUser_0003";
}

/**
 * @tc.name: File_uri_GetUriFromPath_CurrentUser_0004
 * @tc.desc: Test function of GetUriFromPath() for /storage/users/currentUser path (mixed case).
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require:
 */
HWTEST_F(FileUriTest, File_uri_GetUriFromPath_CurrentUser_0004, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetUriFromPath_CurrentUser_0004";
    std::string path = "/storage/users/currentUser/Documents/file.txt";
    std::string expectedUri = "file://docs/storage/Users/currentUser/Documents/file.txt";
    FileUri fileUri(path);
    EXPECT_EQ(fileUri.ToString(), expectedUri);
    GTEST_LOG_(INFO) << "FileUriTest-end File_uri_GetUriFromPath_CurrentUser_0004";
}

/**
 * @tc.name: File_uri_GetUriFromPath_CurrentUser_0005
 * @tc.desc: Test function of GetUriFromPath() for /storage/users/currentUser path with appdata (mixed case).
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require:
 */
HWTEST_F(FileUriTest, File_uri_GetUriFromPath_CurrentUser_0005, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetUriFromPath_CurrentUser_0005";
    std::string path = "/storage/users/currentUser/appdata/el2/base/com.example.app/test.txt";
    std::string expectedUri = "file://com.example.app/data/storage/el2/base/test.txt";
    FileUri fileUri(path);
    EXPECT_EQ(fileUri.ToString(), expectedUri);
    GTEST_LOG_(INFO) << "FileUriTest-end File_uri_GetUriFromPath_CurrentUser_0005";
}

/**
 * @tc.name: File_uri_GetUriFromPath_CurrentUser_0006
 * @tc.desc: Test function of GetUriFromPath() for /storage/Users/currentuser path (mixed case).
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require:
 */
HWTEST_F(FileUriTest, File_uri_GetUriFromPath_CurrentUser_0006, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetUriFromPath_CurrentUser_0006";
    std::string path = "/storage/Users/currentuser/Documents/file.txt";
    std::string expectedUri = "file://docs/storage/Users/currentUser/Documents/file.txt";
    FileUri fileUri(path);
    EXPECT_EQ(fileUri.ToString(), expectedUri);
    GTEST_LOG_(INFO) << "FileUriTest-end File_uri_GetUriFromPath_CurrentUser_0006";
}

/**
 * @tc.name: File_uri_GetUriFromPath_CurrentUser_0007
 * @tc.desc: Test function of GetUriFromPath() for /storage/Users/currentuser path with appdata (mixed case).
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require:
 */
HWTEST_F(FileUriTest, File_uri_GetUriFromPath_CurrentUser_0007, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin File_uri_GetUriFromPath_CurrentUser_0007";
    std::string path = "/storage/Users/currentuser/appdata/el2/base/com.example.app/test.txt";
    std::string expectedUri = "file://com.example.app/data/storage/el2/base/test.txt";
    FileUri fileUri(path);
    EXPECT_EQ(fileUri.ToString(), expectedUri);
    GTEST_LOG_(INFO) << "FileUriTest-end File_uri_GetUriFromPath_CurrentUser_0007";
}

/**
 * @tc.name: CommonFunc_GetUriFromPathWithExtName_0000
 * @tc.desc: Test GetUriFromPathWithExtName with invalid path containing '../'
 *           Covers branch: !SandboxHelper::IsValidPath(path) -> return ""
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(FileUriTest, CommonFunc_GetUriFromPathWithExtName_0000, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin CommonFunc_GetUriFromPathWithExtName_0000";
    std::string invalidPath = "/storage/Users/currentUser/../test../test1";
    std::string uri = CommonFunc::GetUriFromPathWithExtName(invalidPath, "com.example.ext");
    EXPECT_EQ(uri, "");
    GTEST_LOG_(INFO) << "FileUriTest-end CommonFunc_GetUriFromPathWithExtName_0000";
}
 
/**
 * @tc.name: CommonFunc_GetUriFromPathWithExtName_0001
 * @tc.desc: Test GetUriFromPathWithExtName when path is already a uri (starts with "file://")
 *           Covers branch: path.find(FILE_SCHEME_PREFIX) == 0 -> return path
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(FileUriTest, CommonFunc_GetUriFromPathWithExtName_0001, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin CommonFunc_GetUriFromPathWithExtName_0001";
    std::string uriPath = "file://docs/storage/Users/currentUser/test.txt";
    std::string uri = CommonFunc::GetUriFromPathWithExtName(uriPath, "com.example.ext");
    EXPECT_EQ(uri, uriPath);
    GTEST_LOG_(INFO) << "FileUriTest-end CommonFunc_GetUriFromPathWithExtName_0001";
}
 
/**
 * @tc.name: CommonFunc_GetUriFromPathWithExtName_0002
 * @tc.desc: Test GetUriFromPathWithExtName with media fuse path
 *           Covers branch: realPath.find(MEDIA_FUSE_PATH_HEAD) == 0 -> return media uri
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(FileUriTest, CommonFunc_GetUriFromPathWithExtName_0002, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin CommonFunc_GetUriFromPathWithExtName_0002";
    std::string mediaPath = "/data/storage/el2/media/test.jpg";
    std::string uri = CommonFunc::GetUriFromPathWithExtName(mediaPath, "com.example.ext");
    EXPECT_TRUE(uri.find("file://media") == 0);
    GTEST_LOG_(INFO) << "FileUriTest-end CommonFunc_GetUriFromPathWithExtName_0002";
}
 
/**
 * @tc.name: CommonFunc_GetUriFromPathWithExtName_0003
 * @tc.desc: Test GetUriFromPathWithExtName with FILE_MNT_DATA path
 *           Covers branch: realPath.find(FILE_MNT_DATA) == 0 -> return DLP uri
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(FileUriTest, CommonFunc_GetUriFromPathWithExtName_0003, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin CommonFunc_GetUriFromPathWithExtName_0003";
    std::string mntPath = "/mnt/data/fuse/test.txt";
    std::string uri = CommonFunc::GetUriFromPathWithExtName(mntPath, "com.example.ext");
    EXPECT_TRUE(uri.find("file://com.ohos.dlpmanager") == 0);
    GTEST_LOG_(INFO) << "FileUriTest-end CommonFunc_GetUriFromPathWithExtName_0003";
}
 
/**
 * @tc.name: CommonFunc_GetUriFromPathWithExtName_0004
 * @tc.desc: Test GetUriFromPathWithExtName with FILE_MANAGER_URI_HEAD path and empty extensionName
 *           Covers branches:
 *             - g_bundleName == "" -> call GetSelfBundleName() (first call)
 *             - extensionName.empty() -> skip BMS query
 *             - realPath.find(FILE_MANAGER_URI_HEAD) == 0 -> packageName = FILE_MANAGER_AUTHORITY
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(FileUriTest, CommonFunc_GetUriFromPathWithExtName_0004, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin CommonFunc_GetUriFromPathWithExtName_0004";
    std::string fileManagerPath = "/storage/Users/currentUser/test.txt";
    std::string uri = CommonFunc::GetUriFromPathWithExtName(fileManagerPath, "");
    EXPECT_EQ(uri, "file://docs/storage/Users/currentUser/test.txt");
    GTEST_LOG_(INFO) << "FileUriTest-end CommonFunc_GetUriFromPathWithExtName_0004";
}
 
/**
 * @tc.name: CommonFunc_GetUriFromPathWithExtName_0005
 * @tc.desc: Test GetUriFromPathWithExtName with non-FILE_MANAGER path and empty extensionName
 *           Covers branches:
 *             - g_bundleName != "" -> use cached value (second call)
 *             - extensionName.empty() -> skip BMS query
 *             - non FILE_MANAGER_URI_HEAD -> packageName = g_bundleName
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(FileUriTest, CommonFunc_GetUriFromPathWithExtName_0005, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin CommonFunc_GetUriFromPathWithExtName_0005";
    std::string normalPath = "/data/app/el2/100/base/com.example.app/files/test.txt";
    std::string uri = CommonFunc::GetUriFromPathWithExtName(normalPath, "");
    EXPECT_EQ(uri, "file://" + BUNDLE_A + "/data/app/el2/100/base/com.example.app/files/test.txt");
    GTEST_LOG_(INFO) << "FileUriTest-end CommonFunc_GetUriFromPathWithExtName_0005";
}
 
/**
 * @tc.name: CommonFunc_GetUriFromPathWithExtName_0006
 * @tc.desc: Test GetUriFromPathWithExtName with non-empty extensionName.
 *           BMS GetExtensionSandboxDataDir is now integrated in the SDK. In the unit-test
 *           environment the BMS service is not reachable, so the call returns a non-ERR_OK
 *           code and the function returns "". This case covers the
 *           `ret != ERR_OK` failure branch (line 254).
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(FileUriTest, CommonFunc_GetUriFromPathWithExtName_0006, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin CommonFunc_GetUriFromPathWithExtName_0006";
    std::string normalPath = "/data/app/el2/100/base/com.example.app/files/test.txt";
    std::string uri = CommonFunc::GetUriFromPathWithExtName(normalPath, "com.example.ext");
    EXPECT_EQ(uri, "");
    GTEST_LOG_(INFO) << "FileUriTest-end CommonFunc_GetUriFromPathWithExtName_0006";
}
 
/**
 * @tc.name: CommonFunc_GetUriFromPathWithExtName_0007
 * @tc.desc: Test GetUriFromPathWithExtName with GetResultIsUri true path
 *           /storage/Users/currentUser/appdata/... path triggers GetResultIsUri -> return realPath
 *           Covers branch: GetResultIsUri(realPath) == true -> return realPath
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(FileUriTest, CommonFunc_GetUriFromPathWithExtName_0007, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin CommonFunc_GetUriFromPathWithExtName_0007";
    std::string appdataPath = "/storage/Users/currentuser/appdata/el2/base/com.example.app/test.txt";
    std::string uri = CommonFunc::GetUriFromPathWithExtName(appdataPath, "");
    EXPECT_EQ(uri, "file://com.example.app/data/storage/el2/base/test.txt");
    GTEST_LOG_(INFO) << "FileUriTest-end CommonFunc_GetUriFromPathWithExtName_0007";
}
 
/**
 * @tc.name: CommonFunc_GetUriFromPathWithExtName_0008
 * @tc.desc: Test GetUriFromPathWithExtName with path that needs NormalizePath (no leading '/')
 *           Covers branch: NormalizePath adds leading '/' then normal flow
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(FileUriTest, CommonFunc_GetUriFromPathWithExtName_0008, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin CommonFunc_GetUriFromPathWithExtName_0008";
    std::string noSlashPath = "storage/Users/currentUser/test.txt";
    std::string uri = CommonFunc::GetUriFromPathWithExtName(noSlashPath, "");
    EXPECT_EQ(uri, "file://docs/storage/Users/currentUser/test.txt");
    GTEST_LOG_(INFO) << "FileUriTest-end CommonFunc_GetUriFromPathWithExtName_0008";
}
 
/**
 * @tc.name: CommonFunc_GetUriFromPathWithExtName_0009
 * @tc.desc: Test GetUriFromPathWithExtName with external storage path
 *           Covers ConvertCurrentUserPath branch: /storage/external/ -> /storage/External/
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(FileUriTest, CommonFunc_GetUriFromPathWithExtName_0009, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin CommonFunc_GetUriFromPathWithExtName_0009";
    std::string externalPath = "/storage/external/test.txt";
    std::string uri = CommonFunc::GetUriFromPathWithExtName(externalPath, "");
    EXPECT_EQ(uri, "file://docs/storage/External/test.txt");
    GTEST_LOG_(INFO) << "FileUriTest-end CommonFunc_GetUriFromPathWithExtName_0009";
}

/**
 * @tc.name: CommonFunc_GetUriFromPathWithExtName_0011
 * @tc.desc: Test GetUriFromPathWithExtName with a path containing a character that must be
 *           percent encoded by SandboxHelper::Encode in the final composed uri
 *           (space -> %20). Strengthens the assertions on the last statement of the function.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(FileUriTest, CommonFunc_GetUriFromPathWithExtName_0011, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "FileUriTest-begin CommonFunc_GetUriFromPathWithExtName_0011";
    std::string path = "/data/app/el2/100/base/com.example.app/files/a b.txt";
    std::string uri = CommonFunc::GetUriFromPathWithExtName(path, "");
    EXPECT_EQ(uri, "file://" + BUNDLE_A + "/data/app/el2/100/base/com.example.app/files/a%20b.txt");
    GTEST_LOG_(INFO) << "FileUriTest-end CommonFunc_GetUriFromPathWithExtName_0011";
}
} // namespace OHOS::AppFileService::ModuleFileUri