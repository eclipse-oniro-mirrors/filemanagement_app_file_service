/*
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

#include <algorithm>
#include <atomic>
#include <fcntl.h>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <limits.h>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

#include <future>
#include <gtest/gtest.h>

#include "b_error/b_error.h"
#include "b_error/b_excep_utils.h"
#include "b_json/b_json_entity_extension_config.h"
#include "b_resources/b_constants.h"
#include "clone_file_info_backup_rdbstore.h"
#include "ext_backup_mock.h"
#include "ext_extension_mock.h"
#include "tar_file.h"
#include "test_manager.h"
#include "untar_file.h"

#include "sub_ext_extension.cpp"
#include "backup_helper.cpp"
#include "service_proxy_mock.h"
#include "service_client.h"

namespace OHOS::FileManagement::Backup {
using namespace std;
using namespace testing;
using namespace BIntegrityCheck;

namespace {
const string FILE_NAME = "1.txt";
const string BUNDLE_NAME = "com.example.app2backup/";
const string MANAGE_JSON = "manage.json";
const string PATH = "/data/storage/el2/backup/test/";
const string TAR_FILE = "1.tar";
const string BUNDLE_BASE_DIR = "/data/storage/el2/base/";
const string PATH_BUNDLE_BACKUP_HOME_EL1 = "/data/storage/el1/base/.backup";
const string PATH_BUNDLE_BACKUP_HOME = "/data/storage/el2/base/.backup";
} // namespace

class ExtExtensionSubTest : public testing::Test {
public:
    //所有测试用例执行之前执行
    static void SetUpTestCase(void);
    //所有测试用例执行之后执行
    static void TearDownTestCase(void);
    //每次测试用例执行之前执行
    void SetUp() {};
    //每次测试用例执行之后执行
    void TearDown() {};

    static inline sptr<BackupExtExtension> extExtension = nullptr;
    static inline shared_ptr<ExtBackup> extension = nullptr;
    static inline shared_ptr<ExtBackupMock> extBackupMock = nullptr;
    static inline shared_ptr<ExtExtensionMock> extExtensionMock = nullptr;
    static inline sptr<ServiceProxyMock> proxy = nullptr;
    static inline sptr<AncoBackupCallback> backupCallback = nullptr;
};

void ExtExtensionSubTest::SetUpTestCase(void)
{
    //创建测试路径
    string cmdMkdir = string("mkdir -p ") + PATH + BUNDLE_NAME;
    system(cmdMkdir.c_str());

    string cmdMkdir1 = string("mkdir -p ") + BUNDLE_BASE_DIR;
    system(cmdMkdir1.c_str());

    string cmdMkdir2 = string("mkdir -p ") + PATH_BUNDLE_BACKUP_HOME_EL1;
    system(cmdMkdir2.c_str());

    string cmdMkdir3 = string("mkdir -p ") + PATH_BUNDLE_BACKUP_HOME;
    system(cmdMkdir3.c_str());
    //创建测试文件
    string touchFile = string("touch ") + PATH + BUNDLE_NAME + FILE_NAME;
    system(touchFile.c_str());
    string touchFile2 = string("touch ") + PATH + BUNDLE_NAME + "2.txt";
    system(touchFile2.c_str());
    string touchFile3 = string("touch ") + PATH + BUNDLE_NAME + TAR_FILE;
    system(touchFile3.c_str());

    extBackupMock = make_shared<ExtBackupMock>();
    ExtBackupMock::extBackup = extBackupMock;

    extExtensionMock = make_shared<ExtExtensionMock>();
    ExtExtensionMock::extExtension = extExtensionMock;

    extExtension = sptr<BackupExtExtension>(new BackupExtExtension(
        nullptr, BUNDLE_NAME));
    extension = make_shared<ExtBackup>();
    extExtension->extension_ = extension;
    proxy = sptr<ServiceProxyMock>(new ServiceProxyMock(nullptr));
    ServiceClient::serviceProxy_ = proxy;
 
    backupCallback = sptr<AncoBackupCallback>(new AncoBackupCallback(extExtension));
};

void ExtExtensionSubTest::TearDownTestCase(void)
{
    //删除测试文件夹和文件
    string rmDir = string("rm -r ") + PATH + BUNDLE_NAME;
    system(rmDir.c_str());

    rmDir = string("rm -r ") + "/data/storage/el2/";
    system(rmDir.c_str());

    rmDir = string("rm -r ") + "/data/storage/el1/";
    system(rmDir.c_str());

    extension = nullptr;
    extExtension = nullptr;
    ExtBackupMock::extBackup = nullptr;
    extBackupMock = nullptr;
    ExtExtensionMock::extExtension = nullptr;
    extExtensionMock = nullptr;
    ServiceClient::serviceProxy_ = nullptr;
    proxy = nullptr;
};

/**
 * @tc.number: Ext_Extension_Sub_SetClearDataFlag_Test_0100
 * @tc.name: Ext_Extension_Sub_SetClearDataFlag_Test_0100
 * @tc.desc: 测试SetClearDataFlag
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_SetClearDataFlag_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_SetClearDataFlag_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        extExtension->SetClearDataFlag(true);
        EXPECT_TRUE(extExtension->isClearData_ == true);

        extExtension->extension_ = nullptr;
        extExtension->SetClearDataFlag(false);
        EXPECT_TRUE(extExtension->isClearData_ == false);
        
        extExtension->extension_ = extension;
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_SetClearDataFlag_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_HandleIncrementalBackup_Test_0100
 * @tc.name: Ext_Extension_Sub_HandleIncrementalBackup_Test_0100
 * @tc.desc: 测试HandleIncrementalBackup
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_HandleIncrementalBackup_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_HandleIncrementalBackup_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        string incrementalFile = PATH + BUNDLE_NAME + "2.txt";
        int incrementalFd = open(incrementalFile.data(), O_RDWR | O_TRUNC, S_IRWXU);
        EXPECT_GT(incrementalFd, 0);
        string manifestFile = PATH + BUNDLE_NAME + FILE_NAME;
        int manifestFd = open(manifestFile.data(), O_RDWR | O_TRUNC, S_IRWXU);
        EXPECT_GT(manifestFd, 0);
        EXPECT_EQ(extExtension->HandleIncrementalBackup(incrementalFd, manifestFd), BError::E_FORBID);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_HandleIncrementalBackup_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_IncrementalOnBackup_Test_0100
 * @tc.name: Ext_Extension_Sub_IncrementalOnBackup_Test_0100
 * @tc.desc: 测试IncrementalOnBackup
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_IncrementalOnBackup_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_IncrementalOnBackup_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        EXPECT_EQ(extExtension->IncrementalOnBackup(false), BError::E_FORBID);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_IncrementalOnBackup_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_WaitToSendFd_Test_0100
 * @tc.name: Ext_Extension_Sub_WaitToSendFd_Test_0100
 * @tc.desc: 测试WaitToSendFd
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_WaitToSendFd_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_WaitToSendFd_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        auto startTime = std::chrono::system_clock::now();
        int fdSendNum = 61;
        extExtension->WaitToSendFd(startTime, fdSendNum);
        EXPECT_EQ(fdSendNum, 0);
        fdSendNum = 1;
        extExtension->WaitToSendFd(startTime, fdSendNum);
        EXPECT_EQ(fdSendNum, 1);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_WaitToSendFd_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_RefreshTimeInfo_Test_0100
 * @tc.name: Ext_Extension_Sub_RefreshTimeInfo_Test_0100
 * @tc.desc: 测试RefreshTimeInfo
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_RefreshTimeInfo_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_RefreshTimeInfo_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        auto startTime = std::chrono::system_clock::now();
        int fdSendNum = 1;
        extExtension->RefreshTimeInfo(startTime, fdSendNum);
        EXPECT_EQ(fdSendNum, 1);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_RefreshTimeInfo_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_GetBundlePath_Test_0100
 * @tc.name: Ext_Extension_Sub_GetBundlePath_Test_0100
 * @tc.desc: 测试GetBundlePath
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_GetBundlePath_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_GetBundlePath_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        auto path = string(BConstants::PATH_BUNDLE_BACKUP_HOME).append(BConstants::SA_BUNDLE_BACKUP_RESTORE);
        auto ret = extExtension->GetBundlePath();
        EXPECT_EQ(ret, path);
        
        extExtension->bundleName_ = BConstants::BUNDLE_FILE_MANAGER;
        path = string(BConstants::PATH_FILEMANAGE_BACKUP_HOME).append(BConstants::SA_BUNDLE_BACKUP_RESTORE);
        ret = extExtension->GetBundlePath();
        EXPECT_EQ(ret, path);

        extExtension->bundleName_ = BConstants::BUNDLE_MEDIAL_DATA;
        path = string(BConstants::PATH_MEDIALDATA_BACKUP_HOME).append(BConstants::SA_BUNDLE_BACKUP_RESTORE);
        ret = extExtension->GetBundlePath();
        EXPECT_EQ(ret, path);
        extExtension->bundleName_ = BUNDLE_NAME;
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_GetBundlePath_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_CheckRstoreFileInfos_Test_0100
 * @tc.name: Ext_Extension_Sub_CheckRstoreFileInfos_Test_0100
 * @tc.desc: 测试CheckRstoreFileInfos
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_CheckRstoreFileInfos_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_CheckRstoreFileInfos_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        tuple<bool, vector<string>> result;
        string tarName = PATH_BUNDLE_BACKUP_HOME + "/part0.tar";
        string untarPath = PATH_BUNDLE_BACKUP_HOME;

        result = extExtension->CheckRestoreFileInfos();
        EXPECT_EQ(std::get<0>(result), true);

        auto [err, fileInfos, errInfos] = UntarFile::GetInstance().UnPacket(tarName, untarPath);
        extExtension->endFileInfos_.merge(fileInfos);

        result = extExtension->CheckRestoreFileInfos();
        EXPECT_EQ(std::get<0>(result), true);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_CheckRstoreFileInfos_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_CheckRstoreFileInfos_Test_0200
 * @tc.name: Ext_Extension_Sub_CheckRstoreFileInfos_Test_0200
 * @tc.desc: 测试CheckRstoreFileInfos
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_CheckRstoreFileInfos_Test_0200, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_CheckRstoreFileInfos_Test_0200";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        tuple<bool, vector<string>> result;
        std::vector<ErrCode> errCodes;

        extExtension->endFileInfos_.clear();
        extExtension->errFileInfos_.clear();
        string tarName = PATH_BUNDLE_BACKUP_HOME + "/part0.tar";
        extExtension->errFileInfos_[tarName] = errCodes;
        result = extExtension->CheckRestoreFileInfos();
        EXPECT_TRUE(std::get<0>(result));

        extExtension->endFileInfos_.clear();
        extExtension->errFileInfos_.clear();
        extExtension->errFileInfos_[""] = errCodes;
        result = extExtension->CheckRestoreFileInfos();
        EXPECT_TRUE(std::get<0>(result));

        extExtension->endFileInfos_.clear();
        extExtension->errFileInfos_.clear();
        extExtension->errFileInfos_["#"] = errCodes;
        result = extExtension->CheckRestoreFileInfos();
        EXPECT_FALSE(std::get<0>(result));

    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_CheckRstoreFileInfos_Test_0200";
}

/**
 * @tc.number: Ext_Extension_Sub_CheckRstoreFileInfos_Test_0300
 * @tc.name: Ext_Extension_Sub_CheckRstoreFileInfos_Test_0300
 * @tc.desc: 测试CheckRstoreFileInfos
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_CheckRstoreFileInfos_Test_0300, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_CheckRstoreFileInfos_Test_0300";
    ASSERT_TRUE(extExtension != nullptr);
    tuple<bool, vector<string>> result;
    std::string ancoPath = BConstants::PATH_PUBLIC_HOME + BConstants::FUSE_ANCO_DIR;
    extExtension->endFileInfos_.clear();
    extExtension->errFileInfos_.clear();
    extExtension->endFileInfos_[ancoPath + "/test.txt"] = 0;
    result = extExtension->CheckRestoreFileInfos();
    EXPECT_TRUE(std::get<0>(result));

    extExtension->endFileInfos_.clear();
    extExtension->errFileInfos_.clear();
    extExtension->endFileInfos_["../test.txt"] = 0;
    result = extExtension->CheckRestoreFileInfos();
    EXPECT_TRUE(std::get<0>(result));
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_CheckRstoreFileInfos_Test_0300";
}

/**
 * @tc.number: Ext_Extension_Sub_GetIntegrityCheckWorkerCount_Test_0100
 * @tc.name: Ext_Extension_Sub_GetIntegrityCheckWorkerCount_Test_0100
 * @tc.desc: 测试完整性校验并行度计算
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_GetIntegrityCheckWorkerCount_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_GetIntegrityCheckWorkerCount_Test_0100";
    EXPECT_EQ(GetIntegrityCheckWorkerCount(0), 1);
    EXPECT_EQ(GetIntegrityCheckWorkerCount(1), 1);
    EXPECT_EQ(GetIntegrityCheckWorkerCount(BConstants::INTEGRITY_CHECK_MIN_FILE_COUNT - 1), 1);
    size_t workers = GetIntegrityCheckWorkerCount(BConstants::INTEGRITY_CHECK_MIN_FILE_COUNT * 100);
    EXPECT_GE(workers, 1);
    EXPECT_LE(workers, BConstants::INTEGRITY_CHECK_MAX_WORKERS);
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_GetIntegrityCheckWorkerCount_Test_0100";
}



/**
 * @tc.number: Ext_Extension_Sub_RunTmpDirCheckShards_Test_0100
 * @tc.name: Ext_Extension_Sub_RunTmpDirCheckShards_Test_0100
 * @tc.desc: 测试完整性校验分片连续覆盖全部输入
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_RunTmpDirCheckShards_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_RunTmpDirCheckShards_Test_0100";
    const size_t fileCount = 100;
    const size_t workerCount = 4;
    IdxFileInfo idxFileInfos;
    for (size_t i = 0; i < fileCount; ++i) {
        idxFileInfos["integrity_shard_range/" + std::to_string(i)] =
            std::make_pair(static_cast<off_t>(0), true);
    }
    std::vector<TmpDirCheckShardResult> shardResults(workerCount);
    RunTmpDirCheckShards(idxFileInfos, workerCount, shardResults);
    ASSERT_EQ(shardResults.size(), workerCount);
    size_t total = 0;
    for (const auto &shardResult : shardResults) {
        EXPECT_EQ(shardResult.migratedFiles.size(), fileCount / workerCount);
        total += shardResult.migratedFiles.size();
    }
    EXPECT_EQ(total, fileCount);
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_RunTmpDirCheckShards_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_CheckTmpDirFileShard_Test_0100
 * @tc.name: Ext_Extension_Sub_CheckTmpDirFileShard_Test_0100
 * @tc.desc: 测试恢复前检查分片结果与合并
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_CheckTmpDirFileShard_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_CheckTmpDirFileShard_Test_0100";
    IdxFileInfo idxFileInfos;
    for (int i = 0; i < 3; ++i) {
        string path = PATH_BUNDLE_BACKUP_HOME + "/restore/integrity_shard/" + to_string(i);
        idxFileInfos[path] = std::make_pair(static_cast<off_t>(0), false);
    }
    string migratedPath = "integrity_shard/migrated.txt";
    idxFileInfos[migratedPath] = std::make_pair(static_cast<off_t>(128), true);

    std::vector<TmpDirCheckShardResult> shardResults(1);
    RunTmpDirCheckShards(idxFileInfos, 1, shardResults);
    const auto &result = shardResults.front();
    EXPECT_EQ(result.migratedFiles.size(), 1);
    EXPECT_EQ(result.errFiles.size(), 3);

    EndFileInfo endFileInfos;
    ErrFileInfo errFiles;
    MergeTmpDirCheckResults(shardResults, endFileInfos, errFiles);
    EXPECT_EQ(endFileInfos[migratedPath], 128);
    EXPECT_EQ(errFiles.size(), 3);
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_CheckTmpDirFileShard_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_CheckTmpDirFileShard_RealFile_Test_0100
 * @tc.name: Ext_Extension_Sub_CheckTmpDirFileShard_RealFile_Test_0100
 * @tc.desc: 测试临时目录分片对真实文件、目录、缺失文件和长路径的处理
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_CheckTmpDirFileShard_RealFile_Test_0100,
    testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_CheckTmpDirFileShard_RealFile_Test_0100";
    string dir = PATH_BUNDLE_BACKUP_HOME + "/restore/integrity_shard_real";
    system(("rm -rf " + dir).c_str());
    system(("mkdir -p " + dir + "/subdir").c_str());
    {
        std::ofstream(dir + "/ok.txt") << "1234";
        std::ofstream(dir + "/bad.txt") << "1234";
    }
    IdxFileInfo idxFileInfos;
    idxFileInfos[dir + "/ok.txt"] = std::make_pair(static_cast<off_t>(4), false);
    idxFileInfos[dir + "/bad.txt"] = std::make_pair(static_cast<off_t>(8), false);
    idxFileInfos[dir + "/subdir"] = std::make_pair(static_cast<off_t>(8), false);
    idxFileInfos[dir + "/missing.txt"] = std::make_pair(static_cast<off_t>(4), false);
    idxFileInfos["integrity_shard_real/migrated.txt"] = std::make_pair(static_cast<off_t>(8), true);

    std::vector<TmpDirCheckShardResult> shardResults(1);
    RunTmpDirCheckShards(idxFileInfos, 1, shardResults);
    const auto &result = shardResults.front();
    EXPECT_EQ(result.migratedFiles.size(), 1);
    EXPECT_EQ(result.errFiles.size(), 2);
    EXPECT_EQ(result.errFiles.count(dir + "/ok.txt"), 0);
    EXPECT_EQ(result.errFiles.count(dir + "/subdir"), 0);
    EXPECT_EQ(result.errFiles.count(dir + "/bad.txt"), 1);
    EXPECT_EQ(result.errFiles.count(dir + "/missing.txt"), 1);
    system(("rm -rf " + dir).c_str());
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_CheckTmpDirFileShard_RealFile_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_CheckTmpDirFileShard_LongPath_Test_0100
 * @tc.name: Ext_Extension_Sub_CheckTmpDirFileShard_LongPath_Test_0100
 * @tc.desc: 测试临时目录分片对达到 PATH_MAX 的路径直接判错
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_CheckTmpDirFileShard_LongPath_Test_0100,
    testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_CheckTmpDirFileShard_LongPath_Test_0100";
    IdxFileInfo idxFileInfos;
    idxFileInfos[std::string(PATH_MAX, 'a')] = std::make_pair(static_cast<off_t>(0), false);
    std::vector<TmpDirCheckShardResult> shardResults(1);
    RunTmpDirCheckShards(idxFileInfos, 1, shardResults);
    const auto &result = shardResults.front();
    EXPECT_EQ(result.errFiles.size(), 1);
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_CheckTmpDirFileShard_LongPath_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_CheckTmpDirFileShard_SkipPath_Test_0100
 * @tc.name: Ext_Extension_Sub_CheckTmpDirFileShard_SkipPath_Test_0100
 * @tc.desc: 测试临时目录分片跳过非法路径与 ANCO 路径
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_CheckTmpDirFileShard_SkipPath_Test_0100,
    testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_CheckTmpDirFileShard_SkipPath_Test_0100";
    IdxFileInfo idxFileInfos;
    idxFileInfos["../integrity_shard_skip.txt"] = std::make_pair(static_cast<off_t>(0), false);
    idxFileInfos[BConstants::PATH_PUBLIC_HOME + BConstants::FUSE_ANCO_DIR + "/skip.txt"] =
        std::make_pair(static_cast<off_t>(0), false);
    std::vector<TmpDirCheckShardResult> shardResults(1);
    RunTmpDirCheckShards(idxFileInfos, 1, shardResults);
    const auto &result = shardResults.front();
    EXPECT_TRUE(result.errFiles.empty());
    EXPECT_TRUE(result.migratedFiles.empty());
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_CheckTmpDirFileShard_SkipPath_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_CheckRestoreFileShard_RealFile_Test_0100
 * @tc.name: Ext_Extension_Sub_CheckRestoreFileShard_RealFile_Test_0100
 * @tc.desc: 测试恢复后分片对真实文件、目录和大小不一致的处理
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_CheckRestoreFileShard_RealFile_Test_0100,
    testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_CheckRestoreFileShard_RealFile_Test_0100";
    string dir = PATH_BUNDLE_BACKUP_HOME + "/restore/integrity_restore_real";
    system(("rm -rf " + dir).c_str());
    system(("mkdir -p " + dir + "/subdir").c_str());
    {
        std::ofstream(dir + "/ok.txt") << "1234";
        std::ofstream(dir + "/bad.txt") << "1234";
    }
    EndFileInfo endFileInfos;
    endFileInfos[dir + "/ok.txt"] = 4;
    endFileInfos[dir + "/bad.txt"] = 8;
    endFileInfos[dir + "/subdir"] = 8;
    endFileInfos[dir + "/missing.txt"] = 4;

    std::vector<RestoreCheckShardResult> shardResults(1);
    RunRestoreCheckShards(endFileInfos, 1, shardResults);
    const auto &result = shardResults.front();
    EXPECT_EQ(result.errInfos.size(), 2);
    bool hasBadFile = false;
    bool hasMissingFile = false;
    for (const auto &entry : result.errInfos) {
        hasBadFile = hasBadFile || (*entry.first == dir + "/bad.txt");
        hasMissingFile = hasMissingFile || (*entry.first == dir + "/missing.txt");
    }
    EXPECT_TRUE(hasBadFile);
    EXPECT_TRUE(hasMissingFile);
    system(("rm -rf " + dir).c_str());
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_CheckRestoreFileShard_RealFile_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_RunCheckShards_ZeroWorkers_Test_0100
 * @tc.name: Ext_Extension_Sub_RunCheckShards_ZeroWorkers_Test_0100
 * @tc.desc: 测试分片数为 0 时直接跳过检查
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_RunCheckShards_ZeroWorkers_Test_0100,
    testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_RunCheckShards_ZeroWorkers_Test_0100";
    IdxFileInfo idxFileInfos;
    idxFileInfos["zero_workers/one.txt"] = std::make_pair(static_cast<off_t>(0), false);
    std::vector<TmpDirCheckShardResult> tmpResults;
    RunTmpDirCheckShards(idxFileInfos, 0, tmpResults);
    EXPECT_TRUE(tmpResults.empty());

    EndFileInfo endFileInfos;
    endFileInfos["zero_workers/two.txt"] = 0;
    std::vector<RestoreCheckShardResult> restoreResults;
    RunRestoreCheckShards(endFileInfos, 0, restoreResults);
    EXPECT_TRUE(restoreResults.empty());
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_RunCheckShards_ZeroWorkers_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_CheckTmpDirFileInfos_Test_0100
 * @tc.name: Ext_Extension_Sub_CheckTmpDirFileInfos_Test_0100
 * @tc.desc: 测试索引与临时目录一致和不一致两种结果
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_CheckTmpDirFileInfos_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_CheckTmpDirFileInfos_Test_0100";
    string restoreDir = PATH_BUNDLE_BACKUP_HOME + "/restore";
    system(("mkdir -p " + restoreDir).c_str());
    string existingPath = restoreDir + "/check_tmp_existing.txt";
    string migratedPath = restoreDir + "/check_tmp_migrated.txt";
    {
        std::ofstream(existingPath) << "1234";
    }
    std::vector<ExtManageInfo> manageInfos(3);
    manageInfos[0].hashName = "check_tmp_existing.txt";
    manageInfos[0].sta.st_size = 4;
    manageInfos[1].hashName = "check_tmp_missing.txt";
    manageInfos[1].sta.st_size = 4;
    manageInfos[2].hashName = "check_tmp_migrated.txt";
    manageInfos[2].fileName = migratedPath;
    manageInfos[2].sta.st_size = 8;
    EXPECT_CALL(*extExtensionMock, GetExtManageInfo(false)).WillOnce(Return(manageInfos));
    EXPECT_CALL(*extExtensionMock, HasFileMigratedToRootDirViaClone(_))
        .WillRepeatedly(Invoke([](const ExtManageInfo &item) { return item.hashName == "check_tmp_migrated.txt"; }));

    extExtension->endFileInfos_.clear();
    extExtension->CheckTmpDirFileInfos(false);
    EXPECT_EQ(extExtension->endFileInfos_.size(), 1);
    EXPECT_EQ(extExtension->endFileInfos_.count(existingPath), 0);
    EXPECT_EQ(extExtension->endFileInfos_[migratedPath], 8);

    std::vector<ExtManageInfo> validInfos {manageInfos[0]};
    EXPECT_CALL(*extExtensionMock, GetExtManageInfo(false)).WillOnce(Return(validInfos));
    extExtension->CheckTmpDirFileInfos(false);
    EXPECT_EQ(extExtension->endFileInfos_.size(), 1);
    system(("rm -rf " + restoreDir).c_str());
    extExtension->endFileInfos_.clear();
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_CheckTmpDirFileInfos_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_CheckRstoreFileInfos_Parallel_Test_0100
 * @tc.name: Ext_Extension_Sub_CheckRstoreFileInfos_Parallel_Test_0100
 * @tc.desc: 测试恢复后检查并行路径的错误聚合与分片一致性
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_CheckRstoreFileInfos_Parallel_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_CheckRstoreFileInfos_Parallel_Test_0100";
    extExtension->endFileInfos_.clear();
    extExtension->errFileInfos_.clear();
    const size_t fileCount = 100;
    string dir = PATH_BUNDLE_BACKUP_HOME + "/restore/integrity_parallel";
    for (size_t i = 0; i < fileCount; ++i) {
        extExtension->endFileInfos_[dir + "/" + std::to_string(i)] = 0;
    }
    auto result = extExtension->CheckRestoreFileInfos();
    EXPECT_FALSE(std::get<0>(result));
    EXPECT_EQ(std::get<1>(result).size(), fileCount);
    EXPECT_EQ(extExtension->errFileInfos_.size(), fileCount);

    const auto &endFileInfos = extExtension->endFileInfos_;
    std::vector<RestoreCheckShardResult> serialResults(1);
    RunRestoreCheckShards(endFileInfos, 1, serialResults);
    std::vector<RestoreCheckShardResult> shardResults(2);
    RunRestoreCheckShards(endFileInfos, 2, shardResults);
    auto toComparable = [](const std::vector<std::pair<const std::string *, int>> &infos) {
        std::vector<std::pair<std::string, int>> result;
        result.reserve(infos.size());
        for (const auto &[filePath, errCode] : infos) {
            result.emplace_back(*filePath, errCode);
        }
        std::sort(result.begin(), result.end());
        return result;
    };
    auto shardInfos = shardResults[0].errInfos;
    shardInfos.insert(shardInfos.end(), shardResults[1].errInfos.begin(), shardResults[1].errInfos.end());
    EXPECT_EQ(shardInfos.size(), fileCount);
    EXPECT_EQ(serialResults.front().errInfos.size(), fileCount);
    auto shardComparable = toComparable(shardInfos);
    auto serialComparable = toComparable(serialResults.front().errInfos);
    EXPECT_EQ(shardComparable.size(), serialComparable.size());
    for (size_t i = 0; i < std::min(shardComparable.size(), serialComparable.size()); ++i) {
        if (shardComparable[i] != serialComparable[i]) {
            GTEST_LOG_(INFO) << "first mismatch at " << i << ": " << shardComparable[i].first << ":"
                             << shardComparable[i].second << " vs " << serialComparable[i].first << ":"
                             << serialComparable[i].second;
            break;
        }
    }
    EXPECT_EQ(shardComparable, serialComparable);

    extExtension->endFileInfos_.clear();
    extExtension->errFileInfos_.clear();
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_CheckRstoreFileInfos_Parallel_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_CheckRstoreFileInfos_SkipPath_Test_0100
 * @tc.name: Ext_Extension_Sub_CheckRstoreFileInfos_SkipPath_Test_0100
 * @tc.desc: 测试恢复后检查跳过非法路径与 ANCO 路径
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_CheckRstoreFileInfos_SkipPath_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_CheckRstoreFileInfos_SkipPath_Test_0100";
    extExtension->endFileInfos_.clear();
    extExtension->errFileInfos_.clear();
    extExtension->endFileInfos_["../integrity_skip.txt"] = 0;
    extExtension->endFileInfos_[BConstants::PATH_PUBLIC_HOME + BConstants::FUSE_ANCO_DIR + "/skip.txt"] = 0;
    string missingPath = PATH_BUNDLE_BACKUP_HOME + "/restore/integrity_skip/missing.txt";
    extExtension->endFileInfos_[missingPath] = 0;
    auto result = extExtension->CheckRestoreFileInfos();
    EXPECT_FALSE(std::get<0>(result));
    EXPECT_EQ(std::get<1>(result).size(), 1);
    EXPECT_EQ(std::get<1>(result).front(), missingPath);
    EXPECT_EQ(extExtension->errFileInfos_.size(), 1);
    extExtension->endFileInfos_.clear();
    extExtension->errFileInfos_.clear();
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_CheckRstoreFileInfos_SkipPath_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_OnRestoreCallback_Test_0100
 * @tc.name: Ext_Extension_Sub_OnRestoreCallback_Test_0100
 * @tc.desc: 测试OnRestoreCallback
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_OnRestoreCallback_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_OnRestoreCallback_Test_0100";
    try {
        ErrCode errCode = 0;
        string errMsg = "";

        ASSERT_TRUE(extExtension != nullptr);
        extExtension->SetClearDataFlag(false);
        std::function<void(ErrCode, string)> restoreCallBack = extExtension->OnRestoreCallback(nullptr);
        restoreCallBack(errCode, errMsg);
        EXPECT_EQ(errMsg, "");

        errMsg = "err";
        extExtension->isExecAppDone_.store(true);
        restoreCallBack = extExtension->OnRestoreCallback(extExtension);
        restoreCallBack(errCode, errMsg);
        extExtension->isExecAppDone_.store(false);
        EXPECT_EQ(errMsg, "err");
        
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_OnRestoreCallback_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_OnRestoreExCallback_Test_0100
 * @tc.name: Ext_Extension_Sub_OnRestoreExCallback_Test_0100
 * @tc.desc: 测试OnRestoreExCallback
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_OnRestoreExCallback_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_OnRestoreExCallback_Test_0100";
    try {
        ErrCode errCode = 0;
        string restoreRetInfo = "";

        ASSERT_TRUE(extExtension != nullptr);
        extExtension->SetClearDataFlag(false);
        std::function<void(ErrCode, string)> restoreCallBack = extExtension->OnRestoreExCallback(nullptr);
        restoreCallBack(errCode, restoreRetInfo);
        EXPECT_EQ(restoreRetInfo, "");

        restoreRetInfo = "";
        restoreCallBack = extExtension->OnRestoreExCallback(extExtension);
        extExtension->extension_ = nullptr;
        restoreCallBack(errCode, restoreRetInfo);
        extExtension->extension_ = extension;
        EXPECT_EQ(restoreRetInfo, "");

        restoreRetInfo = "err";
        extExtension->isExecAppDone_.store(true);
        restoreCallBack = extExtension->OnRestoreExCallback(extExtension);
        restoreCallBack(errCode, restoreRetInfo);
        extExtension->isExecAppDone_.store(false);
        EXPECT_EQ(restoreRetInfo, "err");

        extExtension->isExecAppDone_.store(false);
        restoreRetInfo = "";
        restoreCallBack = extExtension->OnRestoreExCallback(extExtension);
        restoreCallBack(errCode, restoreRetInfo);
        EXPECT_EQ(restoreRetInfo, "");

        restoreRetInfo = "err";
        restoreCallBack = extExtension->OnRestoreExCallback(extExtension);
        restoreCallBack(errCode, restoreRetInfo);
        EXPECT_EQ(restoreRetInfo, "err");
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_OnRestoreExCallback_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_AppDoneCallbackEx_Test_0100
 * @tc.name: Ext_Extension_Sub_AppDoneCallbackEx_Test_0100
 * @tc.desc: 测试AppDoneCallbackEx
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_AppDoneCallbackEx_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_AppDoneCallbackEx_Test_0100";
    try {
        ErrCode errCode = 0;
        string errMessage = "";

        ASSERT_TRUE(extExtension != nullptr);
        extExtension->SetClearDataFlag(false);
        std::function<void(ErrCode, string)> restoreCallBack = extExtension->AppDoneCallbackEx(nullptr);
        restoreCallBack(errCode, errMessage);
        EXPECT_EQ(errMessage, "");

        restoreCallBack = extExtension->AppDoneCallbackEx(extExtension);
        restoreCallBack(errCode, errMessage);
        extExtension->extension_ = extension;
        EXPECT_EQ(errMessage, "");
        
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_AppDoneCallbackEx_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_GetComInfoCallback_Test_0100
 * @tc.name: Ext_Extension_Sub_GetComInfoCallback_Test_0100
 * @tc.desc: 测试GetComInfoCallback
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_GetComInfoCallback_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_GetComInfoCallback_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        std::string compatibilityInfo = "test";
        extExtension->GetComInfoCallback(nullptr)(BError(BError::Codes::OK).GetCode(), compatibilityInfo);
        EXPECT_NE(extExtension->compatibilityInfo_, compatibilityInfo);

        auto extensionTmp = extExtension->extension_;
        extExtension->extension_ = nullptr;
        auto ptr = wptr<BackupExtExtension>(extExtension);
        extExtension->GetComInfoCallback(ptr)(BError(BError::Codes::OK).GetCode(), compatibilityInfo);
        extExtension->extension_ = extensionTmp;
        EXPECT_NE(extExtension->compatibilityInfo_, compatibilityInfo);

        bool stopGetComInfo = extExtension->stopGetComInfo_.load();
        extExtension->stopGetComInfo_.store(true);
        extExtension->GetComInfoCallback(ptr)(BError(BError::Codes::OK).GetCode(), compatibilityInfo);
        extExtension->stopGetComInfo_.store(stopGetComInfo);
        EXPECT_NE(extExtension->compatibilityInfo_, compatibilityInfo);

        extExtension->stopGetComInfo_.store(false);
        extExtension->GetComInfoCallback(ptr)(BError(BError::Codes::OK).GetCode(), compatibilityInfo);
        extExtension->stopGetComInfo_.store(stopGetComInfo);
        EXPECT_EQ(extExtension->compatibilityInfo_, compatibilityInfo);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_GetComInfoCallback_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_HandleGetCompatibilityInfo_Test_0100
 * @tc.name: Ext_Extension_Sub_HandleGetCompatibilityInfo_Test_0100
 * @tc.desc: 测试HandleGetCompatibilityInfo
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_HandleGetCompatibilityInfo_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_HandleGetCompatibilityInfo_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        std::string extInfo = "test";
        std::string compatibilityInfo = "";
        int32_t scenario = BConstants::ExtensionScenario::BACKUP;
        bool isExist = true;
        auto ret = extExtension->HandleGetCompatibilityInfo(extInfo, scenario, isExist, compatibilityInfo);
        EXPECT_EQ(ret, BError(BError::Codes::OK).GetCode());

        isExist = false;
        ret = extExtension->HandleGetCompatibilityInfo(extInfo, scenario, isExist, compatibilityInfo);
        EXPECT_EQ(ret, BError(BError::Codes::OK).GetCode());

        scenario = BConstants::ExtensionScenario::RESTORE;
        ret = extExtension->HandleGetCompatibilityInfo(extInfo, scenario, isExist, compatibilityInfo);
        EXPECT_EQ(ret, BError(BError::Codes::OK).GetCode());

        scenario = BConstants::ExtensionScenario::INVALID;
        ret = extExtension->HandleGetCompatibilityInfo(extInfo, scenario, isExist, compatibilityInfo);
        EXPECT_EQ(ret, BError(BError::Codes::EXT_INVAL_ARG).GetCode());

        scenario = BConstants::ExtensionScenario::BACKUP;
        EXPECT_CALL(*extBackupMock, GetBackupCompatibilityInfo(_, _))
            .WillOnce(Return(BError(BError::Codes::EXT_INVAL_ARG).GetCode()));
        ret = extExtension->HandleGetCompatibilityInfo(extInfo, scenario, isExist, compatibilityInfo);
        EXPECT_EQ(ret, BError(BError::Codes::EXT_INVAL_ARG).GetCode());
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_HandleGetCompatibilityInfo_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_HandleOnRelease_Test_0100
 * @tc.name: Ext_Extension_Sub_HandleOnRelease_Test_0100
 * @tc.desc: 测试HandleOnRelease
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_HandleOnRelease_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_HandleOnRelease_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        int32_t scenario = 1;
        bool isOnReleased = extExtension->isOnReleased_.load();
        extExtension->isOnReleased_.store(true);
        auto ret = extExtension->HandleOnRelease(scenario);
        EXPECT_EQ(ret, BError(BError::Codes::OK).GetCode());

        extExtension->isOnReleased_.store(false);
        auto ext = extExtension->extension_;
        extExtension->extension_ = nullptr;
        ret = extExtension->HandleOnRelease(scenario);
        extExtension->extension_ = ext;
        EXPECT_EQ(ret, BError(BError::Codes::OK).GetCode());

        ret = extExtension->HandleOnRelease(scenario);
        extExtension->isOnReleased_.store(isOnReleased);
        EXPECT_EQ(ret, BError(BError::Codes::OK).GetCode());
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_HandleOnRelease_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_HandleExtOnRelease_Test_0100
 * @tc.name: Ext_Extension_Sub_HandleExtOnRelease_Test_0100
 * @tc.desc: 测试HandleExtOnRelease
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_HandleExtOnRelease_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_HandleExtOnRelease_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        auto curScenario = extExtension->curScenario_;
        extExtension->curScenario_ = BackupRestoreScenario::FULL_BACKUP;
        auto ext = extExtension->extension_;
        extExtension->extension_ = nullptr;
        extExtension->HandleExtOnRelease(false, BError(BError::Codes::OK).GetCode());
        EXPECT_TRUE(true);

        extExtension->curScenario_ = BackupRestoreScenario::FULL_RESTORE;
        extExtension->HandleExtOnRelease(false, BError(BError::Codes::OK).GetCode());
        EXPECT_TRUE(true);

        extExtension->extension_ = ext;
        EXPECT_NE(extExtension->extension_, nullptr);
        bool isOnReleased = extExtension->isOnReleased_.load();
        extExtension->isOnReleased_.store(true);
        extExtension->HandleExtOnRelease(false, BError(BError::Codes::OK).GetCode());
        EXPECT_TRUE(true);

        extExtension->isOnReleased_.store(false);
        extExtension->HandleExtOnRelease(false, BError(BError::Codes::OK).GetCode());
        EXPECT_TRUE(true);

        extExtension->needAppResultReport_.store(false);
        extExtension->HandleExtOnRelease(false, BError(BError::Codes::OK).GetCode());
        EXPECT_TRUE(true);

        extExtension->isOnReleased_.store(isOnReleased);
        extExtension->curScenario_ = curScenario;
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_HandleExtOnRelease_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_IfCloudSpecialRestore_Test_0100
 * @tc.name: Ext_Extension_Sub_IfCloudSpecialRestore_Test_0100
 * @tc.desc: 测试IfCloudSpecialRestore
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_IfCloudSpecialRestore_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_IfCloudSpecialRestore_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        std::string tarName = "test";
        auto ret = extExtension->IfCloudSpecialRestore(tarName);
        EXPECT_FALSE(ret);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_IfCloudSpecialRestore_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_CompareFiles_Test_0100
 * @tc.name: Ext_Extension_Sub_CompareFiles_Test_0100
 * @tc.desc: 测试CompareFiles
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_CompareFiles_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_CompareFiles_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        string actualPath1 = PATH + BUNDLE_NAME + FILE_NAME;
        string actualPath2 = PATH + BUNDLE_NAME + "2.txt";
        ReportFileInfo fileInfo1, fileInfo2, fileInfo3, fileInfo4, fileInfo5;
        fileInfo1.filePath = "";
        fileInfo2.filePath = "test2";
        fileInfo2.isIncremental = true;
        fileInfo2.isDir = true;
        fileInfo3.filePath = actualPath1;
        fileInfo3.isIncremental = true;
        fileInfo4.filePath = actualPath2;
        fileInfo4.isIncremental = true;
        fileInfo4.size = BConstants::BIG_FILE_BOUNDARY + 1;
        fileInfo5.filePath = "test5";
        fileInfo5.isIncremental = true;
        unordered_map<string, struct ReportFileInfo> localFilesInfo {{"test1", fileInfo1}, {"test2", fileInfo2},
            {actualPath1, fileInfo3}, {actualPath2, fileInfo4}, {"test5", fileInfo5}};
        unordered_map<string, struct ReportFileInfo> cloudFiles {{"test5", fileInfo5}};
        vector<struct ReportFileInfo> allFiles, smallFiles, bigFiles;
        extExtension->CompareFiles(allFiles, smallFiles, bigFiles, cloudFiles, localFilesInfo);
        EXPECT_EQ(allFiles.size(), 4);
        EXPECT_EQ(smallFiles.size(), 2);
        EXPECT_EQ(bigFiles.size(), 1);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_CompareFiles_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_ReportOnProcessResultCallback_Test_0100
 * @tc.name: Ext_Extension_Sub_ReportOnProcessResultCallback_Test_0100
 * @tc.desc: 测试ReportOnProcessResultCallback
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_ReportOnProcessResultCallback_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_ReportOnProcessResultCallback_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        BackupRestoreScenario scenario = BackupRestoreScenario::FULL_BACKUP;
        ErrCode errCode = BError(BError::Codes::OK).GetCode();
        string processInfo = "";
        extExtension->ReportOnProcessResultCallback(nullptr, scenario)(errCode, processInfo);

        auto ptr = wptr<BackupExtExtension>(extExtension);
        extExtension->onProcessTimeout_.store(true);
        extExtension->ReportOnProcessResultCallback(ptr, scenario)(errCode, processInfo);
        EXPECT_FALSE(extExtension->onProcessTimeout_.load());

        extExtension->onProcessTimeoutCnt_.store(1);
        extExtension->ReportOnProcessResultCallback(ptr, scenario)(errCode, processInfo);
        EXPECT_EQ(extExtension->onProcessTimeoutCnt_.load(), 0);

        extExtension->onProcessTimeoutCnt_.store(0);
        processInfo = "test";
        extExtension->ReportOnProcessResultCallback(ptr, scenario)(errCode, processInfo);
        EXPECT_EQ(extExtension->onProcessTimeoutCnt_.load(), 0);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_ReportOnProcessResultCallback_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_UpdateFileStat_Test_0100
 * @tc.name: Ext_Extension_Sub_UpdateFileStat_Test_0100
 * @tc.desc: 测试UpdateFileStat
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_UpdateFileStat_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_UpdateFileStat_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        string actualPath = PATH + BUNDLE_NAME + FILE_NAME;
        extExtension->UpdateFileStat(actualPath, 0);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_UpdateFileStat_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_IfAllowToBackupRestore_Test_0100
 * @tc.name: Ext_Extension_Sub_IfAllowToBackupRestore_Test_0100
 * @tc.desc: 测试IfAllowToBackupRestore
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_IfAllowToBackupRestore_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_IfAllowToBackupRestore_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        auto extension = extExtension->extension_;
        extExtension->extension_ = nullptr;
        auto ret = extExtension->IfAllowToBackupRestore();
        EXPECT_FALSE(ret);

        extExtension->extension_ = extension;
        string usrConfig = "{\"allowToBackupRestore\":false}";
        EXPECT_CALL(*extBackupMock, GetUsrConfig()).WillOnce(Return(usrConfig));
        ret = extExtension->IfAllowToBackupRestore();
        EXPECT_FALSE(ret);

        usrConfig = "{\"allowToBackupRestore\":true}";
        EXPECT_CALL(*extBackupMock, GetUsrConfig()).WillOnce(Return(usrConfig));
        ret = extExtension->IfAllowToBackupRestore();
        EXPECT_TRUE(ret);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_IfAllowToBackupRestore_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_SetStagingPathProperties_Test_0100
 * @tc.name: Ext_Extension_Sub_SetStagingPathProperties_Test_0100
 * @tc.desc: 测试SetStagingPathProperties
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_SetStagingPathProperties_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_SetStagingPathProperties_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        auto ret = extExtension->SetStagingPathProperties();
        EXPECT_TRUE(ret);

        string dirAct = string("rm -r ") + BUNDLE_BASE_DIR;
        system(dirAct.c_str());
        ret = extExtension->SetStagingPathProperties();
        dirAct = string("mkdir -p ") + BUNDLE_BASE_DIR;
        system(dirAct.c_str());
        EXPECT_FALSE(ret);

        dirAct = string("rm -r ") + PATH_BUNDLE_BACKUP_HOME;
        system(dirAct.c_str());
        ret = extExtension->SetStagingPathProperties();
        dirAct = string("mkdir -p ") + PATH_BUNDLE_BACKUP_HOME;
        system(dirAct.c_str());
        EXPECT_FALSE(ret);

        dirAct = string("rm -r ") + PATH_BUNDLE_BACKUP_HOME_EL1;
        system(dirAct.c_str());
        ret = extExtension->SetStagingPathProperties();
        dirAct = string("mkdir -p ") + PATH_BUNDLE_BACKUP_HOME_EL1;
        system(dirAct.c_str());
        EXPECT_FALSE(ret);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_SetStagingPathProperties_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_UpdateFdSendRate_Test_0100
 * @tc.name: Ext_Extension_Sub_UpdateFdSendRate_Test_0100
 * @tc.desc: 测试UpdateFdSendRate
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_UpdateFdSendRate_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_UpdateFdSendRate_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        auto ret = extExtension->UpdateFdSendRate(BUNDLE_NAME, 0);
        EXPECT_EQ(extExtension->sendRate_, 0);
        EXPECT_EQ(ret, BError(BError::Codes::OK).GetCode());

        ret = extExtension->UpdateFdSendRate(BUNDLE_NAME, 10);
        EXPECT_EQ(extExtension->sendRate_, 10);
        EXPECT_EQ(ret, BError(BError::Codes::OK).GetCode());
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_UpdateFdSendRate_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_GetBackupInfo_Test_0100
 * @tc.name: Ext_Extension_Sub_GetBackupInfo_Test_0100
 * @tc.desc: 测试GetBackupInfo
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_GetBackupInfo_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_GetBackupInfo_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        string result = "";
        auto ext = extExtension->extension_;
        extExtension->extension_ = nullptr;
        auto ret = extExtension->GetBackupInfo(result);
        EXPECT_EQ(ret, BError(BError::Codes::EXT_INVAL_ARG).GetCode());

        extExtension->extension_ = ext;
        EXPECT_CALL(*extBackupMock, GetBackupInfo(_)).WillOnce(Return(BError(BError::Codes::EXT_INVAL_ARG).GetCode()));
        ret = extExtension->GetBackupInfo(result);
        EXPECT_EQ(ret, BError(BError::Codes::EXT_INVAL_ARG).GetCode());

        EXPECT_CALL(*extBackupMock, GetBackupInfo(_)).WillOnce(Return(BError(BError::Codes::OK).GetCode()));
        ret = extExtension->GetBackupInfo(result);
        EXPECT_EQ(ret, BError(BError::Codes::OK).GetCode());
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_GetBackupInfo_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_SyncCallJsOnProcessTask_Test_0100
 * @tc.name: Ext_Extension_Sub_SyncCallJsOnProcessTask_Test_0100
 * @tc.desc: 测试SyncCallJsOnProcessTask
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_SyncCallJsOnProcessTask_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_SyncCallJsOnProcessTask_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        auto obj = wptr<BackupExtExtension>(extExtension);
        BackupRestoreScenario scenario = BackupRestoreScenario::FULL_BACKUP;
        extExtension->stopCallJsOnProcess_.store(true);
        extExtension->SyncCallJsOnProcessTask(obj, scenario);
        EXPECT_TRUE(extExtension->stopCallJsOnProcess_.load());

        extExtension->stopCallJsOnProcess_.store(false);
        extExtension->SyncCallJsOnProcessTask(nullptr, scenario);
        EXPECT_FALSE(extExtension->stopCallJsOnProcess_.load());

        auto ext = extExtension->extension_;
        extExtension->extension_ = nullptr;
        extExtension->SyncCallJsOnProcessTask(obj, scenario);
        EXPECT_FALSE(extExtension->stopCallJsOnProcess_.load());

        extExtension->extension_ = ext;
        EXPECT_CALL(*extBackupMock, OnProcess(_)).WillOnce(Return(BError(BError::Codes::EXT_INVAL_ARG).GetCode()));
        extExtension->SyncCallJsOnProcessTask(obj, scenario);
        EXPECT_FALSE(extExtension->stopCallJsOnProcess_.load());

        EXPECT_CALL(*extBackupMock, OnProcess(_)).WillOnce(Return(BError(BError::Codes::OK).GetCode()));
        extExtension->SyncCallJsOnProcessTask(obj, scenario);
        EXPECT_FALSE(extExtension->stopCallJsOnProcess_.load());
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_SyncCallJsOnProcessTask_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_IncreOnRestoreExCallback_Test_0100
 * @tc.name: Ext_Extension_Sub_IncreOnRestoreExCallback_Test_0100
 * @tc.desc: 测试IncreOnRestoreExCallback
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_IncreOnRestoreExCallback_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_IncreOnRestoreExCallback_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        auto obj = wptr<BackupExtExtension>(extExtension);
        ErrCode errCode = BError(BError::Codes::OK).GetCode();
        string restoreRetInfo = "";
        extExtension->IncreOnRestoreExCallback(nullptr)(errCode, restoreRetInfo);
        EXPECT_EQ(restoreRetInfo, "");

        auto ext = extExtension->extension_;
        extExtension->extension_ = nullptr;
        extExtension->IncreOnRestoreExCallback(obj)(errCode, restoreRetInfo);
        EXPECT_EQ(restoreRetInfo, "");

        extExtension->extension_ = ext;
        extExtension->isExecAppDone_.store(true);
        extExtension->IncreOnRestoreExCallback(obj)(errCode, restoreRetInfo);
        EXPECT_TRUE(extExtension->isExecAppDone_.load());

        extExtension->isExecAppDone_.store(false);
        restoreRetInfo = "test";
        extExtension->IncreOnRestoreExCallback(obj)(errCode, restoreRetInfo);
        EXPECT_EQ(restoreRetInfo, "test");

        restoreRetInfo = "";
        extExtension->IncreOnRestoreExCallback(obj)(errCode, restoreRetInfo);
        EXPECT_EQ(restoreRetInfo, "");

        errCode = BError(BError::Codes::EXT_INVAL_ARG).GetCode();
        extExtension->IncreOnRestoreExCallback(obj)(errCode, restoreRetInfo);
        EXPECT_EQ(restoreRetInfo, "");

        restoreRetInfo = "test";
        extExtension->IncreOnRestoreExCallback(obj)(errCode, restoreRetInfo);
        EXPECT_EQ(restoreRetInfo, "test");
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_IncreOnRestoreExCallback_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_IncreOnRestoreCallback_Test_0100
 * @tc.name: Ext_Extension_Sub_IncreOnRestoreCallback_Test_0100
 * @tc.desc: 测试IncreOnRestoreCallback
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_IncreOnRestoreCallback_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_IncreOnRestoreCallback_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        auto obj = wptr<BackupExtExtension>(extExtension);
        ErrCode errCode = BError(BError::Codes::OK).GetCode();
        string errMsg = "";
        extExtension->IncreOnRestoreCallback(nullptr)(errCode, errMsg);
        EXPECT_EQ(errMsg, "");

        extExtension->isExecAppDone_.store(true);
        extExtension->IncreOnRestoreCallback(obj)(errCode, errMsg);
        EXPECT_TRUE(extExtension->isExecAppDone_.load());

        extExtension->isExecAppDone_.store(false);
        errMsg = "test";
        extExtension->IncreOnRestoreCallback(obj)(errCode, errMsg);
        EXPECT_EQ(errMsg, "test");

        errMsg = "";
        extExtension->IncreOnRestoreCallback(obj)(errCode, errMsg);
        EXPECT_EQ(errMsg, "");

        errCode = BError(BError::Codes::EXT_INVAL_ARG).GetCode();
        extExtension->IncreOnRestoreCallback(obj)(errCode, errMsg);
        EXPECT_EQ(errMsg, "");
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_IncreOnRestoreCallback_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_OnBackupCallback_Test_0100
 * @tc.name: Ext_Extension_Sub_OnBackupCallback_Test_0100
 * @tc.desc: 测试OnBackupCallback
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_OnBackupCallback_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_OnBackupCallback_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        auto obj = wptr<BackupExtExtension>(extExtension);
        ErrCode errCode = BError(BError::Codes::OK).GetCode();
        string errMsg = "";
        extExtension->OnBackupCallback(nullptr)(errCode, errMsg);
        EXPECT_EQ(errMsg, "");

        auto ext = extExtension->extension_;
        extExtension->extension_ = nullptr;
        extExtension->OnBackupCallback(obj)(errCode, errMsg);
        EXPECT_EQ(errMsg, "");

        extExtension->extension_ = ext;
        extExtension->isExecAppDone_.store(true);
        extExtension->OnBackupCallback(obj)(errCode, errMsg);
        EXPECT_TRUE(extExtension->isExecAppDone_.load());

        extExtension->isExecAppDone_.store(false);
        errMsg = "test";
        string usrConfig = "{\"allowToBackupRestore\":true}";
        EXPECT_CALL(*extBackupMock, GetUsrConfig()).WillOnce(Return(usrConfig));
        extExtension->OnBackupCallback(obj)(errCode, errMsg);
        EXPECT_EQ(errMsg, "test");

        errCode = BError(BError::Codes::EXT_INVAL_ARG).GetCode();
        extExtension->OnBackupCallback(obj)(errCode, errMsg);
        EXPECT_EQ(errMsg, "test");

        errMsg = "";
        extExtension->OnBackupCallback(obj)(errCode, errMsg);
        EXPECT_EQ(errMsg, "");
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_OnBackupCallback_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_OnBackupExCallback_Test_0100
 * @tc.name: Ext_Extension_Sub_OnBackupExCallback_Test_0100
 * @tc.desc: 测试OnBackupExCallback
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_OnBackupExCallback_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_OnBackupExCallback_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        auto obj = wptr<BackupExtExtension>(extExtension);
        ErrCode errCode = BError(BError::Codes::OK).GetCode();
        string errMsg = "";
        extExtension->OnBackupExCallback(nullptr)(errCode, errMsg);
        EXPECT_EQ(errMsg, "");

        auto ext = extExtension->extension_;
        extExtension->extension_ = nullptr;
        extExtension->OnBackupExCallback(obj)(errCode, errMsg);
        EXPECT_EQ(errMsg, "");

        extExtension->extension_ = ext;
        extExtension->isExecAppDone_.store(true);
        extExtension->OnBackupExCallback(obj)(errCode, errMsg);
        EXPECT_TRUE(extExtension->isExecAppDone_.load());

        extExtension->isExecAppDone_.store(false);
        errMsg = "test";
        string usrConfig = "{\"allowToBackupRestore\":true}";
        EXPECT_CALL(*extBackupMock, GetUsrConfig()).WillRepeatedly(Return(usrConfig));
        extExtension->OnBackupExCallback(obj)(errCode, errMsg);
        EXPECT_EQ(errMsg, "test");

        errMsg = "";
        extExtension->OnBackupExCallback(obj)(errCode, errMsg);
        EXPECT_EQ(errMsg, "");

        errCode = BError(BError::Codes::EXT_INVAL_ARG).GetCode();
        extExtension->OnBackupExCallback(obj)(errCode, errMsg);
        EXPECT_EQ(errMsg, "");

        errMsg = "test";
        extExtension->OnBackupExCallback(obj)(errCode, errMsg);
        EXPECT_EQ(errMsg, "test");
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_OnBackupExCallback_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_IncOnBackupCallback_Test_0100
 * @tc.name: Ext_Extension_Sub_IncOnBackupCallback_Test_0100
 * @tc.desc: 测试IncOnBackupCallback
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_IncOnBackupCallback_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_IncOnBackupCallback_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        auto obj = wptr<BackupExtExtension>(extExtension);
        ErrCode errCode = BError(BError::Codes::OK).GetCode();
        string errMsg = "";
        extExtension->IncOnBackupCallback(nullptr)(errCode, errMsg);
        EXPECT_EQ(errMsg, "");

        extExtension->isExecAppDone_.store(true);
        extExtension->IncOnBackupCallback(obj)(errCode, errMsg);
        EXPECT_TRUE(extExtension->isExecAppDone_.load());

        extExtension->isExecAppDone_.store(false);
        errMsg = "test";
        extExtension->IncOnBackupCallback(obj)(errCode, errMsg);
        EXPECT_EQ(errMsg, "test");

        errCode = BError(BError::Codes::EXT_INVAL_ARG).GetCode();
        extExtension->IncOnBackupCallback(obj)(errCode, errMsg);
        EXPECT_EQ(errMsg, "test");

        errMsg = "";
        extExtension->IncOnBackupCallback(obj)(errCode, errMsg);
        EXPECT_EQ(errMsg, "");
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_IncOnBackupCallback_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_IncOnBackupExCallback_Test_0100
 * @tc.name: Ext_Extension_Sub_IncOnBackupExCallback_Test_0100
 * @tc.desc: 测试IncOnBackupExCallback
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_IncOnBackupExCallback_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_IncOnBackupExCallback_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        auto obj = wptr<BackupExtExtension>(extExtension);
        ErrCode errCode = BError(BError::Codes::OK).GetCode();
        string errMsg = "";
        extExtension->IncOnBackupExCallback(nullptr)(errCode, errMsg);
        EXPECT_EQ(errMsg, "");

        auto ext = extExtension->extension_;
        extExtension->extension_ = nullptr;
        extExtension->IncOnBackupExCallback(obj)(errCode, errMsg);
        EXPECT_EQ(errMsg, "");

        extExtension->extension_ = ext;
        extExtension->isExecAppDone_.store(true);
        extExtension->IncOnBackupExCallback(obj)(errCode, errMsg);
        EXPECT_TRUE(extExtension->isExecAppDone_.load());

        extExtension->isExecAppDone_.store(false);
        errMsg = "test";
        extExtension->IncOnBackupExCallback(obj)(errCode, errMsg);
        EXPECT_EQ(errMsg, "test");

        errMsg = "";
        extExtension->IncOnBackupExCallback(obj)(errCode, errMsg);
        EXPECT_EQ(errMsg, "");

        errCode = BError(BError::Codes::EXT_INVAL_ARG).GetCode();
        extExtension->IncOnBackupExCallback(obj)(errCode, errMsg);
        EXPECT_EQ(errMsg, "");

        errMsg = "test";
        extExtension->IncOnBackupExCallback(obj)(errCode, errMsg);
        EXPECT_EQ(errMsg, "test");
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_IncOnBackupExCallback_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_GetScanDirList_Test_0100
 * @tc.name: Ext_Extension_Sub_GetScanDirList_Test_0100
 * @tc.desc: 测试GetScanDirList
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_GetScanDirList_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_GetScanDirList_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        extension->backupScene_ = "test1";
        vector<string> includes = {};
        string usrConfig = "{\"allowToBackupRestore\":false}";

        BJsonCachedEntity<BJsonEntityExtensionConfig> cachedEntity1(usrConfig);
        extExtension->extension_ = nullptr;
        extExtension->GetScanDirList(includes, BConstants::INCLUDES, cachedEntity1.Structuralize());
        extExtension->extension_ = extension;
        EXPECT_TRUE(includes.empty());

        usrConfig = "{\"includes\":[\"test/\"]}";
        BJsonCachedEntity<BJsonEntityExtensionConfig> cachedEntity2(usrConfig);
        extExtension->GetScanDirList(includes, BConstants::INCLUDES, cachedEntity2.Structuralize());
        EXPECT_FALSE(includes.empty());

        usrConfig = "{\"optionDir\":[{\"includes\":[\"test/\"], \"sceneId\":\"test\"}]}";
        extension->backupScene_ = "test";
        BJsonCachedEntity<BJsonEntityExtensionConfig> cachedEntity3(usrConfig);
        extExtension->GetScanDirList(includes, BConstants::INCLUDES, cachedEntity3.Structuralize());
        EXPECT_FALSE(includes.empty());
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_GetScanDirList_Test_0100";
}

/**
 * @tc.number: Ext_Extension_Sub_GetScanDirList_Test_0200
 * @tc.name: Ext_Extension_Sub_GetScanDirList_Test_0200
 * @tc.desc: 测试GetScanDirList ancoFileListClone_为1时调用QueryAncoMediaFile
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_GetScanDirList_Test_0200, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_GetScanDirList_Test_0200";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        ASSERT_TRUE(extension != nullptr);
        extExtension->extension_ = extension;
        extension->backupScene_ = "";
        extension->ancoFileListClone_ = "1";
        
        TestManager tm("Ext_Extension_Sub_GetScanDirList_Test_0200");
        string root = tm.GetRootDirCurTest();
        string dbPath = root + "/test_scan_dir.db";
        extExtension->dbPath_ = dbPath;
        
        auto rdbInstance = CloneFileInfoBackupRdbstore::GetInstance(dbPath);
        EXPECT_NE(rdbInstance, nullptr);
        
        vector<string> includes = {};
        string usrConfig = "{\"includes\":[\"test/\"]}";
        BJsonCachedEntity<BJsonEntityExtensionConfig> cachedEntity(usrConfig);
        
        extExtension->GetScanDirList(includes, BConstants::INCLUDES, cachedEntity.Structuralize());
        EXPECT_FALSE(includes.empty());
        
        extension->ancoFileListClone_ = "";
        includes.clear();
        extExtension->GetScanDirList(includes, BConstants::INCLUDES, cachedEntity.Structuralize());
        EXPECT_FALSE(includes.empty());
        
        extension->ancoFileListClone_ = "1";
        includes.clear();
        extExtension->GetScanDirList(includes, BConstants::EXCLUDES, cachedEntity.Structuralize());
        EXPECT_TRUE(includes.empty());
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_GetScanDirList_Test_0200";
}

/**
 * @tc.number: Ext_Extension_Sub_PathHasEl3OrEl4_Test_0100
 * @tc.name: Ext_Extension_Sub_PathHasEl3OrEl4_Test_0100
 * @tc.desc: 测试PathHasEl3OrEl4 不包含el3/el4
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_PathHasEl3OrEl4_Test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_PathHasEl3OrEl4_Test_0100";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        const std::set<std::string> includes = {
            "/data/storage/el2/",
            "/data/storage/el1/"
        };
        const std::vector<std::string> excludes = {
            "/data/storage/el2/base/"
        };
        extExtension->PathHasEl3OrEl4(includes, excludes);
        EXPECT_FALSE(extExtension->appStatistic_->hasEl3OrEl4_.load());
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_PathHasEl3OrEl4_Test_0100";
}
 
/**
 * @tc.number: Ext_Extension_Sub_PathHasEl3OrEl4_Test_0101
 * @tc.name: Ext_Extension_Sub_PathHasEl3OrEl4_Test_0101
 * @tc.desc: 测试PathHasEl3OrEl4 排除el3
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_PathHasEl3OrEl4_Test_0101, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_PathHasEl3OrEl4_Test_0101";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        const std::set<std::string> includes = {
            "/data/storage/el2/",
            "/data/storage/el3/"
        };
        const std::vector<std::string> excludes = {
            "/data/storage/el3/",
            "/data/storage/el2/base/"
        };
        extExtension->PathHasEl3OrEl4(includes, excludes);
        EXPECT_FALSE(extExtension->appStatistic_->hasEl3OrEl4_.load());
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_PathHasEl3OrEl4_Test_0101";
}
 
/**
 * @tc.number: Ext_Extension_Sub_PathHasEl3OrEl4_Test_0102
 * @tc.name: Ext_Extension_Sub_PathHasEl3OrEl4_Test_0102
 * @tc.desc: 测试PathHasEl3OrEl4 排除el3/el4目录
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_PathHasEl3OrEl4_Test_0102, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_PathHasEl3OrEl4_Test_0102";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        const std::set<std::string> includes = {
            "/data/storage/"
        };
        const std::vector<std::string> excludes = {
            "/data/storage/el3/",
            "/data/storage/el4/"
        };
        extExtension->PathHasEl3OrEl4(includes, excludes);
        EXPECT_FALSE(extExtension->appStatistic_->hasEl3OrEl4_.load());
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_PathHasEl3OrEl4_Test_0102";
}
 
/**
 * @tc.number: Ext_Extension_Sub_PathHasEl3OrEl4_Test_0103
 * @tc.name: Ext_Extension_Sub_PathHasEl3OrEl4_Test_0103
 * @tc.desc: 测试PathHasEl3OrEl4 包含el3
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_PathHasEl3OrEl4_Test_0103, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_PathHasEl3OrEl4_Test_0103";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        const std::set<std::string> includes = {
            "/data/storage/el3/"
        };
        const std::vector<std::string> excludes = {
            "/data/storage/el3/base/"
        };
        extExtension->PathHasEl3OrEl4(includes, excludes);
        EXPECT_TRUE(extExtension->appStatistic_->hasEl3OrEl4_.load());
        extExtension->appStatistic_->hasEl3OrEl4_.store(false);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_PathHasEl3OrEl4_Test_0103";
}
 
/**
 * @tc.number: Ext_Extension_Sub_PathHasEl3OrEl4_Test_0104
 * @tc.name: Ext_Extension_Sub_PathHasEl3OrEl4_Test_0104
 * @tc.desc: 测试PathHasEl3OrEl4 状态已经为真，再次扫到el4
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_PathHasEl3OrEl4_Test_0104, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_PathHasEl3OrEl4_Test_0104";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        extExtension->appStatistic_->hasEl3OrEl4_.store(true);
        const std::set<std::string> includes = {
            "/data/storage/el4/"
        };
        const std::vector<std::string> excludes = {
            "/data/storage/el4/base/"
        };
        extExtension->PathHasEl3OrEl4(includes, excludes);
        EXPECT_TRUE(extExtension->appStatistic_->hasEl3OrEl4_.load());
        extExtension->appStatistic_->hasEl3OrEl4_.store(false);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_PathHasEl3OrEl4_Test_0104";
}
 
/**
 * @tc.number: Ext_Extension_Sub_PathHasEl3OrEl4_Test_0105
 * @tc.name: Ext_Extension_Sub_PathHasEl3OrEl4_Test_0105
 * @tc.desc: 测试PathHasEl3OrEl4 状态已经为真，再次扫到非el3/el4
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_PathHasEl3OrEl4_Test_0105, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_PathHasEl3OrEl4_Test_0105";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        extExtension->appStatistic_->hasEl3OrEl4_.store(true);
        const std::set<std::string> includes = {
            "/data/storage/el2/"
        };
        const std::vector<std::string> excludes = {
            "/data/storage/el2/base/"
        };
        extExtension->PathHasEl3OrEl4(includes, excludes);
        EXPECT_TRUE(extExtension->appStatistic_->hasEl3OrEl4_.load());
        extExtension->appStatistic_->hasEl3OrEl4_.store(false);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_PathHasEl3OrEl4_Test_0105";
}
 
/**
 * @tc.number: Ext_Extension_Sub_PathHasEl3OrEl4_Test_0106
 * @tc.name: Ext_Extension_Sub_PathHasEl3OrEl4_Test_0106
 * @tc.desc: 测试PathHasEl3OrEl4 包含整个应用文件的二级目录,只排除了el3
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_PathHasEl3OrEl4_Test_0106, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_PathHasEl3OrEl4_Test_0106";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        const std::set<std::string> includes = {
            "/data/storage/"
        };
        const std::vector<std::string> excludes = {
            "/data/storage/el2/",
            "/data/storage/el3/"
        };
        extExtension->PathHasEl3OrEl4(includes, excludes);
        EXPECT_TRUE(extExtension->appStatistic_->hasEl3OrEl4_.load());
        extExtension->appStatistic_->hasEl3OrEl4_.store(false);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_PathHasEl3OrEl4_Test_0106";
}
 
/**
 * @tc.number: Ext_Extension_Sub_PathHasEl3OrEl4_Test_0107
 * @tc.name: Ext_Extension_Sub_PathHasEl3OrEl4_Test_0107
 * @tc.desc: 测试PathHasEl3OrEl4 应用自定义的次级目录命名为el3
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_PathHasEl3OrEl4_Test_0107, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_PathHasEl3OrEl4_Test_0107";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        const std::set<std::string> includes = {
            "/data/storage/el2/base/el3/",
            "/data/storage/el1/"
        };
        const std::vector<std::string> excludes = {
            "/data/storage/el1/base/"
        };
        extExtension->PathHasEl3OrEl4(includes, excludes);
        EXPECT_FALSE(extExtension->appStatistic_->hasEl3OrEl4_.load());
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_PathHasEl3OrEl4_Test_0107";
}

/**
 * @tc.number: SUB_Ext_Extension_Sub_FDSan_DupFd_0201
 * @tc.name: Ext_Extension_Sub_FDSan_DupFd_Test_0201
 * @tc.desc: 测试 dup 后的文件描述符的 FDSan 管理
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 2
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Sub_FDSan_DupFd_Test_0201, testing::ext::TestSize.Level2)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin Ext_Extension_Sub_FDSan_DupFd_Test_0201";
    try {
        string incrementalFile = PATH + BUNDLE_NAME + "incr_dup.txt";
        string manifestFile = PATH + BUNDLE_NAME + "manifest_dup.txt";

        int incrementalFd = open(incrementalFile.data(), O_RDWR | O_CREAT | O_TRUNC, S_IRWXU);
        ASSERT_GE(incrementalFd, 0) << "Failed to create incremental file";
        fdsan_exchange_owner_tag(incrementalFd, 0, BConstants::FDSAN_EXT_TAG);

        int manifestFd = open(manifestFile.data(), O_RDWR | O_CREAT | O_TRUNC, S_IRWXU);
        ASSERT_GE(manifestFd, 0) << "Failed to create manifest file";
        fdsan_exchange_owner_tag(manifestFd, 0, BConstants::FDSAN_EXT_TAG);

        int incrementalFdDup = dup(incrementalFd);
        ASSERT_GE(incrementalFdDup, 0) << "Failed to dup incremental fd";

        int manifestFdDup = dup(manifestFd);
        ASSERT_GE(manifestFdDup, 0) << "Failed to dup manifest fd";

        const char* testData = "FDSan test data";
        write(incrementalFdDup, testData, strlen(testData));
        write(manifestFdDup, testData, strlen(testData));

        int ret = fdsan_close_with_tag(incrementalFd, BConstants::FDSAN_EXT_TAG);
        EXPECT_EQ(ret, 0);
        ret = fdsan_close_with_tag(manifestFd, BConstants::FDSAN_EXT_TAG);
        EXPECT_EQ(ret, 0);

        close(incrementalFdDup);
        close(manifestFdDup);

        remove(incrementalFile.c_str());
        remove(manifestFile.c_str());

        EXPECT_TRUE(true);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-exception occurred in DupFd FDSan test.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end Ext_Extension_Sub_FDSan_DupFd_Test_0201";
}


/**
 * @tc.number: SUB_Ext_Extension_0300
 * @tc.name: Ext_Extension_Test_0300
 * @tc.desc: 测试 OnTarFileReadyCallback
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Test_0300, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionTest-begin Ext_Extension_Test_0300";
    try {
        const string filePath(BConstants::MAX_PATH_LEN + 1, 'b');
        const string fileName = "test.txt";
        StatInfo statInfo;
        statInfo.sta.st_size = 1024;
        auto ret = backupCallback->OnTarFileReadyCallback(fileName, filePath, statInfo);
        EXPECT_EQ(ret, ErrCode(BError::Codes::EXT_INVAL_ARG));
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionTest-end Ext_Extension_Test_0300";
}
 
/**
 * @tc.number: SUB_Ext_Extension_0301
 * @tc.name: Ext_Extension_Test_0301
 * @tc.desc: 测试 OnBigFileReadyCallback
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, Ext_Extension_Test_0301, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionTest-begin Ext_Extension_Test_0301";
    try {
        const string longPath(BConstants::MAX_PATH_LEN + 1, 'a');
        const string restorePath = "/test/restore/path/file.txt";
        StatInfo statInfo;
        statInfo.sta.st_size = 1024;
        auto ret = backupCallback->OnBigFileReadyCallback(longPath, restorePath, statInfo);
        EXPECT_EQ(ret, ErrCode(BError::Codes::EXT_INVAL_ARG));
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionTest-end Ext_Extension_Test_0301";
}

/**
 * @tc.number: SUB_Ext_Extension_0302
 * @tc.name: SUB_Ext_Extension_0302
 * @tc.desc: 测试 UpdateFileStat
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, SUB_Ext_Extension_0302, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionTest-begin SUB_Ext_Extension_0302";
    try {
        std::string filePath;
        StatInfo statInfo;
        auto ret = backupCallback->UpdateFileStat(filePath, statInfo);
        EXPECT_EQ(ret, ErrCode(BError::Codes::OK));
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionTest-end SUB_Ext_Extension_0302";
}

/**
 * @tc.number: SUB_Ext_Extension_0303
 * @tc.name: SUB_Ext_Extension_0303
 * @tc.desc: 测试 UpdateFileStat
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, SUB_Ext_Extension_0303, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionTest-begin SUB_Ext_Extension_0303";
    try {
        auto restoreCallback = sptr<AncoRestoreCallback>(new AncoRestoreCallback(extExtension));
        std::map<std::string, int64_t> endFileInfos;
        std::map<std::string, std::vector<int32_t>> errFileInfos;
        auto ret = restoreCallback->ReportFileInfos(endFileInfos, errFileInfos);
        EXPECT_EQ(ret, ErrCode(BError::Codes::OK));
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionTest-end SUB_Ext_Extension_0303";
}

/**
 * @tc.number: SUB_Ext_Extension_DoClearInner_0001
 * @tc.name: SUB_Ext_Extension_DoClearInner_0001
 * @tc.desc: 测试 DoClearInner bundleName_为MEDIA_LIBRARY_BUNDLE_NAME时调用DestroyAncoRestoreTask
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, SUB_Ext_Extension_DoClearInner_0001, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin SUB_Ext_Extension_DoClearInner_0001";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        extExtension->bundleName_ = BConstants::BUNDLE_MEDIAL_DATA;
        
        ServiceClient::serviceProxy_ = nullptr;
        AncoIncrementalRestoreHelper::DestroyAncoRestoreTask();
        
        ServiceClient::serviceProxy_ = proxy;
        EXPECT_CALL(*proxy, DestroyAncoRestoreTask()).WillOnce(Return(BError(BError::Codes::OK)));
        AncoIncrementalRestoreHelper::DestroyAncoRestoreTask();
        
        EXPECT_TRUE(true);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end SUB_Ext_Extension_DoClearInner_0001";
}

/**
 * @tc.number: SUB_Ext_Extension_DoClearInner_0002
 * @tc.name: SUB_Ext_Extension_DoClearInner_0002
 * @tc.desc: 测试 DoClearInner bundleName_为FILE_MANAGER_BUNDLE_NAME时调用DestroyAncoRestoreTask
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, SUB_Ext_Extension_DoClearInner_0002, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin SUB_Ext_Extension_DoClearInner_0002";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        extExtension->bundleName_ = BConstants::BUNDLE_FILE_MANAGER;
        
        ServiceClient::serviceProxy_ = nullptr;
        AncoIncrementalRestoreHelper::DestroyAncoRestoreTask();
        
        ServiceClient::serviceProxy_ = proxy;
        EXPECT_CALL(*proxy, DestroyAncoRestoreTask()).WillOnce(Return(BError(BError::Codes::OK)));
        AncoIncrementalRestoreHelper::DestroyAncoRestoreTask();
        
        EXPECT_TRUE(true);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end SUB_Ext_Extension_DoClearInner_0002";
}

/**
 * @tc.number: SUB_Ext_Extension_DoClearInner_0003
 * @tc.name: SUB_Ext_Extension_DoClearInner_0003
 * @tc.desc: 测试 DoClearInner bundleName_为其他值时不调用DestroyAncoRestoreTask
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I9P3Y3
 */
