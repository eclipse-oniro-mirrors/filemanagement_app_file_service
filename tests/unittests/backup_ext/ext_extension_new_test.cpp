/**
 * Copyright (c) 2022-2026 Huawei Device Co., Ltd.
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
#include <chrono>
#include <fstream>
#include <future>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>
#include <unordered_map>
#include <vector>

#include <gtest/gtest.h>

#include "ext_backup_mock.h"
#include "ext_extension_mock.h"
#include "i_service_mock.h"

#include "json/json.h"
 
namespace JsonTest {
using Value = Json::Value;
using StreamWriterBuilder = Json::StreamWriterBuilder;
std::string writeString(StreamWriterBuilder const &builder, Value const &root)
{
    return Json::writeString(builder, root);
}
class FastWriter {
public:
    std::string Write(const Value &root)
    {
        return writer.write(root);
    }
 
private:
    Json::FastWriter writer;
};
}; // namespace JsonTest

#include "library_func_mock.h"
#include "library_func_define.h"
#define Json JsonTest
#include "tar_file.cpp"
#include "untar_file.cpp"
#define Persist GetFd
#include "ext_extension.cpp"
#include "sub_ext_extension.cpp"
#include "backup_helper.cpp"
#include "library_func_undef.h"

namespace OHOS::FileManagement::Backup {
using namespace std;
using namespace testing;
using namespace OHOS::AppFileService;

namespace {
const string BUNDLE_NAME = "com.example.app2backup/";

bool DrainPool(OHOS::ThreadPool &pool)
{
    constexpr int drainPoolTimeoutSeconds = 2;
    auto drained = std::make_shared<std::promise<void>>();
    auto done = drained->get_future();
    pool.AddTask([drained]() { drained->set_value(); });
    return done.wait_for(std::chrono::seconds(drainPoolTimeoutSeconds)) == std::future_status::ready;
}
}

sptr<IService> ServiceClient::GetInstance()
{
    return serviceProxy_;
}

class ExtExtensionNewTest : public testing::Test {
public:
    //所有测试用例执行之前执行
    static void SetUpTestCase(void);
    //所有测试用例执行之后执行
    static void TearDownTestCase(void);
    void SetUp() override
    {
        funcMock_ = make_shared<LibraryFuncMock>();
        LibraryFuncMock::libraryFunc_ = funcMock_;
        serviceMock_ = new IServiceMock();
        ServiceClient::serviceProxy_ = serviceMock_;

        ScanFileSingleton::GetInstance().ResetQueueState();
        extExtension_->preScanState_ = nullptr;
        extExtension_->preScanReportStop_.store(false);
        extExtension_->preScanReportError_.store(0);
        extExtension_->backupSessionActive_ = false;
        extExtension_->isAppDoneCalled_.store(false);
        extExtension_->sendRateAbort_.store(false);
        extExtension_->SetSupportWithoutTar(false);
        extExtension_->SetBatchSize(0);
        extExtension_->preScanReportedFiles_.clear();
        extBackupMock_ = make_shared<ExtBackupMock>();
        ExtBackupMock::extBackup = extBackupMock_;
    };
    void TearDown() override
    {
        LibraryFuncMock::libraryFunc_ = nullptr;
        funcMock_ = nullptr;
        ServiceClient::serviceProxy_ = nullptr;
        serviceMock_ = nullptr;
        ExtBackupMock::extBackup = nullptr;
        extBackupMock_ = nullptr;
    };
    static inline sptr<BackupExtExtension> extExtension_ = nullptr;
    static inline shared_ptr<ExtBackup> extension_ = nullptr;
    static inline shared_ptr<ExtBackupMock> extBackupMock_ = nullptr;
    static inline shared_ptr<LibraryFuncMock> funcMock_ = nullptr;
    static inline sptr<IServiceMock> serviceMock_ = nullptr;
};

void ExtExtensionNewTest::SetUpTestCase(void)
{
    funcMock_ = make_shared<LibraryFuncMock>();
    LibraryFuncMock::libraryFunc_ = funcMock_;
    serviceMock_ = new IServiceMock();
    ServiceClient::serviceProxy_ = serviceMock_;

    extExtension_ = sptr<BackupExtExtension>(new BackupExtExtension(nullptr, "test.example.com"));
    extension_ = make_shared<ExtBackup>();
    extExtension_->extension_ = extension_;
};

void ExtExtensionNewTest::TearDownTestCase(void)
{
    LibraryFuncMock::libraryFunc_ = nullptr;
    funcMock_ = nullptr;
    ServiceClient::serviceProxy_ = nullptr;
    serviceMock_ = nullptr;

    extension_ = nullptr;
    extExtension_ = nullptr;
};

/**
 * @tc.number: Ext_Extension_ReportNormalAppFileReady_Test_0100
 * @tc.name: Ext_Extension_ReportNormalAppFileReady_Test_0100
 * @tc.desc: 测试ReportNormalAppFileReady open失败且为错误码为没权限场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_ReportNormalAppFileReady_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_ReportNormalAppFileReady_Test_0100";
    ASSERT_TRUE(extExtension_ != nullptr);
    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce([](const char*, int) -> int {
        errno = ERR_NO_PERMISSION;
        return -1;
    });
    string filename = "app_file_ready_test";
    string filePath = "/tmp";
    EXPECT_EQ(extExtension_->ReportNormalAppFileReady(filename, filePath, false), ERR_NO_PERMISSION);
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_ReportNormalAppFileReady_Test_0100";
}

/**
 * @tc.number: Ext_Extension_ReportNormalAppFileReady_Test_0200
 * @tc.name: Ext_Extension_ReportNormalAppFileReady_Test_0200
 * @tc.desc: 测试ReportNormalAppFileReady proxy为空场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_ReportNormalAppFileReady_Test_0200, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_ReportNormalAppFileReady_Test_0200";
    ASSERT_TRUE(extExtension_ != nullptr);
    errno = -1;
    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce(Return(-1));
    string filename = "app_file_ready_test";
    string filePath = "/tmp";
    ServiceClient::serviceProxy_ = nullptr;
    EXPECT_EQ(extExtension_->ReportNormalAppFileReady(filename, filePath, false),
        static_cast<int32_t>(BError::Codes::EXT_CLIENT_IS_NULL));
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_ReportNormalAppFileReady_Test_0200";
}

/**
 * @tc.number: Ext_Extension_ReportNormalAppFileReady_Test_0300
 * @tc.name: Ext_Extension_ReportNormalAppFileReady_Test_0300
 * @tc.desc: 测试ReportNormalAppFileReady AppFileReadyWithoutFd/AppFileReady返回-1场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_ReportNormalAppFileReady_Test_0300, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_ReportNormalAppFileReady_Test_0300";
    ASSERT_TRUE(extExtension_ != nullptr);
    errno = -1;
    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce(Return(-1)).WillOnce(Return(1));
    EXPECT_CALL(*funcMock_, fdsan_exchange_owner_tag(_, _, _)).WillRepeatedly(Return());
    EXPECT_CALL(*funcMock_, fdsan_close_with_tag(_, _)).WillOnce(Return(0));
    string filename = "app_file_ready_test";
    string filePath = "/tmp";
    EXPECT_CALL(*serviceMock_, AppFileReadyWithoutFd(_, _)).WillOnce(Return(-1));
    EXPECT_EQ(extExtension_->ReportNormalAppFileReady(filename, filePath, false), -1);
    EXPECT_CALL(*serviceMock_, AppFileReady(_, _, _)).WillOnce(Return(-2));
    EXPECT_EQ(extExtension_->ReportNormalAppFileReady(filename, filePath, false), -2);
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_ReportNormalAppFileReady_Test_0300";
}

/**
 * @tc.number: Ext_Extension_ReportNormalAppFileReady_Test_0400
 * @tc.name: Ext_Extension_ReportNormalAppFileReady_Test_0400
 * @tc.desc: 测试ReportNormalAppFileReady 成功场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_ReportNormalAppFileReady_Test_0400, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_ReportNormalAppFileReady_Test_0400";
    ASSERT_TRUE(extExtension_ != nullptr);
    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce(Return(1));
    EXPECT_CALL(*funcMock_, fdsan_exchange_owner_tag(_, _, _)).WillOnce(Return());
    EXPECT_CALL(*funcMock_, fdsan_close_with_tag(_, _)).WillOnce(Return(0));
    string filename = "app_file_ready_test";
    string filePath = "/tmp";
    EXPECT_CALL(*serviceMock_, AppFileReady(_, _, _)).WillOnce(Return(0));
    EXPECT_EQ(extExtension_->ReportNormalAppFileReady(filename, filePath, true), 0);
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_ReportNormalAppFileReady_Test_0400";
}

/**
 * @tc.number: Ext_Extension_DoPacketOnce_Test_0100
 * @tc.name: Ext_Extension_DoPacketOnce_Test_0100
 * @tc.desc: 测试DoPacketOnce失败场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_DoPacketOnce_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_DoPacketOnce_Test_0100";
    ASSERT_TRUE(extExtension_ != nullptr);
    EXPECT_CALL(*funcMock_, close(_)).WillRepeatedly(Return(0));
    FILE * tmpFile = tmpfile();
    EXPECT_CALL(*funcMock_, fopen(_, _)).WillOnce(Return(tmpFile));
    string path = "/tmp";
    std::vector<std::shared_ptr<ISmallFileInfo>> srcFiles;
    uint64_t totalTarSpend = 0;
    auto reportCb = [](std::string path, int err) {
        return;
    };
    extExtension_->DoPacketOnce(srcFiles, path, reportCb, totalTarSpend);
    EXPECT_EQ(ScanFileSingleton::GetInstance().pendingFileQueue_.size(), 0);
    fclose(tmpFile);
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_DoPacketOnce_Test_0100";
}

/**
 * @tc.number: Ext_Extension_DoPacketOnce_Test_0200
 * @tc.name: Ext_Extension_DoPacketOnce_Test_0200
 * @tc.desc: 测试DoPacketOnce成功场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_DoPacketOnce_Test_0200, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_DoPacketOnce_Test_0200";
    ASSERT_TRUE(extExtension_ != nullptr);
    string filename = "app_file_ready_test";
    size_t fileSize = 100;
    string path = "/tmp";
    shared_ptr<ISmallFileInfo> file1 = make_shared<SmallFileInfo>(filename, fileSize);
    std::vector<std::shared_ptr<ISmallFileInfo>> srcFiles = {file1};
    FILE * tmpFile = tmpfile();
    EXPECT_CALL(*funcMock_, fopen(_, _)).WillOnce(Return(tmpFile));
    EXPECT_CALL(*funcMock_, open(_, _)).WillRepeatedly(Return(1));
    EXPECT_CALL(*funcMock_, close(_)).WillRepeatedly(Return(0));
    EXPECT_CALL(*funcMock_, ferror(_)).WillRepeatedly(Return(0));
    struct passwd pw;
    EXPECT_CALL(*funcMock_, getpwuid(_)).WillRepeatedly(Return(&pw));
    struct group gr;
    EXPECT_CALL(*funcMock_, getgrgid(_)).WillRepeatedly(Return(&gr));
    EXPECT_CALL(*funcMock_, access(_, _)).WillRepeatedly(Return(0));
    EXPECT_CALL(*funcMock_, lstat(_, _)).WillRepeatedly(Return(0));
    EXPECT_CALL(*funcMock_, read(_, _, _)).WillRepeatedly(Return(BLOCK_SIZE));
    EXPECT_CALL(*funcMock_, fwrite(_, _, _, _)).WillRepeatedly(Return(BLOCK_SIZE));
    uint64_t totalTarSpend = 0;
    auto reportCb = [](std::string path, int err) {
        return;
    };
    extExtension_->DoPacketOnce(srcFiles, path, reportCb, totalTarSpend);
    EXPECT_EQ(ScanFileSingleton::GetInstance().pendingFileQueue_.size(), 1);
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_DoPacketOnce_Test_0200";
}

/**
 * @tc.number: Ext_Extension_DoPacket_Test_0200
 * @tc.name: Ext_Extension_DoPacket_Test_0200
 * @tc.desc: 测试DoPacket成功场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_DoPacket_Test_0200, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_DoPacket_Test_0200";
    ASSERT_TRUE(extExtension_ != nullptr);
    FILE * tmpFile = tmpfile();
    EXPECT_CALL(*funcMock_, fopen(_, _)).WillRepeatedly(Return(tmpFile));
    EXPECT_CALL(*funcMock_, open(_, _)).WillRepeatedly(Return(1));
    EXPECT_CALL(*funcMock_, close(_)).WillRepeatedly(Return(0));
    EXPECT_CALL(*funcMock_, ferror(_)).WillRepeatedly(Return(0));
    struct passwd pw;
    EXPECT_CALL(*funcMock_, getpwuid(_)).WillRepeatedly(Return(&pw));
    struct group gr;
    EXPECT_CALL(*funcMock_, getgrgid(_)).WillRepeatedly(Return(&gr));
    EXPECT_CALL(*funcMock_, access(_, _)).WillRepeatedly(Return(0));
    EXPECT_CALL(*funcMock_, lstat(_, _)).WillRepeatedly(Return(0));
    EXPECT_CALL(*funcMock_, read(_, _, _)).WillRepeatedly(Return(BLOCK_SIZE));
    EXPECT_CALL(*funcMock_, fwrite(_, _, _, _)).WillRepeatedly(Return(BLOCK_SIZE));
    EXPECT_CALL(*serviceMock_, StartAncoPacket(_)).WillRepeatedly(Return(ERR_OK));
    string filename1 = "app_file_ready_test1";
    size_t fileSize1 = BConstants::DEFAULT_SLICE_SIZE;
    shared_ptr<ISmallFileInfo> file1 = make_shared<SmallFileInfo>(filename1, fileSize1);
    ScanFileSingleton::GetInstance().smallFiles_.push_back(file1);
    extExtension_->DoPacket();
    EXPECT_EQ(ScanFileSingleton::GetInstance().pendingFileQueue_.size(), 1);

    string filename2 = "app_file_ready_test2";
    size_t fileSize2 = 10;
    shared_ptr<ISmallFileInfo> file2 = make_shared<SmallFileInfo>(filename2, fileSize2);
    ScanFileSingleton::GetInstance().smallFiles_.push_back(file1);
    ScanFileSingleton::GetInstance().smallFiles_.push_back(file2);
    extExtension_->DoPacket();
    EXPECT_EQ(ScanFileSingleton::GetInstance().pendingFileQueue_.size(), 3);
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_DoPacket_Test_0200";
}

/**
 * @tc.number: Ext_Extension_ScanAllDirs_Test_0100
 * @tc.name: Ext_Extension_ScanAllDirs_Test_0100
 * @tc.desc: 测试ScanAllDirs
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_ScanAllDirs_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_ScanAllDirs_Test_0100";
    ASSERT_TRUE(extExtension_ != nullptr);
    int64_t totalSize = 0;
    string config = "";
    BJsonCachedEntity<BJsonEntityExtensionConfig> cachedEntity(config);
    auto cache = cachedEntity.Structuralize();

    errno = EPERM;
    EXPECT_CALL(*funcMock_, mkdir(_, _)).WillOnce(Return(-1));
    EXPECT_CALL(*serviceMock_, StartAncoScanAllDirs(_)).WillRepeatedly(Return(ERR_OK));
    EXPECT_EQ(extExtension_->ScanAllDirs(cache, totalSize), BError::BackupErrorCode::E_PERM);
    errno = EEXIST;
    EXPECT_CALL(*funcMock_, mkdir(_, _)).WillOnce(Return(-1)).WillRepeatedly(Return(0));
    EXPECT_EQ(extExtension_->ScanAllDirs(cache, totalSize), 0);
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_ScanAllDirs_Test_0100";
}

/**
 * @tc.number: Ext_Extension_OnBackupExCallback_Test_0100
 * @tc.name: Ext_Extension_OnBackupExCallback_Test_0100
 * @tc.desc: 测试OnBackupExCallback
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_OnBackupExCallback_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_OnBackupExCallback_Test_0100";
    ASSERT_TRUE(extExtension_ != nullptr);
    auto obj = wptr<BackupExtExtension>(extExtension_);
    ErrCode errCode = BError(BError::Codes::OK).GetCode();
    string errMsg1 = "";
    extExtension_->OnBackupExCallback(obj)(errCode, errMsg1);
    EXPECT_EQ(extExtension_->compatibleDirs_.size(), 0);

    string errMsg2 = "{\"" + BConstants::COMPATIBLE_DIR_MAPPING + "\": [\"path1\", \"path2\"]}";
    extExtension_->OnBackupExCallback(obj)(errCode, errMsg2);
    EXPECT_EQ(extExtension_->compatibleDirs_.size(), 2);
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_OnBackupExCallback_Test_0100";
}

/**
 * @tc.number: Ext_Extension_DoBackupTask_Test_0100
 * @tc.name: Ext_Extension_DoBackupTask_Test_0100
 * @tc.desc: 测试DoBackupTask open失败场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_DoBackupTask_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_DoBackupTask_Test_0100";
    ASSERT_TRUE(extExtension_ != nullptr);
    EXPECT_CALL(*funcMock_, open(_, _)).WillRepeatedly([](const char* path, int mode) -> int {
        errno = EPERM;
        return -1;
    });
    int ret = 0;
    EXPECT_CALL(*serviceMock_, AppDone(_)).WillRepeatedly([&ret](int err) -> int {
        ret = err;
        return 0;
    });
    GTEST_LOG_(INFO) << "1. test open fail";
    extExtension_->DoBackupTask();
    EXPECT_EQ(ret, static_cast<int>(BError::Codes::EXT_REPORT_FILE_READY_FAIL));
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_DoBackupTask_Test_0100";
}

/**
 * @tc.number: Ext_Extension_DoBackupTask_Test_0200
 * @tc.name: Ext_Extension_DoBackupTask_Test_0200
 * @tc.desc: 测试DoBackupTask 正常场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_DoBackupTask_Test_0200, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_DoBackupTask_Test_0200";
    ASSERT_TRUE(extExtension_ != nullptr);
    string filename = "app_file_ready_test";
    string filePath = "/tmp";
    struct stat sta;
    shared_ptr<IFileInfo> file1 = make_shared<FileInfo>(filename, filePath, sta, false);
    shared_ptr<IFileInfo> file2 = make_shared<FileInfo>(filename, filePath, sta, true);
    ScanFileSingleton::GetInstance().pendingFileQueue_.push(file1);
    ScanFileSingleton::GetInstance().pendingFileQueue_.push(file2);
    ScanFileSingleton::GetInstance().pendingFileQueue_.push(nullptr);
    ScanFileSingleton::GetInstance().SetCompletedFlag(true);
    int ret = 0;
    EXPECT_CALL(*funcMock_, write(_, _, _)).WillRepeatedly([](int, const void *, size_t size) -> ssize_t {
        return size;
    });
    EXPECT_CALL(*serviceMock_, AppDone(_)).WillRepeatedly([&ret](int err) -> int {
        ret = err;
        return 0;
    });
    EXPECT_CALL(*funcMock_, open(_, _)).WillRepeatedly(Return(1));
    EXPECT_CALL(*funcMock_, close(_)).WillRepeatedly(Return(0));
    EXPECT_CALL(*funcMock_, fstat(_, _)).WillRepeatedly(Return(0));
    EXPECT_CALL(*funcMock_, lseek(_, _, _)).WillRepeatedly(Return(0));
    EXPECT_CALL(*funcMock_, read(_, _, _)).WillRepeatedly(Return(0));
    EXPECT_CALL(*funcMock_, stat(_, _)).WillRepeatedly(Return(0));
    EXPECT_CALL(*serviceMock_, AppFileReady(_, _, _)).WillRepeatedly(
        [](const std::string &fileName, int fd, int32_t errCode) -> int {
            ScanFileSingleton::GetInstance().SetCompletedFlag(true);
            return 0;
    });
    GTEST_LOG_(INFO) << "2. test ok";
    extExtension_->DoBackupTask();
    EXPECT_EQ(ret, 0);
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_DoBackupTask_Test_0200";
}

/**
 * @tc.number: Ext_Extension_DoBackupTask_Test_0300
 * @tc.name: Ext_Extension_DoBackupTask_Test_0300
 * @tc.desc: 测试DoBackupTask open权限场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_DoBackupTask_Test_0300, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_DoBackupTask_Test_0300";
    ASSERT_TRUE(extExtension_ != nullptr);
    string filename = "app_file_ready_test";
    string filePath = "/tmp";
    struct stat sta;
    shared_ptr<IFileInfo> file1 = make_shared<FileInfo>(filename, filePath, sta, false);
    shared_ptr<IFileInfo> file2 = make_shared<FileInfo>(filename, filePath, sta, true);
    ScanFileSingleton::GetInstance().pendingFileQueue_.push(file1);
    ScanFileSingleton::GetInstance().pendingFileQueue_.push(file2);
    ScanFileSingleton::GetInstance().pendingFileQueue_.push(nullptr);
    ScanFileSingleton::GetInstance().SetCompletedFlag(true);
    int ret = 0;
    EXPECT_CALL(*funcMock_, open(_, _)).WillRepeatedly([](const char* path, int mode) -> int {
        errno = ERR_NO_PERMISSION;
        return -1;
    });
    EXPECT_CALL(*serviceMock_, AppDone(_)).WillRepeatedly([&ret](int err) -> int {
        ret = err;
        return 0;
    });
    GTEST_LOG_(INFO) << "3. test open no permission";
    extExtension_->DoBackupTask();
    EXPECT_EQ(ret, static_cast<int>(BError::Codes::EXT_REPORT_FILE_READY_FAIL));
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_DoBackupTask_Test_0300";
}

/**
 * @tc.number: Ext_Extension_DivideIncludesByCompatInfo_Test_0100
 * @tc.name: Ext_Extension_DivideIncludesByCompatInfo_Test_0100
 * @tc.desc: 测试 DivideIncludesByCompatInfo dirMapping为空场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_DivideIncludesByCompatInfo_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_DivideIncludesByCompatInfo_Test_0100";
    ASSERT_TRUE(extExtension_ != nullptr);
    string config = "";
    BJsonCachedEntity<BJsonEntityExtensionConfig> cachedEntity(config);
    auto cache = cachedEntity.Structuralize();
    vector<string> includes = {};
    extExtension_->compatibleDirs_ = {"/p1/f1", "/p2"};
    EXPECT_EQ(extExtension_->DivideIncludesByCompatInfo(includes, cache).size(), 0);
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_DivideIncludesByCompatInfo_Test_0100";
}

/**
 * @tc.number: Ext_Extension_DivideIncludesByCompatInfo_Test_0200
 * @tc.name: Ext_Extension_DivideIncludesByCompatInfo_Test_0200
 * @tc.desc: 测试 DivideIncludesByCompatInfo compatibleDirs_为空场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_DivideIncludesByCompatInfo_Test_0200, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_DivideIncludesByCompatInfo_Test_0200";
    ASSERT_TRUE(extExtension_ != nullptr);
    string_view sv1 = R"({"compatibleDirMapping": [{"backupDir": "123", "restoreDir": "456"}]})";
    BJsonCachedEntity<BJsonEntityExtensionConfig> cachedEntity(sv1);
    auto cache = cachedEntity.Structuralize();
    vector<string> includes = {};
    extExtension_->compatibleDirs_ = {};
    EXPECT_EQ(extExtension_->DivideIncludesByCompatInfo(includes, cache).size(), 0);
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_DivideIncludesByCompatInfo_Test_0200";
}

/**
 * @tc.number: Ext_Extension_DivideIncludesByCompatInfo_Test_300
 * @tc.name: Ext_Extension_DivideIncludesByCompatInfo_Test_300
 * @tc.desc: 测试 DivideIncludesByCompatInfo includes为空场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_DivideIncludesByCompatInfo_Test_300, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_DivideIncludesByCompatInfo_Test_300";
    ASSERT_TRUE(extExtension_ != nullptr);
    string_view sv1 = R"({"compatibleDirMapping": [{"backupDir": "/bak/p1", "restoreDir": "/p1"}]})";
    BJsonCachedEntity<BJsonEntityExtensionConfig> cachedEntity(sv1);
    auto cache = cachedEntity.Structuralize();
    vector<string> includes = {};
    extExtension_->compatibleDirs_ = {"/p2", "/p3"};
    EXPECT_EQ(extExtension_->DivideIncludesByCompatInfo(includes, cache).size(), 0);
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_DivideIncludesByCompatInfo_Test_300";
}

/**
 * @tc.number: Ext_Extension_DivideIncludesByCompatInfo_Test_0400
 * @tc.name: Ext_Extension_DivideIncludesByCompatInfo_Test_0400
 * @tc.desc: 测试 DivideIncludesByCompatInfo enabledCompatDirs_为空场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_DivideIncludesByCompatInfo_Test_0400, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_DivideIncludesByCompatInfo_Test_0400";
    ASSERT_TRUE(extExtension_ != nullptr);
    string_view sv1 = R"({"compatibleDirMapping": [{"backupDir": "/bak/p1", "restoreDir": "/p1"}]})";
    BJsonCachedEntity<BJsonEntityExtensionConfig> cachedEntity(sv1);
    auto cache = cachedEntity.Structuralize();
    vector<string> includes = {"/p1", "/p4"};
    extExtension_->compatibleDirs_ = {"/p2", "/p3"};
    EXPECT_EQ(extExtension_->DivideIncludesByCompatInfo(includes, cache).size(), 0);
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_DivideIncludesByCompatInfo_Test_0400";
}

/**
 * @tc.number: Ext_Extension_DivideIncludesByCompatInfo_Test_0500
 * @tc.name: Ext_Extension_DivideIncludesByCompatInfo_Test_0500
 * @tc.desc: 测试 DivideIncludesByCompatInfo 成功场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_DivideIncludesByCompatInfo_Test_0500, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_DivideIncludesByCompatInfo_Test_0500";
    ASSERT_TRUE(extExtension_ != nullptr);
    string_view sv1 = R"({"compatibleDirMapping": [{"backupDir": "/bak/p1", "restoreDir": "/p1"}]})";
    BJsonCachedEntity<BJsonEntityExtensionConfig> cachedEntity(sv1);
    auto cache = cachedEntity.Structuralize();
    vector<string> includes = {"/p1", "/p4"};
    extExtension_->compatibleDirs_ = {"/p1", "/p3"};
    EXPECT_EQ(extExtension_->DivideIncludesByCompatInfo(includes, cache).size(), 1);
    EXPECT_EQ(includes.size(), 1);
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_DivideIncludesByCompatInfo_Test_0500";
}

/**
 * @tc.number: Ext_Extension_OpenFileWithFDSan_Test_0100
 * @tc.name: Ext_Extension_OpenFileWithFDSan_Test_0100
 * @tc.desc: 测试OpenFileWithFDSan成功场景（fd >= 0）
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_OpenFileWithFDSan_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_OpenFileWithFDSan_Test_0100";
    ASSERT_TRUE(extExtension_ != nullptr);
    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce(Return(5));
    EXPECT_CALL(*funcMock_, fdsan_exchange_owner_tag(_, _, _)).WillOnce(Return());
    string testPath = "/data/test/file.txt";
    int fd = extExtension_->OpenFileWithFDSan(testPath);
    EXPECT_EQ(fd, 5);
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_OpenFileWithFDSan_Test_0100";
}

/**
 * @tc.number: Ext_Extension_OpenFileWithFDSan_Test_0200
 * @tc.name: Ext_Extension_OpenFileWithFDSan_Test_0200
 * @tc.desc: 测试OpenFileWithFDSan失败场景（fd < 0）
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_OpenFileWithFDSan_Test_0200, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_OpenFileWithFDSan_Test_0200";
    ASSERT_TRUE(extExtension_ != nullptr);
    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce(Return(-1));
    string testPath = "/data/test/nonexistent.txt";
    int fd = extExtension_->OpenFileWithFDSan(testPath);
    EXPECT_LT(fd, 0);
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_OpenFileWithFDSan_Test_0200";
}

/**
 * @tc.number: Ext_Extension_CloseFileWithFDSan_Test_0100
 * @tc.name: Ext_Extension_CloseFileWithFDSan_Test_0100
 * @tc.desc: 测试CloseFileWithFDSan有效fd场景（fd >= 0）
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_CloseFileWithFDSan_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_CloseFileWithFDSan_Test_0100";
    ASSERT_TRUE(extExtension_ != nullptr);
    EXPECT_CALL(*funcMock_, fdsan_close_with_tag(_, _)).WillOnce(Return(0));
    int validFd = 5;
    extExtension_->CloseFileWithFDSan(validFd);
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_CloseFileWithFDSan_Test_0100";
}

/**
 * @tc.number: Ext_Extension_CloseFileWithFDSan_Test_0200
 * @tc.name: Ext_Extension_CloseFileWithFDSan_Test_0200
 * @tc.desc: 测试CloseFileWithFDSan无效fd场景（fd < 0）
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_CloseFileWithFDSan_Test_0200, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_CloseFileWithFDSan_Test_0200";
    ASSERT_TRUE(extExtension_ != nullptr);
    // 当fd < 0时，不应该调用fdsan_close_with_tag
    EXPECT_CALL(*funcMock_, fdsan_close_with_tag(_, _)).Times(0);
    int invalidFd = -1;
    extExtension_->CloseFileWithFDSan(invalidFd);
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_CloseFileWithFDSan_Test_0200";
}

/**
 * @tc.number: Ext_Extension_GetRestoreTempPath_Test_0000
 * @tc.name: Ext_Extension_GetRestoreTempPath_Test_0000
 * @tc.desc: 测试 GetRestoreTempPath
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_GetRestoreTempPath_Test_0000, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_GetRestoreTempPath_Test_0000";
    std::string bundleName = BConstants::BUNDLE_MEDIAL_DATA;
    auto ret = BackupPathUtils::GetRestoreTempPath(bundleName);
    EXPECT_EQ(ret, string(BConstants::PATH_MEDIALDATA_BACKUP_HOME)
        .append(BConstants::SA_BUNDLE_BACKUP_RESTORE));

    bundleName = "test";
    ret = BackupPathUtils::GetRestoreTempPath(bundleName);
    EXPECT_EQ(ret, string(BConstants::PATH_BUNDLE_BACKUP_HOME)
        .append(BConstants::SA_BUNDLE_BACKUP_RESTORE));
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_GetRestoreTempPath_Test_0000";
}

/**
 * @tc.number: Ext_Extension_GetRestoreTempPath_Test_0001
 * @tc.name: Ext_Extension_GetRestoreTempPath_Test_0001
 * @tc.desc: 测试 GetRestoreTempPath
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_GetRestoreTempPath_Test_0001, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_GetRestoreTempPath_Test_0001";
    // 工具函数在独立编译单元，无法注入 mkdir mock；仅覆盖不触发 mkdir 的分支
    std::string hashName = "file_anco";
    std::string hashName2 = "file.txt";
    EXPECT_EQ(BackupPathUtils::GetRestoreTempPath(BConstants::BUNDLE_FILE_MANAGER, hashName),
        BConstants::GetAncoRestoreDir(BConstants::BUNDLE_FILE_MANAGER));
    EXPECT_EQ(BackupPathUtils::GetRestoreTempPath(BConstants::BUNDLE_MEDIAL_DATA, hashName2),
        string(BConstants::PATH_MEDIALDATA_BACKUP_HOME).append(BConstants::SA_BUNDLE_BACKUP_RESTORE));
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_GetRestoreTempPath_Test_0001";
}

/**
 * @tc.number: Ext_Extension_GetRestoreTempPath_Test_0002
 * @tc.name: Ext_Extension_GetRestoreTempPath_Test_0002
 * @tc.desc: 测试 GetRestoreTempPath
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_GetRestoreTempPath_Test_0002, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_GetRestoreTempPath_Test_0002";
    // anco 分支不触发 mkdir
    std::string hashName = "file_anco";
    EXPECT_EQ(BackupPathUtils::GetRestoreTempPath(BConstants::BUNDLE_FILE_MANAGER, hashName),
        BConstants::GetAncoRestoreDir(BConstants::BUNDLE_FILE_MANAGER));
    EXPECT_EQ(BackupPathUtils::GetRestoreTempPath(BConstants::BUNDLE_MEDIAL_DATA, hashName),
        BConstants::GetAncoRestoreDir(BConstants::BUNDLE_MEDIAL_DATA));
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_GetRestoreTempPath_Test_0002";
}

/**
 * @tc.number: Ext_Extension_GetIncrementalFileHandlePath_Test_0000
 * @tc.name: Ext_Extension_GetIncrementalFileHandlePath_Test_0000
 * @tc.desc: 测试 GetIncrementalFileHandlePath
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_GetIncrementalFileHandlePath_Test_0000, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_GetIncrementalFileHandlePath_Test_0000";

    const string fileName = "1.txt";
    const string fileName2 = "test_anco";
    string fullPath;
    EXPECT_EQ(GetIncrementalFileHandlePath(fileName, BUNDLE_NAME, fullPath), ERR_OK);
    EXPECT_EQ(GetIncrementalFileHandlePath(fileName, BConstants::BUNDLE_FILE_MANAGER, fullPath), ERR_OK);
    EXPECT_EQ(GetIncrementalFileHandlePath(fileName2, BConstants::BUNDLE_FILE_MANAGER, fullPath), ERR_OK);
    EXPECT_EQ(GetIncrementalFileHandlePath(fileName, BConstants::BUNDLE_MEDIAL_DATA, fullPath), ERR_OK);
    EXPECT_EQ(GetIncrementalFileHandlePath(fileName2, BConstants::BUNDLE_MEDIAL_DATA, fullPath), ERR_OK);
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_GetIncrementalFileHandlePath_Test_0000";
}

/**
 * @tc.number: Ext_Extension_ReportAppFileReady_Test_0000
 * @tc.name: Ext_Extension_ReportAppFileReady_Test_0000
 * @tc.desc: 测试 ReportAppFileReady - 普通小文件
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_ReportAppFileReady_Test_0000, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_ReportAppFileReady_Test_0000";
    struct stat sta;
    auto fileInfo = make_shared<FileInfo>("", "", sta, false);
    int fdNum = 0;

    // success
    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce(Return(100));
    EXPECT_CALL(*funcMock_, fdsan_exchange_owner_tag(_, _, _)).WillOnce(Return());
    EXPECT_CALL(*serviceMock_, AppFileReady(_, _, _)).WillOnce(Return(0));
    EXPECT_CALL(*funcMock_, fdsan_close_with_tag(_, _)).WillOnce(Return(0));
    EXPECT_CALL(*funcMock_, RemoveFile(_)).WillOnce(Return(true));

    EXPECT_TRUE(SUCCEEDED(extExtension_->ReportAppFileReady(fileInfo, fdNum)));

    // fail
    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce(Invoke([&](const char *filename, int flags, ...) {
        errno = ERR_NO_PERMISSION;
        return -1;
    }));
    EXPECT_EQ(extExtension_->ReportAppFileReady(fileInfo, fdNum), ERR_NO_PERMISSION);

    // fail
    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce(Invoke([&](const char *filename, int flags, ...) {
        errno = ERR_NO_PERMISSION + 1;
        return -1;
    }));
    // 当open失败(fdval < 0)时，不应调用fdsan_exchange_owner_tag
    EXPECT_CALL(*funcMock_, fdsan_exchange_owner_tag(_, _, _)).Times(0);
    EXPECT_CALL(*serviceMock_, AppFileReadyWithoutFd(_, _)).WillOnce(Return(-1));
    EXPECT_FALSE(SUCCEEDED(extExtension_->ReportAppFileReady(fileInfo, fdNum)));

    // fail
    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce(Return(100));
    EXPECT_CALL(*funcMock_, fdsan_exchange_owner_tag(_, _, _)).WillOnce(Return());
    ServiceClient::serviceProxy_ = nullptr;
    EXPECT_CALL(*funcMock_, fdsan_close_with_tag(_, _)).WillOnce(Return(0));
    EXPECT_EQ(extExtension_->ReportAppFileReady(fileInfo, fdNum),
        static_cast<int32_t>(BError::Codes::EXT_CLIENT_IS_NULL));
    ServiceClient::serviceProxy_ = serviceMock_;

    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_ReportAppFileReady_Test_0000";
}

/**
 * @tc.number: Ext_Extension_ReportAppFileReady_Test_0001
 * @tc.name: Ext_Extension_ReportAppFileReady_Test_0001
 * @tc.desc: 测试 ReportAppFileReady - TRUE - 普通大文件
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_ReportAppFileReady_Test_0001, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_ReportAppFileReady_Test_0001";
    struct stat sta;
    auto fileInfo = make_shared<CompatibleFileInfo>("", "", sta, true, "");
    int fdNum = 0;

    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce(Return(100));
    EXPECT_CALL(*funcMock_, fdsan_exchange_owner_tag(_, _, _)).WillOnce(Return());
    EXPECT_CALL(*serviceMock_, AppFileReady(_, _, _)).WillOnce(Return(0));
    EXPECT_CALL(*funcMock_, fdsan_close_with_tag(_, _)).WillOnce(Return(0));

    EXPECT_TRUE(SUCCEEDED(extExtension_->ReportAppFileReady(fileInfo, fdNum)));
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_ReportAppFileReady_Test_0001";
}

/**
 * @tc.number: Ext_Extension_ReportAppFileReady_Test_0002
 * @tc.name: Ext_Extension_ReportAppFileReady_Test_0002
 * @tc.desc: 测试 ReportAppFileReady - 特殊小文件
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_ReportAppFileReady_Test_0002, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_ReportAppFileReady_Test_0002";
    struct stat sta;
    auto fileInfo = make_shared<AncoFileInfo>("", "", sta, false);
    auto fileInfo2 = make_shared<AncoFileInfo>("", "", sta, false);
    int fdNum = 0;

    // success
    EXPECT_CALL(*serviceMock_, AppAncoFileReady(_, _, _, _)).WillOnce(Return(0));
    EXPECT_TRUE(SUCCEEDED(extExtension_->ReportAppFileReady(fileInfo, fdNum)));

    // fail
    EXPECT_CALL(*serviceMock_, AppAncoFileReady(_, _, _, _)).WillOnce(Return(-1));
    EXPECT_FALSE(SUCCEEDED(extExtension_->ReportAppFileReady(fileInfo2, fdNum)));

    // fail
    ServiceClient::serviceProxy_ = nullptr;
    EXPECT_EQ(extExtension_->ReportAppFileReady(fileInfo, fdNum),
        static_cast<int32_t>(BError::Codes::EXT_CLIENT_IS_NULL));
    ServiceClient::serviceProxy_ = serviceMock_;
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_ReportAppFileReady_Test_0002";
}

/**
 * @tc.number: Ext_Extension_ReportAppFileReady_Test_0003
 * @tc.name: Ext_Extension_ReportAppFileReady_Test_0003
 * @tc.desc: 测试 ReportAppFileReady - TRUE - 特殊大文件
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_ReportAppFileReady_Test_0003, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_ReportAppFileReady_Test_0003";
    struct stat sta;
    auto fileInfo = make_shared<AncoCompatibleFileInfo>("", "", sta, true, "");
    int fdNum = 0;

    EXPECT_CALL(*serviceMock_, AppAncoFileReady(_, _, _, _)).WillOnce(Return(0));
    EXPECT_TRUE(SUCCEEDED(extExtension_->ReportAppFileReady(fileInfo, fdNum)));
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_ReportAppFileReady_Test_0003";
}

/**
 * @tc.number: Ext_Extension_DoIncrementalRestore_Test_0000
 * @tc.name: Ext_Extension_DoIncrementalRestore_Test_0000
 * @tc.desc: 测试 DoIncrementalRestore
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_DoIncrementalRestore_Test_0000, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_DoIncrementalRestore_Test_0000";
    auto oldBundleName = extExtension_->bundleName_;
    extExtension_->bundleName_ = BConstants::BUNDLE_FILE_MANAGER;
    EXPECT_CALL(*funcMock_, open(_, _)).WillRepeatedly(Return(-1));
    EXPECT_EQ(extExtension_->DoIncrementalRestore(), ERR_OK);
    extExtension_->bundleName_ = oldBundleName;
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_DoIncrementalRestore_Test_0000";
}

/**
 * @tc.number: Ext_Extension_ProcessTarFile_Test_0000
 * @tc.name: Ext_Extension_ProcessTarFile_Test_0000
 * @tc.desc: 测试 ProcessTarFile - SUCEESS
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_ProcessTarFile_Test_0000, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_ProcessTarFile_Test_0000";
    auto oldParam = std::make_tuple(extExtension_->bundleName_, extExtension_->isDebug_);
    extExtension_->bundleName_ = BConstants::BUNDLE_FILE_MANAGER;
    extExtension_->isDebug_ = true;

    std::string item;
    std::vector<ExtManageInfo> extManageInfo(1);
    std::tuple<std::vector<string>, std::vector<int64_t>, std::vector<string>> ancoTarInfo;
    std::string tempPath;
    item = "1.tar";
    extManageInfo.back().hashName = "1.tar";
    extManageInfo.back().isUserTar = false;
    auto backInput = std::make_tuple(item, extManageInfo, ancoTarInfo, tempPath);

    // -------------------------- if - false
    // 1
    std::tie(item, extManageInfo, ancoTarInfo, tempPath) = backInput;
    item = "1.txt";
    EXPECT_EQ(extExtension_->ProcessTarFile(item, extManageInfo, ancoTarInfo, tempPath), ERR_OK);
    // 2
    std::tie(item, extManageInfo, ancoTarInfo, tempPath) = backInput;
    extManageInfo.back().isUserTar = true;
    EXPECT_EQ(extExtension_->ProcessTarFile(item, extManageInfo, ancoTarInfo, tempPath), ERR_OK);

    // -------------------------- if - true
    // 3
    std::tie(item, extManageInfo, ancoTarInfo, tempPath) = backInput;
    EXPECT_CALL(*extBackupMock_, GetExtensionAction()).WillOnce(Return(BConstants::ExtensionAction::BACKUP));
    EXPECT_EQ(extExtension_->ProcessTarFile(item, extManageInfo, ancoTarInfo, tempPath), EPERM);

    EXPECT_CALL(*extBackupMock_, GetExtensionAction()).WillRepeatedly(Return(BConstants::ExtensionAction::RESTORE));
    EXPECT_CALL(*funcMock_, mkdir(_, _)).WillRepeatedly(Return(0));

    // 4
    std::tie(item, extManageInfo, ancoTarInfo, tempPath) = backInput;
    item = "test../../test.tar";
    EXPECT_EQ(extExtension_->ProcessTarFile(item, extManageInfo, ancoTarInfo, tempPath), ERR_INVALID_VALUE);

    std::tie(extExtension_->bundleName_, extExtension_->isDebug_) = oldParam;
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_ProcessTarFile_Test_0000";
}

/**
 * @tc.number: Ext_Extension_ProcessTarFile_Test_0001
 * @tc.name: Ext_Extension_ProcessTarFile_Test_0001
 * @tc.desc: 测试 ProcessTarFile - SUCEESS
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_ProcessTarFile_Test_0001, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_ProcessTarFile_Test_0001";
    auto oldParam = std::make_tuple(extExtension_->bundleName_, extExtension_->isDebug_);
    extExtension_->bundleName_ = BConstants::BUNDLE_FILE_MANAGER;
    extExtension_->isDebug_ = true;

    std::string item;
    std::vector<ExtManageInfo> extManageInfo(1);
    std::tuple<std::vector<string>, std::vector<int64_t>, std::vector<string>> ancoTarInfo;
    std::string tempPath;
    item = "1.tar";
    extManageInfo.back().hashName = "1.tar";
    extManageInfo.back().isUserTar = false;
    auto backInput = std::make_tuple(item, extManageInfo, ancoTarInfo, tempPath);

    EXPECT_CALL(*extBackupMock_, GetExtensionAction()).WillRepeatedly(Return(BConstants::ExtensionAction::RESTORE));
    EXPECT_CALL(*funcMock_, mkdir(_, _)).WillRepeatedly(Return(0));

    // 5
    std::tie(item, extManageInfo, ancoTarInfo, tempPath) = backInput;
    item = "1_anco.tar";
    EXPECT_EQ(extExtension_->ProcessTarFile(item, extManageInfo, ancoTarInfo, tempPath), ERR_OK);

    EXPECT_CALL(*funcMock_, open(_, _)).WillRepeatedly(Invoke([&](const char *filename, int flags, ...) {
        errno = ERR_OK;
        return -1;
    }));
    EXPECT_CALL(*funcMock_, fopen(_, _)).WillRepeatedly(Invoke([&](const char *pathname, const char *mode) {
        errno = ERR_OK;
        return nullptr;
    }));
    EXPECT_CALL(*funcMock_, RemoveFile(_)).WillRepeatedly(Return(true));

    // 6
    std::tie(item, extManageInfo, ancoTarInfo, tempPath) = backInput;
    EXPECT_CALL(*extBackupMock_, SpecialVersionForCloneAndCloud()).WillOnce(Return(false));
    EXPECT_CALL(*extBackupMock_, UseFullBackupOnly()).WillOnce(Return(false));
    EXPECT_EQ(extExtension_->ProcessTarFile(item, extManageInfo, ancoTarInfo, tempPath), ERR_OK);

    std::tie(extExtension_->bundleName_, extExtension_->isDebug_) = oldParam;
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_ProcessTarFile_Test_0001";
}

/**
 * @tc.number: Ext_Extension_ProcessTarFile_Test_0002
 * @tc.name: Ext_Extension_ProcessTarFile_Test_0002
 * @tc.desc: 测试 ProcessTarFile - SUCEESS
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_ProcessTarFile_Test_0002, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_ProcessTarFile_Test_0002";
    auto oldParam = std::make_tuple(extExtension_->bundleName_, extExtension_->isDebug_);
    extExtension_->bundleName_ = BConstants::BUNDLE_FILE_MANAGER;
    extExtension_->isDebug_ = true;

    std::string item;
    std::vector<ExtManageInfo> extManageInfo(1);
    std::tuple<std::vector<string>, std::vector<int64_t>, std::vector<string>> ancoTarInfo;
    std::string tempPath;
    item = "1.tar";
    extManageInfo.back().hashName = "1.tar";
    extManageInfo.back().isUserTar = false;
    auto backInput = std::make_tuple(item, extManageInfo, ancoTarInfo, tempPath);

    EXPECT_CALL(*extBackupMock_, GetExtensionAction()).WillRepeatedly(Return(BConstants::ExtensionAction::RESTORE));
    EXPECT_CALL(*funcMock_, mkdir(_, _)).WillRepeatedly(Return(0));
    EXPECT_CALL(*funcMock_, open(_, _)).WillRepeatedly(Invoke([&](const char *filename, int flags, ...) {
        errno = ERR_OK;
        return -1;
    }));
    EXPECT_CALL(*funcMock_, fopen(_, _)).WillRepeatedly(Invoke([&](const char *pathname, const char *mode) {
        errno = ERR_OK;
        return nullptr;
    }));
    EXPECT_CALL(*funcMock_, RemoveFile(_)).WillRepeatedly(Return(true));

    // 7
    std::tie(item, extManageInfo, ancoTarInfo, tempPath) = backInput;
    EXPECT_CALL(*extBackupMock_, SpecialVersionForCloneAndCloud()).WillOnce(Return(true));
    EXPECT_EQ(extExtension_->ProcessTarFile(item, extManageInfo, ancoTarInfo, tempPath), ERR_OK);

    // 8
    std::tie(item, extManageInfo, ancoTarInfo, tempPath) = backInput;
    EXPECT_CALL(*extBackupMock_, SpecialVersionForCloneAndCloud()).WillOnce(Return(false));
    EXPECT_CALL(*extBackupMock_, UseFullBackupOnly()).WillOnce(Return(true));
    EXPECT_EQ(extExtension_->ProcessTarFile(item, extManageInfo, ancoTarInfo, tempPath), ERR_OK);

    std::tie(extExtension_->bundleName_, extExtension_->isDebug_) = oldParam;
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_ProcessTarFile_Test_0002";
}

/**
 * @tc.number: Ext_Extension_RestoreBigFileAfter_Test_0000
 * @tc.name: Ext_Extension_RestoreBigFileAfter_Test_0000
 * @tc.desc: 测试 RestoreBigFileAfter
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_RestoreBigFileAfter_Test_0000, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_RestoreBigFileAfter_Test_0000";
    string filePath = string(BConstants::PATH_FILEMANAGE_BACKUP_HOME_ANCO).append(BConstants::SA_BUNDLE_BACKUP_RESTORE)
        .append("1.txt");
    struct stat sta;
    extExtension_->errFileInfos_.clear();

    // 1
    EXPECT_CALL(*funcMock_, chmod(_, _)).WillOnce(Return(0));
    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce(Invoke([&](const char *filename, int flags, ...) {
        errno = ERR_NO_PERMISSION;
        return -1;
    }));
    extExtension_->RestoreBigFileAfter(filePath, sta);
    EXPECT_NE(extExtension_->errFileInfos_.find(filePath), extExtension_->errFileInfos_.end());

    // 2
    extExtension_->errFileInfos_.clear();
    EXPECT_CALL(*funcMock_, chmod(_, _)).WillOnce(Return(0));
    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce(Invoke([&](const char *filename, int flags, ...) {
        errno = ERR_OK;
        return 100;
    }));
    EXPECT_CALL(*funcMock_, futimens(_, _)).WillOnce(Return(0));
    extExtension_->RestoreBigFileAfter(filePath, sta);
    EXPECT_EQ(extExtension_->errFileInfos_.find(filePath), extExtension_->errFileInfos_.end());

    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_RestoreBigFileAfter_Test_0000";
}

/**
 * @tc.number: Ext_Extension_BuildCompatibleDirMapping_Test_0100
 * @tc.name: Ext_Extension_BuildCompatibleDirMapping_Test_0100
 * @tc.desc: 测试BuildCompatibleDirMapping extension_为空场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_BuildCompatibleDirMapping_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_BuildCompatibleDirMapping_Test_0100";
    auto tempExt = extExtension_->extension_;
    extExtension_->extension_ = nullptr;
    auto mapping = extExtension_->BuildCompatibleDirMapping();
    EXPECT_TRUE(mapping.empty());
    extExtension_->extension_ = tempExt;
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_BuildCompatibleDirMapping_Test_0100";
}

/**
 * @tc.number: Ext_Extension_BuildCompatibleDirMapping_Test_0200
 * @tc.name: Ext_Extension_BuildCompatibleDirMapping_Test_0200
 * @tc.desc: 测试BuildCompatibleDirMapping config为空场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_BuildCompatibleDirMapping_Test_0200, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_BuildCompatibleDirMapping_Test_0200";
    ASSERT_TRUE(extExtension_ != nullptr);
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Return(""));
    auto mapping = extExtension_->BuildCompatibleDirMapping();
    EXPECT_TRUE(mapping.empty());
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_BuildCompatibleDirMapping_Test_0200";
}

/**
 * @tc.number: Ext_Extension_BuildCompatibleDirMapping_Test_0300
 * @tc.name: Ext_Extension_BuildCompatibleDirMapping_Test_0300
 * @tc.desc: 测试BuildCompatibleDirMapping compatibleDirs_为空场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_BuildCompatibleDirMapping_Test_0300, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_BuildCompatibleDirMapping_Test_0300";
    ASSERT_TRUE(extExtension_ != nullptr);
    string_view sv1 = R"({"compatibleDirMapping": [{"backupDir": "/bak/p1", "restoreDir": "/p1"}]})";
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Return(string(sv1)));
    extExtension_->compatibleDirs_ = {};
    auto mapping = extExtension_->BuildCompatibleDirMapping();
    EXPECT_TRUE(mapping.empty());
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_BuildCompatibleDirMapping_Test_0300";
}

/**
 * @tc.number: Ext_Extension_BuildCompatibleDirMapping_Test_0400
 * @tc.name: Ext_Extension_BuildCompatibleDirMapping_Test_0400
 * @tc.desc: 测试BuildCompatibleDirMapping 无匹配场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_BuildCompatibleDirMapping_Test_0400, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_BuildCompatibleDirMapping_Test_0400";
    ASSERT_TRUE(extExtension_ != nullptr);
    string_view sv1 =
        R"({"includes": ["/p2", "/p3"],)"
        R"("compatibleDirMapping": [{"backupDir": "/bak/p1", "restoreDir": "/p1"}]})";
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Return(string(sv1)));
    extExtension_->compatibleDirs_ = {"/p2", "/p3"};
    auto mapping = extExtension_->BuildCompatibleDirMapping();
    EXPECT_TRUE(mapping.empty());
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_BuildCompatibleDirMapping_Test_0400";
}

/**
 * @tc.number: Ext_Extension_BuildCompatibleDirMapping_Test_0500
 * @tc.name: Ext_Extension_BuildCompatibleDirMapping_Test_0500
 * @tc.desc: 测试BuildCompatibleDirMapping 成功匹配场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_BuildCompatibleDirMapping_Test_0500, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_BuildCompatibleDirMapping_Test_0500";
    ASSERT_TRUE(extExtension_ != nullptr);
    string_view sv1 =
        R"({"includes": ["/p1", "/p3"],)"
        R"("compatibleDirMapping": [{"backupDir": "/bak/p1", "restoreDir": "/p1"},)"
        R"( {"backupDir": "/bak/p2", "restoreDir": "/p2"}]})";
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Return(string(sv1)));
    extExtension_->compatibleDirs_ = {"/p1", "/p3"};
    auto mapping = extExtension_->BuildCompatibleDirMapping();
    EXPECT_EQ(mapping.size(), 1u);
    EXPECT_NE(mapping.find("bak/p1"), mapping.end());
    EXPECT_EQ(mapping["bak/p1"], "p1");
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_BuildCompatibleDirMapping_Test_0500";
}

/**
 * @tc.number: Ext_Extension_BuildCompatibleDirMapping_Test_0600
 * @tc.name: Ext_Extension_BuildCompatibleDirMapping_Test_0600
 * @tc.desc: 测试BuildCompatibleDirMapping 含..路径遍历攻击防护(BDir::IsFilePathValid)
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_BuildCompatibleDirMapping_Test_0600, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_BuildCompatibleDirMapping_Test_0600";
    ASSERT_TRUE(extExtension_ != nullptr);
    string_view sv1 =
        R"({"includes": ["/p1"],)"
        R"("compatibleDirMapping": [{"backupDir": "/bak/../p1", "restoreDir": "/p1"}]})";
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Return(string(sv1)));
    extExtension_->compatibleDirs_ = {"/p1"};
    auto mapping = extExtension_->BuildCompatibleDirMapping();
    EXPECT_TRUE(mapping.empty()); // 含../的backupDir应被IsFilePathValid拦截

    string_view sv2 =
        R"({"includes": ["/p1/.."],)"
        R"("compatibleDirMapping": [{"backupDir": "/bak/p1", "restoreDir": "/p1/.."}]})";
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Return(string(sv2)));
    mapping = extExtension_->BuildCompatibleDirMapping();
    EXPECT_TRUE(mapping.empty()); // 以/..结尾的restoreDir应被IsFilePathValid拦截
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_BuildCompatibleDirMapping_Test_0600";
}

/**
 * @tc.number: Ext_Extension_ApplyRestorePathMapping_Test_0100
 * @tc.name: Ext_Extension_ApplyRestorePathMapping_Test_0100
 * @tc.desc: 测试ApplyRestorePathMapping mapping为空场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_ApplyRestorePathMapping_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_ApplyRestorePathMapping_Test_0100";
    ASSERT_TRUE(extExtension_ != nullptr);
    extExtension_->compatDirMapping_ = {};
    unordered_map<string, struct ReportFileInfo> localFilesInfo;
    struct ReportFileInfo info;
    info.filePath = "/data/test/file.txt";
    localFilesInfo.emplace("/data/test/file.txt", info);
    extExtension_->ApplyRestorePathMapping(localFilesInfo);
    EXPECT_EQ(localFilesInfo.size(), 1u);
    EXPECT_TRUE(localFilesInfo.begin()->second.restorePath.empty());
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_ApplyRestorePathMapping_Test_0100";
}

/**
 * @tc.number: Ext_Extension_ApplyRestorePathMapping_Test_0200
 * @tc.name: Ext_Extension_ApplyRestorePathMapping_Test_0200
 * @tc.desc: 测试ApplyRestorePathMapping localFilesInfo为空场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_ApplyRestorePathMapping_Test_0200, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_ApplyRestorePathMapping_Test_0200";
    ASSERT_TRUE(extExtension_ != nullptr);
    extExtension_->compatDirMapping_ = {{"/bak/p1", "/p1"}};
    unordered_map<string, struct ReportFileInfo> localFilesInfo;
    extExtension_->ApplyRestorePathMapping(localFilesInfo);
    EXPECT_TRUE(localFilesInfo.empty());
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_ApplyRestorePathMapping_Test_0200";
}

/**
 * @tc.number: Ext_Extension_ApplyRestorePathMapping_Test_0300
 * @tc.name: Ext_Extension_ApplyRestorePathMapping_Test_0300
 * @tc.desc: 测试ApplyRestorePathMapping 成功匹配场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_ApplyRestorePathMapping_Test_0300, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_ApplyRestorePathMapping_Test_0300";
    ASSERT_TRUE(extExtension_ != nullptr);
    extExtension_->compatDirMapping_ = {{"/bak/p1", "/p1"}};
    unordered_map<string, struct ReportFileInfo> localFilesInfo;
    struct ReportFileInfo info;
    info.filePath = "/bak/p1/sub/file.txt";
    localFilesInfo.emplace("/bak/p1/sub/file.txt", info);
    extExtension_->ApplyRestorePathMapping(localFilesInfo);
    EXPECT_EQ(localFilesInfo.size(), 1u);
    EXPECT_NE(localFilesInfo.find("/p1/sub/file.txt"), localFilesInfo.end());
    EXPECT_EQ(localFilesInfo["/p1/sub/file.txt"].restorePath, "/p1/sub/file.txt");
    EXPECT_EQ(localFilesInfo["/p1/sub/file.txt"].filePath, "/bak/p1/sub/file.txt");
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_ApplyRestorePathMapping_Test_0300";
}

/**
 * @tc.number: Ext_Extension_ApplyRestorePathMapping_Test_0400
 * @tc.name: Ext_Extension_ApplyRestorePathMapping_Test_0400
 * @tc.desc: 测试ApplyRestorePathMapping 精确匹配目录(无子路径)场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_ApplyRestorePathMapping_Test_0400, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_ApplyRestorePathMapping_Test_0400";
    ASSERT_TRUE(extExtension_ != nullptr);
    extExtension_->compatDirMapping_ = {{"/bak/p1", "/p1"}};
    unordered_map<string, struct ReportFileInfo> localFilesInfo;
    struct ReportFileInfo info;
    info.filePath = "/bak/p1";
    info.isDir = true;
    localFilesInfo.emplace("/bak/p1", info);
    extExtension_->ApplyRestorePathMapping(localFilesInfo);
    EXPECT_EQ(localFilesInfo.size(), 1u);
    EXPECT_NE(localFilesInfo.find("/p1/"), localFilesInfo.end());
    EXPECT_EQ(localFilesInfo["/p1/"].restorePath, "/p1/");
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_ApplyRestorePathMapping_Test_0400";
}

/**
 * @tc.number: Ext_Extension_ApplyRestorePathMapping_Test_0500
 * @tc.name: Ext_Extension_ApplyRestorePathMapping_Test_0500
 * @tc.desc: 测试ApplyRestorePathMapping 前缀不匹配场景(部分匹配但不以/分隔)
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_ApplyRestorePathMapping_Test_0500, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_ApplyRestorePathMapping_Test_0500";
    ASSERT_TRUE(extExtension_ != nullptr);
    extExtension_->compatDirMapping_ = {{"/bak/p1", "/p1"}};
    unordered_map<string, struct ReportFileInfo> localFilesInfo;
    struct ReportFileInfo info;
    info.filePath = "/bak/p1other/file.txt";
    localFilesInfo.emplace("/bak/p1other/file.txt", info);
    extExtension_->ApplyRestorePathMapping(localFilesInfo);
    EXPECT_EQ(localFilesInfo.size(), 1u);
    // 不应匹配，因为 /bak/p1other 不是 /bak/p1/ 子路径
    EXPECT_NE(localFilesInfo.find("/bak/p1other/file.txt"), localFilesInfo.end());
    EXPECT_TRUE(localFilesInfo.begin()->second.restorePath.empty());
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_ApplyRestorePathMapping_Test_0500";
}

/**
 * @tc.number: Ext_Extension_MapPathWithCompatDir_Test_0100
 * @tc.name: Ext_Extension_MapPathWithCompatDir_Test_0100
 * @tc.desc: 测试MapPathWithCompatDir mapping为空时返回原路径
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_MapPathWithCompatDir_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_MapPathWithCompatDir_Test_0100";
    ASSERT_TRUE(extExtension_ != nullptr);
    extExtension_->compatDirMapping_ = {};
    EXPECT_EQ(extExtension_->MapPathWithCompatDir("/bak/p1/file.txt", false), "/bak/p1/file.txt");
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_MapPathWithCompatDir_Test_0100";
}

/**
 * @tc.number: Ext_Extension_MapPathWithCompatDir_Test_0200
 * @tc.name: Ext_Extension_MapPathWithCompatDir_Test_0200
 * @tc.desc: 测试MapPathWithCompatDir 前缀匹配成功
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_MapPathWithCompatDir_Test_0200, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_MapPathWithCompatDir_Test_0200";
    ASSERT_TRUE(extExtension_ != nullptr);
    extExtension_->compatDirMapping_ = {{"/bak/p1", "/p1"}};
    EXPECT_EQ(extExtension_->MapPathWithCompatDir("/bak/p1/sub/file.txt", false), "/p1/sub/file.txt");
    EXPECT_EQ(extExtension_->MapPathWithCompatDir("/bak/p1", true), "/p1/");
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_MapPathWithCompatDir_Test_0200";
}

/**
 * @tc.number: Ext_Extension_MapPathWithCompatDir_Test_0300
 * @tc.name: Ext_Extension_MapPathWithCompatDir_Test_0300
 * @tc.desc: 测试MapPathWithCompatDir 前缀部分匹配但不以/分隔时返回原路径
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_MapPathWithCompatDir_Test_0300, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_MapPathWithCompatDir_Test_0300";
    ASSERT_TRUE(extExtension_ != nullptr);
    extExtension_->compatDirMapping_ = {{"/bak/p1", "/p1"}};
    EXPECT_EQ(extExtension_->MapPathWithCompatDir("/bak/p1other/file.txt", false), "/bak/p1other/file.txt");
    EXPECT_EQ(extExtension_->MapPathWithCompatDir("/data/other/file.txt", false), "/data/other/file.txt");
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_MapPathWithCompatDir_Test_0300";
}

/**
 * @tc.number: Ext_Extension_MapPathWithCompatDir_Test_0400
 * @tc.name: Ext_Extension_MapPathWithCompatDir_Test_0400
 * @tc.desc: 测试MapPathWithCompatDir 多条映射规则命中第一条
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_MapPathWithCompatDir_Test_0400, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_MapPathWithCompatDir_Test_0400";
    ASSERT_TRUE(extExtension_ != nullptr);
    extExtension_->compatDirMapping_ = {{"/bak/p1", "/p1"}, {"/bak/p2", "/p2"}};
    EXPECT_EQ(extExtension_->MapPathWithCompatDir("/bak/p2/a.txt", false), "/p2/a.txt");
    EXPECT_EQ(extExtension_->MapPathWithCompatDir("/bak/p1/b.txt", false), "/p1/b.txt");
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_MapPathWithCompatDir_Test_0400";
}

/**
 * @tc.number: Ext_Extension_MapPathWithCompatDir_Test_0500
 * @tc.name: Ext_Extension_MapPathWithCompatDir_Test_0500
 * @tc.desc: 测试MapPathWithCompatDir backupDir末尾带斜杠的场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_MapPathWithCompatDir_Test_0500, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_MapPathWithCompatDir_Test_0500";
    ASSERT_TRUE(extExtension_ != nullptr);
    extExtension_->compatDirMapping_ = {{"/bak/p1/", "/p1"}};
    // 文件: backupDir末尾带'/', 文件路径自然匹配子路径
    EXPECT_EQ(extExtension_->MapPathWithCompatDir("/bak/p1/sub/file.txt", false), "/p1/sub/file.txt");
    // 目录: isDir=true补齐末尾'/', 与backupDir前缀匹配
    EXPECT_EQ(extExtension_->MapPathWithCompatDir("/bak/p1", true), "/p1/");
    // 目录: 已有末尾'/', 直接匹配
    EXPECT_EQ(extExtension_->MapPathWithCompatDir("/bak/p1/", true), "/p1/");
    // 文件: filePath不在backupDir下, 不匹配
    EXPECT_EQ(extExtension_->MapPathWithCompatDir("/bak/p1other/file.txt", false), "/bak/p1other/file.txt");
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_MapPathWithCompatDir_Test_0500";
}

/**
 * @tc.number: Ext_Extension_ApplyRestorePathMapping_Test_0600
 * @tc.name: Ext_Extension_ApplyRestorePathMapping_Test_0600
 * @tc.desc: 测试ApplyRestorePathMapping 混合匹配和不匹配场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_ApplyRestorePathMapping_Test_0600, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_ApplyRestorePathMapping_Test_0600";
    ASSERT_TRUE(extExtension_ != nullptr);
    extExtension_->compatDirMapping_ = {{"/bak/p1", "/p1"}, {"/bak/p2", "/p2"}};
    unordered_map<string, struct ReportFileInfo> localFilesInfo;
    struct ReportFileInfo info1;
    info1.filePath = "/bak/p1/a.txt";
    localFilesInfo.emplace("/bak/p1/a.txt", info1);
    struct ReportFileInfo info2;
    info2.filePath = "/data/other/b.txt";
    localFilesInfo.emplace("/data/other/b.txt", info2);
    struct ReportFileInfo info3;
    info3.filePath = "/bak/p2/c.txt";
    localFilesInfo.emplace("/bak/p2/c.txt", info3);
    extExtension_->ApplyRestorePathMapping(localFilesInfo);
    EXPECT_EQ(localFilesInfo.size(), 3u);
    EXPECT_NE(localFilesInfo.find("/p1/a.txt"), localFilesInfo.end());
    EXPECT_EQ(localFilesInfo["/p1/a.txt"].restorePath, "/p1/a.txt");
    EXPECT_NE(localFilesInfo.find("/p2/c.txt"), localFilesInfo.end());
    EXPECT_EQ(localFilesInfo["/p2/c.txt"].restorePath, "/p2/c.txt");
    EXPECT_NE(localFilesInfo.find("/data/other/b.txt"), localFilesInfo.end());
    EXPECT_TRUE(localFilesInfo["/data/other/b.txt"].restorePath.empty());
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_ApplyRestorePathMapping_Test_0600";
}

/**
 * @tc.number: Ext_Extension_ApplyRestorePathMapping_Test_0700
 * @tc.name: Ext_Extension_ApplyRestorePathMapping_Test_0700
 * @tc.desc: 测试ApplyRestorePathMapping key冲突场景(两个物理路径映射到同一restorePath时保留先插入的条目)
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_ApplyRestorePathMapping_Test_0700, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_ApplyRestorePathMapping_Test_0700";
    ASSERT_TRUE(extExtension_ != nullptr);
    // 两个不同的 backupDir 映射到同一个 restoreDir, 制造 key 冲突
    extExtension_->compatDirMapping_ = {{"/bak/p1", "/p1"}, {"/bak_alias/p1", "/p1"}};
    unordered_map<string, struct ReportFileInfo> localFilesInfo;
    struct ReportFileInfo info1;
    info1.filePath = "/bak/p1/a.txt";
    localFilesInfo.emplace("/bak/p1/a.txt", info1);
    struct ReportFileInfo info2;
    info2.filePath = "/bak_alias/p1/a.txt";
    localFilesInfo.emplace("/bak_alias/p1/a.txt", info2);
    extExtension_->ApplyRestorePathMapping(localFilesInfo);
    // 两个映射均指向 /p1/a.txt, emplace 第二次冲突失败, 保留先插入的条目
    EXPECT_EQ(localFilesInfo.size(), 1u);
    EXPECT_NE(localFilesInfo.find("/p1/a.txt"), localFilesInfo.end());
    // 保留的是第一次 emplace 成功的条目, filePath 应为其中一个原始物理路径
    EXPECT_TRUE(localFilesInfo["/p1/a.txt"].filePath == "/bak/p1/a.txt" ||
                localFilesInfo["/p1/a.txt"].filePath == "/bak_alias/p1/a.txt");
    EXPECT_EQ(localFilesInfo["/p1/a.txt"].restorePath, "/p1/a.txt");
    EXPECT_EQ(localFilesInfo["/p1/a.txt"].restorePath, "/p1/a.txt");
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_ApplyRestorePathMapping_Test_0700";
}

/**
 * @tc.number: Ext_Extension_BuildCompatibleDirMapping_Test_0700
 * @tc.name: Ext_Extension_BuildCompatibleDirMapping_Test_0700
 * @tc.desc: 测试BuildCompatibleDirMapping dirMapping为空场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_BuildCompatibleDirMapping_Test_0700, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_BuildCompatibleDirMapping_Test_0700";
    ASSERT_TRUE(extExtension_ != nullptr);
    string_view sv1 = R"({"includes": ["/p1"]})";
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Return(string(sv1)));
    extExtension_->compatibleDirs_ = {"/p1"};
    auto mapping = extExtension_->BuildCompatibleDirMapping();
    EXPECT_TRUE(mapping.empty());
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_BuildCompatibleDirMapping_Test_0700";
}

/**
 * @tc.number: Ext_Extension_BuildCompatibleDirMapping_Test_0800
 * @tc.name: Ext_Extension_BuildCompatibleDirMapping_Test_0800
 * @tc.desc: 测试BuildCompatibleDirMapping includes为空场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_BuildCompatibleDirMapping_Test_0800, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_BuildCompatibleDirMapping_Test_0800";
    ASSERT_TRUE(extExtension_ != nullptr);
    string_view sv1 =
        R"({"compatibleDirMapping": [{"backupDir": "/bak/p1", "restoreDir": "/p1"}]})";
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Return(string(sv1)));
    extExtension_->compatibleDirs_ = {"/p1"};
    auto mapping = extExtension_->BuildCompatibleDirMapping();
    EXPECT_TRUE(mapping.empty());
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_BuildCompatibleDirMapping_Test_0800";
}

/**
 * @tc.number: Ext_Extension_BuildCompatibleDirMapping_Test_0900
 * @tc.name: Ext_Extension_BuildCompatibleDirMapping_Test_0900
 * @tc.desc: 测试BuildCompatibleDirMapping restoreDir在compatibleDirs_但不在includes中
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_BuildCompatibleDirMapping_Test_0900, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_BuildCompatibleDirMapping_Test_0900";
    ASSERT_TRUE(extExtension_ != nullptr);
    string_view sv1 =
        R"({"includes": ["/p2"],)"
        R"("compatibleDirMapping": [{"backupDir": "/bak/p1", "restoreDir": "/p1"}]})";
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Return(string(sv1)));
    extExtension_->compatibleDirs_ = {"/p1"};
    auto mapping = extExtension_->BuildCompatibleDirMapping();
    EXPECT_TRUE(mapping.empty());
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_BuildCompatibleDirMapping_Test_0900";
}

/**
 * @tc.number: Ext_Extension_BuildCompatibleDirMapping_Test_1000
 * @tc.name: Ext_Extension_BuildCompatibleDirMapping_Test_1000
 * @tc.desc: 测试BuildCompatibleDirMapping 验证去除前导'/'后的映射结果
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_BuildCompatibleDirMapping_Test_1000, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_BuildCompatibleDirMapping_Test_1000";
    ASSERT_TRUE(extExtension_ != nullptr);
    string_view sv1 =
        R"({"includes": ["/p1", "/p2"],)"
        R"("compatibleDirMapping": [{"backupDir": "/bak/p1", "restoreDir": "/p1"},)"
        R"( {"backupDir": "/bak/p2", "restoreDir": "/p2"}]})";
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Return(string(sv1)));
    extExtension_->compatibleDirs_ = {"/p1", "/p2"};
    auto mapping = extExtension_->BuildCompatibleDirMapping();
    EXPECT_EQ(mapping.size(), 2u);
    // 验证映射key/value已去除前导'/'
    EXPECT_NE(mapping.find("bak/p1"), mapping.end());
    EXPECT_EQ(mapping["bak/p1"], "p1");
    EXPECT_NE(mapping.find("bak/p2"), mapping.end());
    EXPECT_EQ(mapping["bak/p2"], "p2");
    // 验证原始带'/'的key不存在
    EXPECT_EQ(mapping.find("/bak/p1"), mapping.end());
    EXPECT_EQ(mapping.find("/bak/p2"), mapping.end());
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_BuildCompatibleDirMapping_Test_1000";
}

/**
 * @tc.number: Ext_Extension_BuildCompatibleDirMapping_Test_1100
 * @tc.name: Ext_Extension_BuildCompatibleDirMapping_Test_1100
 * @tc.desc: 测试BuildCompatibleDirMapping 无前导'/'的路径不受影响
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_BuildCompatibleDirMapping_Test_1100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_BuildCompatibleDirMapping_Test_1100";
    ASSERT_TRUE(extExtension_ != nullptr);
    string_view sv1 =
        R"({"includes": ["p1"],)"
        R"("compatibleDirMapping": [{"backupDir": "bak/p1", "restoreDir": "p1"}]})";
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Return(string(sv1)));
    extExtension_->compatibleDirs_ = {"p1"};
    auto mapping = extExtension_->BuildCompatibleDirMapping();
    EXPECT_EQ(mapping.size(), 1u);
    // 无前导'/'的路径应保持不变
    EXPECT_NE(mapping.find("bak/p1"), mapping.end());
    EXPECT_EQ(mapping["bak/p1"], "p1");
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_BuildCompatibleDirMapping_Test_1100";
}

/**
 * @tc.number: Ext_Extension_PreScan_NonClone_0100
 * @tc.name: Ext_Extension_PreScan_NonClone_0100
 * @tc.desc: 非数据克隆场景不启动预扫描，WaitForPreScanDone 立即返回空结果
 * @tc.size: SMALL
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScan_NonClone_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScan_NonClone_0100";
    ASSERT_TRUE(extExtension_ != nullptr);
    extExtension_->callerBundleName_ = "com.example.app";
    extExtension_->TryStartPreScan();
    PreScanResult preScan = extExtension_->WaitForPreScanDone();
    EXPECT_TRUE(preScan.scanRoots.empty());
    EXPECT_EQ(preScan.bigFileBytes, 0);
    EXPECT_EQ(preScan.smallFileBytes, 0);
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScan_NonClone_0100";
}

HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScan_Dirs_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScan_Dirs_0100";
    string_view json = R"({"includes":["data/el2/root_i"],"preBackupIncludes":["data/el2/root_p"],)"
        R"("optionDir":[{"sceneId":"s1","includes":["data/el2/scene_i"],)"
        R"("preBackupIncludes":["data/el2/scene_p"]},{"sceneId":"s2","preBackupIncludes":[]}]})";
    BJsonCachedEntity<BJsonEntityExtensionConfig> cachedEntity(json);
    auto config = cachedEntity.Structuralize();
    extExtension_->extension_->backupScene_ = "s1";
    std::vector<std::string> dirs;
    extExtension_->GetScanDirList(dirs, BConstants::PRE_BACKUP_INCLUDES, config);
    ASSERT_EQ(dirs.size(), 1U);
    EXPECT_EQ(dirs[0], "data/el2/scene_p");
    dirs.clear();
    extExtension_->GetScanDirList(dirs, BConstants::INCLUDES, config);
    ASSERT_EQ(dirs.size(), 1U);
    EXPECT_EQ(dirs[0], "data/el2/scene_i");

    extExtension_->extension_->backupScene_ = "s2";
    dirs.clear();
    extExtension_->GetScanDirList(dirs, BConstants::PRE_BACKUP_INCLUDES, config);
    EXPECT_TRUE(dirs.empty());

    extExtension_->extension_->backupScene_ = "missing";
    dirs.clear();
    extExtension_->GetScanDirList(dirs, BConstants::PRE_BACKUP_INCLUDES, config);
    ASSERT_EQ(dirs.size(), 1U);
    EXPECT_EQ(dirs[0], "data/el2/root_p");

    extExtension_->extension_->backupScene_ = "";
    dirs.clear();
    extExtension_->GetScanDirList(dirs, BConstants::PRE_BACKUP_INCLUDES, config);
    ASSERT_EQ(dirs.size(), 1U);
    EXPECT_EQ(dirs[0], "data/el2/root_p");
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScan_Dirs_0100";
}

HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScan_Resolve_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScan_Resolve_0100";
    extExtension_->callerBundleName_ = "com.example.app";
    EXPECT_TRUE(extExtension_->ResolvePreBackupIncludesScanRoots().empty());

    extExtension_->callerBundleName_ = BConstants::BUNDLE_DATA_CLONE;
    auto savedExtension = extExtension_->extension_;
    extExtension_->extension_ = nullptr;
    EXPECT_TRUE(extExtension_->ResolvePreBackupIncludesScanRoots().empty());
    extExtension_->extension_ = savedExtension;

    string_view json = R"({"includes":["/tmp"],"preBackupIncludes":["/tmp"]})";
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Return(string(json)));
    auto roots = extExtension_->ResolvePreBackupIncludesScanRoots();
    ASSERT_EQ(roots.size(), 1U);
    EXPECT_NE(roots[0].find("/tmp"), string::npos);

    string_view noMatch = R"({"includes":["/tmp"],"preBackupIncludes":["/data/b"]})";
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Return(string(noMatch)));
    EXPECT_TRUE(extExtension_->ResolvePreBackupIncludesScanRoots().empty());
    extExtension_->callerBundleName_ = BUNDLE_NAME;
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScan_Resolve_0100";
}

HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScan_State_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScan_State_0100";
    auto state = make_shared<PreScanState>();
    extExtension_->preScanState_ = state;
    EXPECT_FALSE(state->IsAborted());
    PreScanResult result;
    result.scanRoots = {"/data/a"};
    result.bigFileBytes = 10;
    result.smallFileBytes = 20;
    state->Finish(result);
    EXPECT_TRUE(state->IsDone());
    auto got = extExtension_->WaitForPreScanDone();
    ASSERT_EQ(got.scanRoots.size(), 1U);
    EXPECT_EQ(got.bigFileBytes, 10);
    EXPECT_EQ(got.smallFileBytes, 20);

    // 预扫描已完成时 Abort 仍要停止上报消费者（消费者生命周期短于会话），但已完成的成功结果保持不变
    extExtension_->AbortPreScan();
    EXPECT_FALSE(state->IsAborted());
    EXPECT_TRUE(extExtension_->preScanReportStop_.load());
    EXPECT_EQ(extExtension_->WaitForPreScanDone().scanRoots.size(), 1U);
    extExtension_->preScanState_ = nullptr;
    extExtension_->AbortPreScan();
    EXPECT_TRUE(extExtension_->WaitForPreScanDone().scanRoots.empty());
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScan_State_0100";
}

HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScan_Run_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScan_Run_0100";
    extExtension_->RunPreScan(nullptr, {});
    auto state = make_shared<PreScanState>();
    auto savedExtension = extExtension_->extension_;
    extExtension_->extension_ = nullptr;
    extExtension_->RunPreScan(state, {});
    EXPECT_TRUE(state->IsDone());
    extExtension_->extension_ = savedExtension;

    state = make_shared<PreScanState>();
    extExtension_->preScanState_ = state;
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Return("{}"));
    state->RequestAbort();
    extExtension_->RunPreScan(state, {"/not/exist"});
    EXPECT_TRUE(state->IsDone());
    EXPECT_TRUE(state->result.isAborted);
    EXPECT_TRUE(state->result.scanRoots.empty());

    state = make_shared<PreScanState>();
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Return("{}"));
    extExtension_->RunPreScan(state, {});
    EXPECT_TRUE(state->IsDone());
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScan_Run_0100";
}

HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScan_Start_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScan_Start_0100";
    auto savedExtension = extExtension_->extension_;
    extExtension_->SetCallerBundleName(BConstants::BUNDLE_DATA_CLONE);
    extExtension_->extension_ = nullptr;
    extExtension_->TryStartPreScan();
    EXPECT_TRUE(extExtension_->WaitForPreScanDone().scanRoots.empty());
    extExtension_->extension_ = savedExtension;

    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Return(R"({"includes":[],"preBackupIncludes":[]})"));
    extExtension_->TryStartPreScan();
    EXPECT_TRUE(extExtension_->WaitForPreScanDone().scanRoots.empty());
    extExtension_->SetCallerBundleName(BUNDLE_NAME);
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScan_Start_0100";
}

HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScan_Thread_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScan_Thread_0100";
    const string root = "/tmp/ext_prescan_ut_dir";
    rmdir(root.c_str());
    ASSERT_EQ(mkdir(root.c_str(), S_IRWXU), 0);
    string json = R"({"includes":["/tmp/ext_prescan_ut_dir"],)"
        R"("preBackupIncludes":["/tmp/ext_prescan_ut_dir"]})";
    extExtension_->SetCallerBundleName(BConstants::BUNDLE_DATA_CLONE);
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillRepeatedly(Return(json));
    // 本用例同时启动扫描线程与上报消费者，结束时等待消费者退出
    extExtension_->SetSupportWithoutTar(true);
    extExtension_->TryStartPreScan();
    auto result = extExtension_->WaitForPreScanDone();
    EXPECT_FALSE(result.scanRoots.empty());
    // 消费者不再随预扫描结束退出，模拟 AsyncDoBackup 停止消费者后再排空线程池
    extExtension_->StopPreScanReport();
    EXPECT_TRUE(DrainPool(extExtension_->doBackupPool_));
    extExtension_->SetCallerBundleName(BUNDLE_NAME);
    extExtension_->SetSupportWithoutTar(false);
    rmdir(root.c_str());
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScan_Thread_0100";
}

HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScanReport_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScanReport_0100";
    extExtension_->preScanState_ = nullptr;
    extExtension_->RunPreScanReportTask();
    auto state = make_shared<PreScanState>();
    state->Finish(PreScanResult {});
    extExtension_->preScanState_ = state;
    // 停止由阶段2主动通知：通知后消费者立即退出
    extExtension_->preScanReportStop_.store(true);
    extExtension_->RunPreScanReportTask();
    extExtension_->preScanReportStop_.store(false);
    EXPECT_EQ(extExtension_->preScanReportedFiles_.size(), 0U);

    std::vector<std::shared_ptr<IFileInfo>> emptyFiles;
    extExtension_->ReportPreScanBatch(emptyFiles);
    EXPECT_TRUE(emptyFiles.empty());

    struct stat sta = {};
    auto fileInfo = make_shared<FileInfo>("f", "/tmp/f", sta, true);
    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce([](const char *, int) {
        errno = EACCES;
        return -1;
    });
    int fdNum = 0;
    extExtension_->ReportPreScanFile(fileInfo, fdNum);
    EXPECT_EQ(extExtension_->preScanReportedFiles_.size(), 0U);
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScanReport_0100";
}

HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScanState_ToString_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScanState_ToString_0100";
    auto state = make_shared<PreScanState>();
    EXPECT_FALSE(state->IsDone());
    EXPECT_FALSE(state->IsAborted());
    EXPECT_TRUE(state->RequestAbort());
    EXPECT_TRUE(state->IsAborted());

    PreScanResult result = PreScanResult::Success({"/data/a"}, 10, 20);
    EXPECT_FALSE(result.ToString().empty());
    state = make_shared<PreScanState>();
    state->Finish(result);
    EXPECT_TRUE(state->IsDone());
    EXPECT_FALSE(state->ToString().empty());
    EXPECT_FALSE(state->RequestAbort());
    auto got = state->WaitResult();
    ASSERT_EQ(got.scanRoots.size(), 1U);
    EXPECT_EQ(got.bigFileBytes, 10);
    EXPECT_EQ(got.smallFileBytes, 20);
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScanState_ToString_0100";
}

HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScan_ResolveFilter_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScan_ResolveFilter_0100";
    extExtension_->callerBundleName_ = BConstants::BUNDLE_DATA_CLONE;

    string_view c1Miss = R"({"includes":["/tmp/a"],"preBackupIncludes":["/tmp/b"]})";
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Return(string(c1Miss)));
    EXPECT_TRUE(extExtension_->ResolvePreBackupIncludesScanRoots().empty());

    string_view c2Overlap = R"({"includes":["/tmp"],"preBackupIncludes":["/tmp"],)"
        R"("compatibleDirMapping":[{"backupDir":"/tmp/sub","restoreDir":"/tmp/restore"}]})";
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Return(string(c2Overlap)));
    EXPECT_TRUE(extExtension_->ResolvePreBackupIncludesScanRoots().empty());

    string_view c2RestoreOverlap = R"({"includes":["/tmp"],"preBackupIncludes":["/tmp"],)"
        R"("compatibleDirMapping":[{"backupDir":"/tmp/sub","restoreDir":"/tmp"}]})";
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Return(string(c2RestoreOverlap)));
    EXPECT_TRUE(extExtension_->ResolvePreBackupIncludesScanRoots().empty());

    extExtension_->callerBundleName_ = BUNDLE_NAME;
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScan_ResolveFilter_0100";
}

HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScan_AppendEmpty_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScan_AppendEmpty_0100";
    std::vector<std::shared_ptr<IFileInfo>> allFiles;
    extExtension_->preScanReportedFiles_.clear();
    EXPECT_EQ(extExtension_->AppendPreScanReportedFiles(allFiles, false), 0);
    EXPECT_TRUE(allFiles.empty());
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScan_AppendEmpty_0100";
}

HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScanReport_FileError_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScanReport_FileError_0100";
    struct stat sta = {};
    auto file = make_shared<FileInfo>("f", "/tmp/f", sta, true);
    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce(Return(1));
    EXPECT_CALL(*serviceMock_, AppFileReady(_, _, _)).WillOnce(Return(-1));
    int fdNum = 0;
    extExtension_->ReportPreScanFile(file, fdNum);
    EXPECT_EQ(extExtension_->preScanReportedFiles_.size(), 1U);
    EXPECT_NE(extExtension_->preScanReportError_.load(), 0);
    extExtension_->preScanReportedFiles_.clear();
    extExtension_->preScanReportError_.store(0);

    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce(Return(1));
    EXPECT_CALL(*serviceMock_, AppFileReady(_, _, _)).WillOnce(Return(ERR_NO_PERMISSION));
    extExtension_->ReportPreScanFile(file, fdNum);
    EXPECT_EQ(extExtension_->preScanReportedFiles_.size(), 0U);
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScanReport_FileError_0100";
}

HWTEST_F(ExtExtensionNewTest, Ext_Extension_FlushBackupBatch_Ret_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_FlushBackupBatch_Ret_0100";
    struct stat sta = {};
    auto file = make_shared<FileInfo>("f", "/tmp/f", sta, true);
    std::vector<std::shared_ptr<IFileInfo>> allFiles;
    std::vector<std::shared_ptr<IFileInfo>> tmpFiles = {file};
    int ret = static_cast<int>(BError::Codes::EXT_REPORT_FILE_READY_FAIL);
    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce(Return(1));
    extExtension_->FlushBackupBatch(true, allFiles, tmpFiles, ret);
    EXPECT_EQ(ret, static_cast<int>(BError::Codes::EXT_REPORT_FILE_READY_FAIL));
    EXPECT_TRUE(tmpFiles.empty());
    ASSERT_EQ(allFiles.size(), 1U);
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_FlushBackupBatch_Ret_0100";
}

HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScan_RunSuccess_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScan_RunSuccess_0100";
    const string root = "/tmp/ext_prescan_run_dir";
    rmdir(root.c_str());
    ASSERT_EQ(mkdir(root.c_str(), S_IRWXU), 0);
    auto state = make_shared<PreScanState>();
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Return("{}"));
    extExtension_->SetSupportWithoutTar(true);
    extExtension_->RunPreScan(state, {root});
    EXPECT_TRUE(state->IsDone());
    ASSERT_EQ(state->result.scanRoots.size(), 1U);
    EXPECT_NE(state->result.scanRoots[0].find("ext_prescan_run_dir"), string::npos);
    extExtension_->SetSupportWithoutTar(false);
    rmdir(root.c_str());

    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScan_RunSuccess_0100";
}

HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScan_ConfigError_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScan_ConfigError_0100";
    auto state = make_shared<PreScanState>();
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Throw(BError(BError::Codes::EXT_INVAL_ARG)));
    extExtension_->RunPreScan(state, {"/tmp"});
    EXPECT_TRUE(state->IsDone());
    EXPECT_TRUE(state->result.isFailed);

    extExtension_->SetCallerBundleName(BConstants::BUNDLE_DATA_CLONE);
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Throw(BError(BError::Codes::EXT_INVAL_ARG)));
    extExtension_->TryStartPreScan();
    auto fallback = extExtension_->WaitForPreScanDone();
    EXPECT_TRUE(fallback.scanRoots.empty());
    EXPECT_FALSE(fallback.isFailed);
    extExtension_->SetCallerBundleName(BUNDLE_NAME);
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScan_ConfigError_0100";
}

HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScanReport_Normal_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScanReport_Normal_0100";
    struct stat sta = {};
    auto file = make_shared<FileInfo>("f", "/tmp/f", sta, true);
    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce(Return(1));
    EXPECT_CALL(*serviceMock_, AppFileReady(_, _, _)).WillOnce(Return(0));
    int fdNum = 0;
    extExtension_->ReportPreScanFile(file, fdNum);
    ASSERT_EQ(extExtension_->preScanReportedFiles_.size(), 1U);
    extExtension_->preScanReportedFiles_.clear();

    std::vector<std::shared_ptr<IFileInfo>> files = {file};
    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce(Return(1));
    extExtension_->ReportPreScanBatch(files);
    EXPECT_TRUE(files.empty());
    EXPECT_EQ(extExtension_->preScanReportedFiles_.size(), 1U);
    extExtension_->preScanReportedFiles_.clear();
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScanReport_Normal_0100";
}

HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScanReport_Task_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScanReport_Task_0100";
    struct stat sta = {};
    // 收到阶段2停止通知：消费者立即退出，队列残留交由原上报线程处理
    auto doneState = make_shared<PreScanState>();
    doneState->Finish(PreScanResult {});
    extExtension_->preScanState_ = doneState;
    ScanFileSingleton::GetInstance().pendingFileQueue_.push(make_shared<FileInfo>("f", "/tmp/f", sta, true));
    extExtension_->preScanReportStop_.store(true);
    extExtension_->RunPreScanReportTask();
    extExtension_->preScanReportStop_.store(false);
    EXPECT_EQ(extExtension_->preScanReportedFiles_.size(), 0U);
    ScanFileSingleton::GetInstance().ResetQueueState();

    // 预扫描进行中：消费并上报队列文件，上报完成时置停止标志退出
    auto runningState = make_shared<PreScanState>();
    extExtension_->preScanState_ = runningState;
    ScanFileSingleton::GetInstance().pendingFileQueue_.push(make_shared<FileInfo>("f2", "/tmp/f2", sta, true));
    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce(Return(1));
    EXPECT_CALL(*serviceMock_, AppFileReady(_, _, _)).WillOnce(testing::DoAll(
        testing::InvokeWithoutArgs([this]() { extExtension_->preScanReportStop_.store(true); }),
        testing::Return(0)));
    extExtension_->RunPreScanReportTask();
    EXPECT_EQ(extExtension_->preScanReportedFiles_.size(), 1U);
    extExtension_->preScanReportedFiles_.clear();
    ScanFileSingleton::GetInstance().ResetQueueState();

    // 免 tar 批量上报：达到批量后上报，并在上报时置停止标志退出
    extExtension_->SetSupportWithoutTar(true);
    extExtension_->SetBatchSize(1);
    extExtension_->preScanReportStop_.store(false);
    auto batchState = make_shared<PreScanState>();
    extExtension_->preScanState_ = batchState;
    ScanFileSingleton::GetInstance().pendingFileQueue_.push(make_shared<FileInfo>("f3", "/tmp/f3", sta, true));
    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce(testing::DoAll(
        testing::InvokeWithoutArgs([this]() { extExtension_->preScanReportStop_.store(true); }),
        testing::Return(1)));
    extExtension_->RunPreScanReportTask();
    EXPECT_EQ(extExtension_->preScanReportedFiles_.size(), 1U);
    extExtension_->SetSupportWithoutTar(false);
    extExtension_->SetBatchSize(0);
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScanReport_Task_0100";
}


HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScan_Exception_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScan_Exception_0100";
    auto state = make_shared<PreScanState>();
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Throw(BError(BError::Codes::EXT_INVAL_ARG)));
    extExtension_->RunPreScan(state, {"/tmp"});
    EXPECT_TRUE(state->IsDone());
    EXPECT_TRUE(state->result.isFailed);

    state = make_shared<PreScanState>();
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Throw(std::runtime_error("boom")));
    extExtension_->RunPreScan(state, {"/tmp"});
    EXPECT_TRUE(state->IsDone());
    EXPECT_TRUE(state->result.isFailed);

    extExtension_->SetCallerBundleName(BConstants::BUNDLE_DATA_CLONE);
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Throw(BError(BError::Codes::EXT_INVAL_ARG)));
    extExtension_->TryStartPreScan();
    EXPECT_TRUE(extExtension_->WaitForPreScanDone().scanRoots.empty());

    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillOnce(Throw(std::runtime_error("boom")));
    extExtension_->TryStartPreScan();
    EXPECT_TRUE(extExtension_->WaitForPreScanDone().scanRoots.empty());
    extExtension_->SetCallerBundleName(BUNDLE_NAME);
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScan_Exception_0100";
}

HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScan_Wait_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScan_Wait_0100";
    auto state = make_shared<PreScanState>();
    extExtension_->preScanState_ = state;
    PreScanResult got;
    std::thread waiter([&got]() { got = extExtension_->WaitForPreScanDone(); });
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    PreScanResult result;
    result.scanRoots = {"/wait"};
    state->Finish(result);
    waiter.join();
    ASSERT_EQ(got.scanRoots.size(), 1U);
    EXPECT_EQ(got.scanRoots[0], "/wait");
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScan_Wait_0100";
}

HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScanReport_Wait_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScanReport_Wait_0100";
    auto state = make_shared<PreScanState>();
    extExtension_->preScanState_ = state;
    std::thread reportThread([this]() { extExtension_->RunPreScanReportTask(); });
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    state->Finish(PreScanResult {});
    // 消费者不再随预扫描结束退出，需要阶段2停止通知
    extExtension_->preScanReportStop_.store(true);
    ScanFileSingleton::GetInstance().WakeWaiters();
    reportThread.join();
    extExtension_->preScanReportStop_.store(false);
    EXPECT_EQ(extExtension_->preScanReportedFiles_.size(), 0U);

    ScanFileSingleton::GetInstance().pendingFileQueue_.push(nullptr);
    state->Finish(PreScanResult {});
    extExtension_->preScanReportStop_.store(true);
    extExtension_->RunPreScanReportTask();
    extExtension_->preScanReportStop_.store(false);
    EXPECT_EQ(extExtension_->preScanReportedFiles_.size(), 0U);
    ScanFileSingleton::GetInstance().ResetQueueState();
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScanReport_Wait_0100";
}

HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScanReport_Flush_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScanReport_Flush_0100";
    struct stat sta = {};
    auto state = make_shared<PreScanState>();
    extExtension_->preScanState_ = state;
    ScanFileSingleton::GetInstance().pendingFileQueue_.push(make_shared<FileInfo>("f", "/tmp/f", sta, true));
    extExtension_->SetSupportWithoutTar(true);
    extExtension_->SetBatchSize(10);
    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce(Return(1));
    std::thread stopper([this]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        extExtension_->preScanReportStop_.store(true);
    });
    // 已从队列取出但未达批量的文件在消费者退出时 flush 上报
    extExtension_->RunPreScanReportTask();
    stopper.join();
    EXPECT_EQ(extExtension_->preScanReportedFiles_.size(), 1U);
    extExtension_->SetSupportWithoutTar(false);
    extExtension_->SetBatchSize(0);
    extExtension_->preScanReportedFiles_.clear();
    ScanFileSingleton::GetInstance().ResetQueueState();
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScanReport_Flush_0100";
}

HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScanReport_BatchError_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScanReport_BatchError_0100";
    struct stat sta = {};
    auto file = make_shared<FileInfo>("f", "/tmp/f", sta, true);
    std::vector<std::shared_ptr<IFileInfo>> files = {file};
    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce(Return(1));
    auto proxy = ServiceClient::serviceProxy_;
    ServiceClient::serviceProxy_ = nullptr;
    extExtension_->ReportPreScanBatch(files);
    ServiceClient::serviceProxy_ = proxy;
    EXPECT_TRUE(files.empty());
    EXPECT_EQ(extExtension_->preScanReportedFiles_.size(), 1U);
    EXPECT_NE(extExtension_->preScanReportError_.load(), 0);
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScanReport_BatchError_0100";
}


HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScanReport_Async_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScanReport_Async_0100";
    auto state = make_shared<PreScanState>();
    extExtension_->preScanState_ = state;
    struct stat sta = {};
    sta.st_size = 1;
    ScanFileSingleton::GetInstance().AddBigFile("/tmp/ext_prescan_async_file", sta, false);
    extExtension_->SchedulePreScanReport();
    bool reported = false;
    for (int i = 0; i < 200; i++) {
        if (extExtension_->preScanReportedFiles_.size() > 0) {
            reported = true;
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    EXPECT_TRUE(reported);
    state->Finish(PreScanResult {});
    // 消费者不再随预扫描结束退出，模拟 AsyncDoBackup 停止消费者后再排空线程池
    extExtension_->StopPreScanReport();
    EXPECT_TRUE(DrainPool(extExtension_->doBackupPool_));
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScanReport_Async_0100";
}


HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScan_AbortWait_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScan_AbortWait_0100";
    auto state = make_shared<PreScanState>();
    extExtension_->preScanState_ = state;
    PreScanResult got;
    std::thread waiter([&got]() { got = extExtension_->WaitForPreScanDone(); });
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    extExtension_->AbortPreScan();
    waiter.join();
    EXPECT_TRUE(got.isAborted);
    EXPECT_TRUE(got.scanRoots.empty());
    state->Finish(PreScanResult {});
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScan_AbortWait_0100";
}

HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScan_AbortReturn_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScan_AbortReturn_0100";
    auto state = make_shared<PreScanState>();
    state->RequestAbort();
    extExtension_->preScanState_ = state;
    auto got = extExtension_->WaitForPreScanDone();
    EXPECT_TRUE(got.isAborted);
    EXPECT_TRUE(got.scanRoots.empty());
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScan_AbortReturn_0100";
}

/**
 * @tc.number: Ext_Extension_PreScan_ScanAllDirsPrune_0100
 * @tc.name: Ext_Extension_PreScan_ScanAllDirsPrune_0100
 * @tc.desc: includes 同时包含父目录与子目录时，阶段2跳过预扫描成功的子目录子树，字节数并入总量
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScan_ScanAllDirsPrune_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScan_ScanAllDirsPrune_0100";
    const string parent = "/tmp/ext_prescan_prune/parent";
    const string child = parent + "/child";
    rmdir("/tmp/ext_prescan_prune");
    ASSERT_EQ(mkdir("/tmp/ext_prescan_prune", S_IRWXU), 0);
    ASSERT_EQ(mkdir(parent.c_str(), S_IRWXU), 0);
    ASSERT_EQ(mkdir(child.c_str(), S_IRWXU), 0);
    std::ofstream(child + "/file.txt") << "data";
    string config = R"({"includes":["/tmp/ext_prescan_prune/parent",)"
        R"("/tmp/ext_prescan_prune/parent/child"]})";
    BJsonCachedEntity<BJsonEntityExtensionConfig> cachedEntity(config);
    auto cache = cachedEntity.Structuralize();
    PreScanResult preScan = PreScanResult::Success({"/tmp/ext_prescan_prune/parent/child/"}, 123, 0);
    int64_t totalSize = 0;
    EXPECT_EQ(extExtension_->ScanAllDirs(cache, totalSize, preScan), 0);
    EXPECT_EQ(totalSize, 123);
    EXPECT_TRUE(ScanFileSingleton::GetInstance().smallFiles_.empty());
    unlink((child + "/file.txt").c_str());
    rmdir(child.c_str());
    rmdir(parent.c_str());
    rmdir("/tmp/ext_prescan_prune");
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScan_ScanAllDirsPrune_0100";
}

/**
 * @tc.number: Ext_Extension_WaitForPreviousSession_0100
 * @tc.name: Ext_Extension_WaitForPreviousSession_0100
 * @tc.desc: 会话串行化：无前序会话立即返回；会话未结束时等待，Finish 后放行
 * @tc.size: SMALL
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_WaitForPreviousSession_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_WaitForPreviousSession_0100";
    auto first = std::async(std::launch::async, [this]() { extExtension_->WaitForPreviousSession(); });
    EXPECT_EQ(first.wait_for(std::chrono::seconds(2)), std::future_status::ready);
    first.get();
    auto second = std::async(std::launch::async, [this]() { extExtension_->WaitForPreviousSession(); });
    EXPECT_EQ(second.wait_for(std::chrono::milliseconds(100)), std::future_status::timeout);
    extExtension_->FinishBackupSession();
    EXPECT_EQ(second.wait_for(std::chrono::seconds(2)), std::future_status::ready);
    second.get();
    extExtension_->FinishBackupSession();
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_WaitForPreviousSession_0100";
}

/**
 * @tc.number: Ext_Extension_PreScan_MediaLibrary_0100
 * @tc.name: Ext_Extension_PreScan_MediaLibrary_0100
 * @tc.desc: 媒体库（BUNDLE_MEDIAL_DATA）数据克隆场景启用预扫描，不因特权 bundle 跳过
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_PreScan_MediaLibrary_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_PreScan_MediaLibrary_0100";
    const string root = "/tmp/ext_prescan_media_dir";
    rmdir(root.c_str());
    ASSERT_EQ(mkdir(root.c_str(), S_IRWXU), 0);
    string json = R"({"includes":["/tmp/ext_prescan_media_dir"],)"
        R"("preBackupIncludes":["/tmp/ext_prescan_media_dir"]})";
    const string savedBundle = extExtension_->bundleName_;
    extExtension_->bundleName_ = BConstants::BUNDLE_MEDIAL_DATA;
    extExtension_->SetCallerBundleName(BConstants::BUNDLE_DATA_CLONE);
    ASSERT_TRUE(BConstants::CheckBundlePermissions(extExtension_->bundleName_));
    EXPECT_CALL(*extBackupMock_, GetUsrConfig()).WillRepeatedly(Return(json));
    extExtension_->SetSupportWithoutTar(true);
    extExtension_->TryStartPreScan();
    auto result = extExtension_->WaitForPreScanDone();
    EXPECT_FALSE(result.scanRoots.empty());
    // 消费者不再随预扫描结束退出，模拟 AsyncDoBackup 停止消费者后再排空线程池
    extExtension_->StopPreScanReport();
    EXPECT_TRUE(DrainPool(extExtension_->doBackupPool_));
    extExtension_->bundleName_ = savedBundle;
    extExtension_->SetCallerBundleName(BUNDLE_NAME);
    extExtension_->SetSupportWithoutTar(false);
    rmdir(root.c_str());
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_PreScan_MediaLibrary_0100";
}

/**
 * @tc.number: Ext_Extension_SkipErrno_Test_0100
 * @tc.name: Ext_Extension_SkipErrno_Test_0100
 * @tc.desc: 测试加载后下发的错误码命中跳过，未下发的错误码正常上报
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_SkipErrno_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_SkipErrno_Test_0100";
    ASSERT_TRUE(extExtension_ != nullptr);
    ExtRuntimeConfig::GetInstance().LoadSkipErrno({ENOENT});

    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce([](const char*, int) -> int {
        errno = ENOENT;
        return -1;
    });
    EXPECT_EQ(extExtension_->ReportNormalAppFileReady("skip_test", "/tmp", false),
        ENOENT);

    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce([](const char*, int) -> int {
        errno = EIO;
        return -1;
    });
    EXPECT_CALL(*serviceMock_, AppFileReadyWithoutFd(_, EIO)).WillOnce(Return(0));
    EXPECT_EQ(extExtension_->ReportNormalAppFileReady("noskip_test", "/tmp", false), 0);
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_SkipErrno_Test_0100";
}

/**
 * @tc.number: Ext_Extension_SkipErrno_Test_0200
 * @tc.name: Ext_Extension_SkipErrno_Test_0200
 * @tc.desc: 测试重新加载时集合整体替换，无权限错误码始终跳过
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Extension_SkipErrno_Test_0200, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Extension_SkipErrno_Test_0200";
    ASSERT_TRUE(extExtension_ != nullptr);

    ExtRuntimeConfig::GetInstance().LoadSkipErrno({ENOENT});
    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce([](const char*, int) -> int {
        errno = ENOENT;
        return -1;
    });
    EXPECT_EQ(extExtension_->ReportNormalAppFileReady("skip_test", "/tmp", false),
        ENOENT);

    ExtRuntimeConfig::GetInstance().LoadSkipErrno({});
    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce([](const char*, int) -> int {
        errno = ENOENT;
        return -1;
    });
    EXPECT_CALL(*serviceMock_, AppFileReadyWithoutFd(_, ENOENT)).WillOnce(Return(0));
    EXPECT_EQ(extExtension_->ReportNormalAppFileReady("skip_test", "/tmp", false), 0);

    EXPECT_CALL(*funcMock_, open(_, _)).WillOnce([](const char*, int) -> int {
        errno = ERR_NO_PERMISSION;
        return -1;
    });
    EXPECT_EQ(extExtension_->ReportNormalAppFileReady("noperm_test", "/tmp", false), ERR_NO_PERMISSION);
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Extension_SkipErrno_Test_0200";
}

/**
 * @tc.number: SUB_Ext_Runtime_Config_0100
 * @tc.name: Ext_Runtime_Config_0100
 * @tc.desc: 测试错误码列表的加载、整体替换与清空
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Runtime_Config_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Runtime_Config_0100";
    ExtRuntimeConfig &config = ExtRuntimeConfig::GetInstance();
    config.ClearSkipErrno();
    config.LoadSkipErrno({ENOENT, EIO});
    EXPECT_TRUE(config.IsSkipErrno(ENOENT));
    EXPECT_TRUE(config.IsSkipErrno(EIO));
    // EACCES 取值 13，属于默认跳过项，此处用其他错误码验证未配置项不跳过
    EXPECT_FALSE(config.IsSkipErrno(ENOTDIR));
    EXPECT_EQ(config.GetSkipErrno().size(), 2);

    config.LoadSkipErrno({EIO});
    EXPECT_FALSE(config.IsSkipErrno(ENOENT));
    EXPECT_TRUE(config.IsSkipErrno(EIO));

    config.ClearSkipErrno();
    EXPECT_FALSE(config.IsSkipErrno(EIO));
    EXPECT_TRUE(config.GetSkipErrno().empty());
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Runtime_Config_0100";
}

/**
 * @tc.number: SUB_Ext_Runtime_Config_0200
 * @tc.name: Ext_Runtime_Config_0200
 * @tc.desc: 测试无权限错误码始终跳过，且不受列表内容影响
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Runtime_Config_0200, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Runtime_Config_0200";
    ExtRuntimeConfig &config = ExtRuntimeConfig::GetInstance();
    config.ClearSkipErrno();
    EXPECT_TRUE(config.IsSkipErrno(ERR_NO_PERMISSION));
    EXPECT_FALSE(config.IsSkipErrno(ENOENT));

    config.LoadSkipErrno({});
    EXPECT_TRUE(config.IsSkipErrno(ERR_NO_PERMISSION));
    EXPECT_TRUE(config.GetSkipErrno().empty());

    config.ClearSkipErrno();
    EXPECT_TRUE(config.IsSkipErrno(ERR_NO_PERMISSION));
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Runtime_Config_0200";
}

/**
 * @tc.number: SUB_Ext_Runtime_Config_0300
 * @tc.name: Ext_Runtime_Config_0300
 * @tc.desc: 测试从 Want 解析需跳过的错误码，未下发参数时按空列表处理
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Runtime_Config_0300, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Runtime_Config_0300";
    ExtRuntimeConfig &config = ExtRuntimeConfig::GetInstance();
    config.ClearSkipErrno();

    AAFwk::Want want;
    std::vector<int> errnoList {ENOENT, EIO};
    want.SetParam(BConstants::EXTENSION_SKIP_ERRNO_PARA, errnoList);
    config.InitFromWant(want);
    EXPECT_TRUE(config.IsSkipErrno(ENOENT));
    EXPECT_TRUE(config.IsSkipErrno(EIO));
    EXPECT_EQ(config.GetSkipErrno().size(), errnoList.size());

    AAFwk::Want emptyWant;
    config.InitFromWant(emptyWant);
    EXPECT_TRUE(config.GetSkipErrno().empty());
    EXPECT_FALSE(config.IsSkipErrno(ENOENT));
    EXPECT_TRUE(config.IsSkipErrno(ERR_NO_PERMISSION));
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Runtime_Config_0300";
}

/**
 * @tc.number: SUB_Ext_Report_Backup_File_Skip_0100
 * @tc.name: Ext_Report_Backup_File_Skip_0100
 * @tc.desc: 命中跳过策略的文件不进入备份清单，避免写入 manage.json 后恢复侧找不到文件
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(ExtExtensionNewTest, Ext_Report_Backup_File_Skip_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-begin Ext_Report_Backup_File_Skip_0100";
    ASSERT_TRUE(extExtension_ != nullptr);
    ExtRuntimeConfig::GetInstance().LoadSkipErrno({ENOENT});

    struct stat sta {};
    auto fileInfo = make_shared<FileInfo>("skip_file", "/tmp/skip_file", sta, false);
    EXPECT_CALL(*funcMock_, open(_, _)).WillRepeatedly([](const char *, int) -> int {
        errno = ENOENT;
        return -1;
    });

    int fdNum = 0;
    vector<shared_ptr<IFileInfo>> allFiles;
    vector<shared_ptr<IFileInfo>> tmpFiles;
    int ret = extExtension_->ReportBackupFile(fileInfo, false, fdNum, allFiles, tmpFiles);

    // 跳过不算失败
    EXPECT_EQ(ret, ERR_OK);
    // 不进入备份清单，与写入 manage.json 走同一分支
    EXPECT_TRUE(allFiles.empty());
    GTEST_LOG_(INFO) << "ExtExtensionNewTest-end Ext_Report_Backup_File_Skip_0100";
}

}