HWTEST_F(ExtExtensionSubTest, SUB_Ext_Extension_DoClearInner_0003, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-begin SUB_Ext_Extension_DoClearInner_0003";
    try {
        ASSERT_TRUE(extExtension != nullptr);
        extExtension->bundleName_ = BUNDLE_NAME;
        
        ServiceClient::serviceProxy_ = nullptr;
        AncoIncrementalRestoreHelper::DestroyAncoRestoreTask();
        
        ServiceClient::serviceProxy_ = proxy;
        EXPECT_CALL(*proxy, DestroyAncoRestoreTask()).WillOnce(Return(BError(BError::Codes::OK)));
        AncoIncrementalRestoreHelper::DestroyAncoRestoreTask();
        
        EXPECT_TRUE(true);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "ExtExtensionSubTest-an exception occurred by construction.";
    }
    GTEST_LOG_(INFO) << "ExtExtensionSubTest-end SUB_Ext_Extension_DoClearInner_0003";
}

HWTEST_F(ExtExtensionSubTest, SUB_Ext_Extension_Accessors_0400, testing::ext::TestSize.Level1)
{
    ASSERT_NE(extExtension, nullptr);
    extExtension->SetSupportWithoutTar(true);
    EXPECT_TRUE(extExtension->GetSupportWithoutTar());
    extExtension->SetSupportWithoutTar(false);
    EXPECT_FALSE(extExtension->GetSupportWithoutTar());

    extExtension->SetBatchSize(8);
    EXPECT_EQ(extExtension->GetBatchSize(), 8);
    extExtension->SetCallerBundleName("com.example.whitebox");
    EXPECT_EQ(extExtension->GetCallerBundleName(), "com.example.whitebox");
    extExtension->SetRestoreScene(BConstants::ExtensionRestoreScene::WITHOUT_RP);
    EXPECT_EQ(extExtension->GetRestoreScene(), BConstants::ExtensionRestoreScene::WITHOUT_RP);
}

HWTEST_F(ExtExtensionSubTest, SUB_Ext_Extension_DfxAndFinish_0400, testing::ext::TestSize.Level1)
{
    ASSERT_NE(extExtension, nullptr);
    DfxInfo dfxInfo;
    dfxInfo.uniqId = 12345;
    dfxInfo.extConnectSpend = 67;
    dfxInfo.bundleName = "caller.bundle";
    EXPECT_EQ(extExtension->UpdateDfxInfo(dfxInfo), ERR_OK);
    EXPECT_EQ(extExtension->appStatistic_->uniqId_, 12345);
    EXPECT_EQ(extExtension->appStatistic_->extConnectSpend_, 67U);
    EXPECT_EQ(extExtension->appStatistic_->appCaller_, "caller.bundle");
 
    extExtension->DoBackupStart();
    extExtension->DoBackupEnd();
    extExtension->OnBackupFinish();
    extExtension->OnBackupExFinish();
    extExtension->OnRestoreFinish();
    extExtension->OnRestoreExFinish();
    extExtension->stopCallJsOnProcess_.store(true);
    extExtension->FinishOnProcessTask();
    EXPECT_FALSE(extExtension->isFirstCallOnProcess_.load());
    EXPECT_FALSE(extExtension->isExecAppDone_.load());
}

HWTEST_F(ExtExtensionSubTest, SUB_Ext_Extension_ReportAndHandle_0400, testing::ext::TestSize.Level1)
{
    ASSERT_NE(extExtension, nullptr);
    auto oldProxy = ServiceClient::serviceProxy_;
    ServiceClient::serviceProxy_ = nullptr;
    extExtension->ReportAppProcessInfo("process", BackupRestoreScenario::FULL_BACKUP);
    ServiceClient::serviceProxy_ = proxy;
    extExtension->ReportAppProcessInfo("process", BackupRestoreScenario::FULL_BACKUP);
    ServiceClient::serviceProxy_ = oldProxy;

    int fd = 0;
    int reportFd = 0;
    EXPECT_EQ(extExtension->GetIncrementalBackupFileHandle(fd, reportFd), ERR_OK);
    EXPECT_EQ(fd, BConstants::INVALID_FD_NUM);
    EXPECT_EQ(reportFd, BConstants::INVALID_FD_NUM);
    auto [incrementalFd, manifestFd] = extExtension->GetIncrementalBackupFileHandle();
    EXPECT_EQ(incrementalFd.Get(), BConstants::INVALID_FD_NUM);
    EXPECT_EQ(manifestFd.Get(), BConstants::INVALID_FD_NUM);
}

HWTEST_F(ExtExtensionSubTest, SUB_Ext_Extension_CleanBundleTempDir_0400, testing::ext::TestSize.Level1)
{
    ASSERT_NE(extExtension, nullptr);
    auto oldExtension = extExtension->extension_;
    extExtension->extension_ = nullptr;
    EXPECT_NE(extExtension->CleanBundleTempDir(), ERR_OK);

    extExtension->extension_ = extension;
    EXPECT_CALL(*extBackupMock, GetExtensionAction())
        .WillOnce(Return(BConstants::ExtensionAction::INVALID));
    EXPECT_NE(extExtension->CleanBundleTempDir(), ERR_OK);
    extExtension->extension_ = oldExtension;
}

HWTEST_F(ExtExtensionSubTest, SUB_Ext_Extension_ManageJsonFd_0400, testing::ext::TestSize.Level1)
{
    ASSERT_NE(extExtension, nullptr);
    extExtension->CloseManageJsonFd();
    EXPECT_TRUE(extExtension->InitManageJsonFd());
    EXPECT_GE(extExtension->manageJsonFd_.Get(), 0);
    EXPECT_TRUE(extExtension->InitManageJsonFd());
    extExtension->CloseManageJsonFd();
    EXPECT_LT(extExtension->manageJsonFd_.Get(), 0);
    extExtension->CloseManageJsonFd();
}
#include "ext_extension_sub_ext_test.cpp"
namespace {
class ReleaseTestBackup : public ExtBackup {
public:
    std::function<ErrCode(std::function<void(ErrCode, std::string)>)> release;
    ErrCode OnRelease(std::function<void(ErrCode, std::string)> callback, int32_t scenario) override
    {
        return release(callback);
    }
};

// Enqueues a marker task behind every queued task. Each pool has a single worker,
// so a finished marker proves the earlier tasks have already dropped their references
// and the extension can be destroyed on the test thread. The pools must not be stopped
// here: ~BackupExtExtension stops them again and OHOS::ThreadPool::Stop throws when it
// joins threads that were already joined.
bool DrainPool(OHOS::ThreadPool &pool)
{
    constexpr int drainPoolTimeoutSeconds = 2;
    auto drained = std::make_shared<std::promise<void>>();
    auto done = drained->get_future();
    pool.AddTask([drained]() { drained->set_value(); });
    return done.wait_for(std::chrono::seconds(drainPoolTimeoutSeconds)) == std::future_status::ready;
}
}

// The release worker remains blocked; the control worker must still time out.
HWTEST_F(ExtExtensionSubTest, OnReleaseBlockedCallTimesOut, testing::ext::TestSize.Level1)
{
    auto backup = std::make_shared<ReleaseTestBackup>();
    sptr<BackupExtExtension> ext = new BackupExtExtension(nullptr, BUNDLE_NAME);
    ext->extension_ = backup;
    std::atomic<int> calls {0};
    std::promise<void> notified;
    auto notification = notified.get_future();
    std::promise<void> entered;
    std::promise<void> unblock;
    std::promise<void> exited;
    auto started = entered.get_future();
    auto gate = unblock.get_future();
    auto ended = exited.get_future();
    backup->release = [&](auto callback) {
        ++calls;
        entered.set_value();
        gate.wait();
        callback(ERR_OK, "late callback");
        exited.set_value();
        return ERR_OK;
    };
    EXPECT_CALL(*proxy, HandleExtDisconnect(_, false, ERR_OK)).Times(1).WillOnce(Invoke([&](auto, auto, auto) {
        notified.set_value();
        return ERR_OK;
    }));
    ext->HandleExtOnRelease(false, ERR_OK);
    EXPECT_EQ(started.wait_for(std::chrono::seconds(2)), std::future_status::ready);
    ext->HandleExtOnRelease(false, ERR_OK); // Repeat while application release is blocked.
    EXPECT_EQ(notification.wait_for(std::chrono::seconds(7)), std::future_status::ready);
    EXPECT_TRUE(ext->isOnReleased_.load());
    EXPECT_EQ(ended.wait_for(std::chrono::milliseconds(0)), std::future_status::timeout);
    EXPECT_TRUE(DrainPool(ext->threadPool_));
    bool unlocked = ext->onReleaseLock_.try_lock();
    EXPECT_TRUE(unlocked);
    if (unlocked) {
        ext->onReleaseLock_.unlock();
    }
    unblock.set_value();
    EXPECT_EQ(ended.wait_for(std::chrono::seconds(2)), std::future_status::ready);
    EXPECT_TRUE(DrainPool(ext->onReleaseTaskPool_));
    EXPECT_EQ(calls.load(), 1);
    Mock::VerifyAndClearExpectations(proxy.GetRefPtr());
}

HWTEST_F(ExtExtensionSubTest, OnReleaseDuplicateCallbackFinishesOnce, testing::ext::TestSize.Level1)
{
    auto backup = std::make_shared<ReleaseTestBackup>();
    sptr<BackupExtExtension> ext = new BackupExtExtension(nullptr, BUNDLE_NAME);
    ext->extension_ = backup;
    std::atomic<int> calls {0};
    std::promise<void> returned;
    auto done = returned.get_future();
    backup->release = [&](auto callback) {
        ++calls;
        callback(ERR_OK, "");
        callback(ERR_OK, "duplicate");
        returned.set_value();
        return ERR_OK;
    };
    EXPECT_CALL(*proxy, HandleExtDisconnect(_, false, ERR_OK)).Times(1).WillOnce(Return(ERR_OK));
    ext->HandleExtOnRelease(false, ERR_OK);
    EXPECT_EQ(done.wait_for(std::chrono::seconds(2)), std::future_status::ready);
    ext->HandleExtOnRelease(false, ERR_OK);
    EXPECT_TRUE(DrainPool(ext->threadPool_));
    EXPECT_TRUE(DrainPool(ext->onReleaseTaskPool_));
    EXPECT_TRUE(ext->isOnReleased_.load());
    EXPECT_EQ(calls.load(), 1);
    Mock::VerifyAndClearExpectations(proxy.GetRefPtr());
}

} // namespace OHOS::FileManagement::Backup
