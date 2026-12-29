/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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

#include <cstddef>
#include <cstdio>
#include <functional>
#include <future>
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <vector>

#include "b_error/b_error.h"
#include "b_resources/b_constants.h"
#include "element_name.h"
#include "ext_extension_mock.h"
#include "ipc_object_stub.h"
#include "message_parcel_mock.h"
#include "module_ipc/sa_backup_connection.h"

namespace OHOS::FileManagement::Backup {
using namespace std;
using namespace testing;

namespace {
constexpr int32_t MOCK_LOAD_FAILED = -1;
constexpr int32_t MOCK_SA_ID = 1001;
constexpr const char *MOCK_BUNDLE_NAME = "1001";

class SystemAbilityManagerFake : public ISystemAbilityManager {
public:
    using LoadCallback = sptr<ISystemAbilityLoadCallback>;
    using SaExtensionInfoList = std::vector<ISystemAbilityManager::SaExtensionInfo>;

    sptr<IRemoteObject> AsObject() override { return nullptr; }
    std::vector<std::u16string> ListSystemAbilities(unsigned int) override { return {}; }
    sptr<IRemoteObject> GetSystemAbility(int32_t) override { return nullptr; }
    sptr<IRemoteObject> CheckSystemAbility(int32_t) override { return nullptr; }
    int32_t RemoveSystemAbility(int32_t) override { return 0; }
    int32_t SubscribeSystemAbility(int32_t, const sptr<ISystemAbilityStatusChange> &) override { return 0; }
    int32_t UnSubscribeSystemAbility(int32_t, const sptr<ISystemAbilityStatusChange> &) override { return 0; }
    sptr<IRemoteObject> GetSystemAbility(int32_t, const std::string &) override { return nullptr; }
    sptr<IRemoteObject> CheckSystemAbility(int32_t, const std::string &) override { return nullptr; }
    int32_t AddOnDemandSystemAbilityInfo(int32_t, const std::u16string &) override { return 0; }
    sptr<IRemoteObject> CheckSystemAbility(int32_t, bool &) override { return nullptr; }
    int32_t AddSystemAbility(int32_t, const sptr<IRemoteObject> &, const SAExtraProp &) override { return 0; }
    int32_t AddSystemProcess(const std::u16string &, const sptr<IRemoteObject> &) override { return 0; }
    sptr<IRemoteObject> LoadSystemAbility(int32_t, int32_t) override { return nullptr; }

    int32_t LoadSystemAbility(int32_t systemAbilityId, const LoadCallback &callback) override
    {
        ++loadCount_;
        if (!loadHandler_) {
            return MOCK_LOAD_FAILED;
        }
        return loadHandler_(systemAbilityId, callback);
    }

    int32_t LoadSystemAbility(int32_t, const std::string &, const LoadCallback &) override { return 0; }
    int32_t UnloadSystemAbility(int32_t) override { return 0; }
    int32_t CancelUnloadSystemAbility(int32_t) override { return 0; }
    int32_t UnloadAllIdleSystemAbility() override { return 0; }
    int32_t GetSystemProcessInfo(int32_t, SystemProcessInfo &) override { return 0; }
    int32_t GetRunningSystemProcess(std::list<SystemProcessInfo> &) override { return 0; }
    int32_t SubscribeSystemProcess(const sptr<ISystemProcessStatusChange> &) override { return 0; }
    int32_t SendStrategy(int32_t, std::vector<int32_t> &, int32_t, std::string &) override { return 0; }
    int32_t UnSubscribeSystemProcess(const sptr<ISystemProcessStatusChange> &) override { return 0; }
    int32_t GetExtensionSaIds(const std::string &, std::vector<int32_t> &) override { return 0; }

    int32_t GetExtensionRunningSaList(const std::string &, std::vector<sptr<IRemoteObject>> &) override
    {
        return 0;
    }

    int32_t GetRunningSaExtensionInfoList(const std::string &, SaExtensionInfoList &infoList) override
    {
        if (!runningHandler_) {
            return ERR_OK;
        }
        return runningHandler_(infoList);
    }

    int32_t GetCommonEventExtraDataIdlist(int32_t, std::vector<int64_t> &, const std::string &) override
    {
        return 0;
    }

    int32_t GetOnDemandReasonExtraData(int64_t, MessageParcel &) override { return 0; }

    int32_t GetOnDemandPolicy(int32_t, OnDemandPolicyType,
        std::vector<SystemAbilityOnDemandEvent> &) override
    {
        return 0;
    }

    int32_t UpdateOnDemandPolicy(int32_t, OnDemandPolicyType,
        const std::vector<SystemAbilityOnDemandEvent> &) override
    {
        return 0;
    }

    int32_t GetOnDemandSystemAbilityIds(std::vector<int32_t> &) override { return 0; }

    std::function<int32_t(int32_t, const LoadCallback &)> loadHandler_ = nullptr;
    std::function<int32_t(SaExtensionInfoList &)> runningHandler_ = nullptr;
    int32_t loadCount_ = 0;
};

struct ConnectionCallbackState {
    int32_t connectedCount = 0;
    int32_t diedCount = 0;
};
} // namespace

class SABackupConnectionTest : public testing::Test {
public:
    static void SetUpTestCase(void);
    static void TearDownTestCase();
    void SetUp() override
    {
        samgr_->loadHandler_ = nullptr;
        samgr_->runningHandler_ = nullptr;
        samgr_->loadCount_ = 0;
    }
    void TearDown() override {};
public:
    static inline std::shared_ptr<SABackupConnection> backupCon_ = nullptr;
    static inline shared_ptr<MessageParcelMock> messageParcelMock = nullptr;
    static inline sptr<SystemAbilityManagerFake> samgr_ = nullptr;
    static inline shared_ptr<IfaceCastMock> castMock_ = nullptr;
};

static void CallDied(const std::string &name)
{
    GTEST_LOG_(INFO) << "ServiceReverseProxyTest-CallDied SUCCESS";
}

static void CallConnect(const std::string &name)
{
    GTEST_LOG_(INFO) << "ServiceReverseProxyTest-CallConnect SUCCESS";
}

static void CallBackup(const std::string &name, int fd, const std::string &result, ErrCode err)
{
    GTEST_LOG_(INFO) << "ServiceReverseProxyTest-CallBackup SUCCESS";
}

static void CallRestore(const std::string &name, const std::string &result, ErrCode err)
{
    GTEST_LOG_(INFO) << "ServiceReverseProxyTest-CallRestore SUCCESS";
}

static std::shared_ptr<SABackupConnection> CreateTestConnection(
    const std::shared_ptr<ConnectionCallbackState> &state)
{
    auto onDied = [state](const std::string &) { ++state->diedCount; };
    auto onConnected = [state](const std::string &) { ++state->connectedCount; };
    auto onBackup = [](const std::string &, int, const std::string &, ErrCode) {};
    auto onRestore = [](const std::string &, const std::string &, ErrCode) {};
    return std::make_shared<SABackupConnection>(onDied, onConnected, onBackup, onRestore);
}

static void SetupRunningSAHandler(const std::shared_ptr<bool> &saRunning,
                                  const sptr<IRemoteObject> &processObject)
{
    SABackupConnectionTest::samgr_->runningHandler_ =
        [saRunning, processObject](SystemAbilityManagerFake::SaExtensionInfoList &infoList) -> int32_t {
            if (*saRunning) {
                ISystemAbilityManager::SaExtensionInfo info;
                info.saId = MOCK_SA_ID;
                info.processObj = processObject;
                infoList.push_back(info);
            }
            return ERR_OK;
        };
}

void SABackupConnectionTest::SetUpTestCase()
{
    backupCon_ = std::make_shared<SABackupConnection>(CallDied, CallConnect, CallBackup, CallRestore);
    messageParcelMock = make_shared<MessageParcelMock>();
    MessageParcelMock::messageParcel = messageParcelMock;
    samgr_ = sptr(new SystemAbilityManagerFake());
    castMock_ = make_shared<IfaceCastMock>();
    IfaceCastMock::cast = castMock_;
    EXPECT_CALL(*castMock_, iface_cast(_)).WillRepeatedly(Return(nullptr));
}

void SABackupConnectionTest::TearDownTestCase()
{
    backupCon_ = nullptr;
    MessageParcelMock::messageParcel = nullptr;
    messageParcelMock = nullptr;
    samgr_ = nullptr;
    IfaceCastMock::cast = nullptr;
    castMock_ = nullptr;
}

/**
 * @tc.number: SUB_BackupConnection_LoadBackupSAExt_0100
 * @tc.name: SUB_BackupConnection_LoadBackupSAExt_0100
 * @tc.desc: 测试 LoadBackupSAExt 链接回调接口调用成功
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SABackupConnectionTest, SUB_BackupConnection_LoadBackupSAExt_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SABackupConnectionTest-begin SUB_BackupConnection_LoadBackupSAExt_0100";
    try {
        EXPECT_TRUE(backupCon_->GetBackupSAExtProxy() == nullptr);
        auto res = backupCon_->LoadBackupSAExt();
        EXPECT_NE(res, BError(BError::Codes::OK).GetCode());

        backupCon_->loadAttemptNum_.store(BConstants::BACKUP_SA_LOAD_MAX_ATTEMPTS);
        res = backupCon_->LoadBackupSAExt();
        EXPECT_EQ(res, BError(BError::Codes::SA_EXT_RELOAD_FAIL).GetCode());

        backupCon_->loadAttemptNum_.store(0);
        res = backupCon_->LoadBackupSAExtInner();
        EXPECT_NE(res, BError(BError::Codes::OK).GetCode());
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SABackupConnectionTest-an exception occurred by LoadBackupSAExt.";
    }
    GTEST_LOG_(INFO) << "SABackupConnectionTest-end SUB_BackupConnection_LoadBackupSAExt_0100";
}

/**
 * @tc.number: SUB_BackupConnection_LoadBackupSAExt_0200
 * @tc.name: SUB_BackupConnection_LoadBackupSAExt_0200
 * @tc.desc: 测试拉起SA首次失败后重试一次成功
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(SABackupConnectionTest, SUB_BackupConnection_LoadBackupSAExt_0200, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SABackupConnectionTest-begin SUB_BackupConnection_LoadBackupSAExt_0200";
    try {
        auto state = std::make_shared<ConnectionCallbackState>();
        auto connection = CreateTestConnection(state);
        auto saRunning = std::make_shared<bool>(false);
        sptr<IRemoteObject> remoteObject = sptr(new IPCObjectStub(u"mock_sa"));
        sptr<IRemoteObject> processObject = sptr(new IPCObjectStub(u"mock_process"));
        int32_t loadAttempt = 0;
        samgr_->loadHandler_ = [&loadAttempt, saRunning, remoteObject](int32_t saId,
            const SystemAbilityManagerFake::LoadCallback &callback) -> int32_t {
            ++loadAttempt;
            if (loadAttempt == 1) {
                return MOCK_LOAD_FAILED;
            }
            *saRunning = true;
            callback->OnLoadSystemAbilitySuccess(saId, remoteObject);
            return ERR_OK;
        };
        SetupRunningSAHandler(saRunning, processObject);

        auto res = connection->ConnectBackupSAExt(MOCK_BUNDLE_NAME, BConstants::EXTENSION_BACKUP, "");
        EXPECT_EQ(res, BError(BError::Codes::OK).GetCode());
        EXPECT_EQ(loadAttempt, BConstants::BACKUP_SA_LOAD_MAX_ATTEMPTS);
        EXPECT_EQ(state->connectedCount, 1);
        EXPECT_EQ(state->diedCount, 0);
        EXPECT_TRUE(connection->IsSAExtConnected());
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SABackupConnectionTest-an exception occurred by LoadBackupSAExt retry success.";
    }
    GTEST_LOG_(INFO) << "SABackupConnectionTest-end SUB_BackupConnection_LoadBackupSAExt_0200";
}

/**
 * @tc.number: SUB_BackupConnection_LoadBackupSAExt_0300
 * @tc.name: SUB_BackupConnection_LoadBackupSAExt_0300
 * @tc.desc: 测试拉起SA回调失败后重试一次成功
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(SABackupConnectionTest, SUB_BackupConnection_LoadBackupSAExt_0300, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SABackupConnectionTest-begin SUB_BackupConnection_LoadBackupSAExt_0300";
    try {
        auto state = std::make_shared<ConnectionCallbackState>();
        auto connection = CreateTestConnection(state);
        auto saRunning = std::make_shared<bool>(false);
        sptr<IRemoteObject> remoteObject = sptr(new IPCObjectStub(u"mock_sa"));
        sptr<IRemoteObject> processObject = sptr(new IPCObjectStub(u"mock_process"));
        int32_t loadAttempt = 0;
        samgr_->loadHandler_ = [&loadAttempt, saRunning, remoteObject](int32_t saId,
            const SystemAbilityManagerFake::LoadCallback &callback) -> int32_t {
            ++loadAttempt;
            if (loadAttempt == 1) {
                callback->OnLoadSystemAbilityFail(saId);
                return ERR_OK;
            }
            *saRunning = true;
            callback->OnLoadSystemAbilitySuccess(saId, remoteObject);
            return ERR_OK;
        };
        SetupRunningSAHandler(saRunning, processObject);

        auto res = connection->ConnectBackupSAExt(MOCK_BUNDLE_NAME, BConstants::EXTENSION_BACKUP, "");
        EXPECT_EQ(res, BError(BError::Codes::OK).GetCode());
        EXPECT_EQ(loadAttempt, BConstants::BACKUP_SA_LOAD_MAX_ATTEMPTS);
        EXPECT_EQ(state->connectedCount, 1);
        EXPECT_EQ(state->diedCount, 0);
        EXPECT_TRUE(connection->IsSAExtConnected());
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SABackupConnectionTest-an exception occurred by LoadBackupSAExt callback retry.";
    }
    GTEST_LOG_(INFO) << "SABackupConnectionTest-end SUB_BackupConnection_LoadBackupSAExt_0300";
}

/**
 * @tc.number: SUB_BackupConnection_LoadBackupSAExt_0400
 * @tc.name: SUB_BackupConnection_LoadBackupSAExt_0400
 * @tc.desc: 测试拉起SA重试一次后仍失败
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(SABackupConnectionTest, SUB_BackupConnection_LoadBackupSAExt_0400, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SABackupConnectionTest-begin SUB_BackupConnection_LoadBackupSAExt_0400";
    try {
        auto state = std::make_shared<ConnectionCallbackState>();
        auto connection = CreateTestConnection(state);
        int32_t loadAttempt = 0;
        samgr_->loadHandler_ = [&loadAttempt](int32_t saId,
            const SystemAbilityManagerFake::LoadCallback &callback) -> int32_t {
            ++loadAttempt;
            callback->OnLoadSystemAbilityFail(saId);
            return ERR_OK;
        };

        auto res = connection->ConnectBackupSAExt(MOCK_BUNDLE_NAME, BConstants::EXTENSION_BACKUP, "");
        EXPECT_EQ(res, BError(BError::Codes::SA_EXT_RELOAD_FAIL).GetCode());
        EXPECT_EQ(loadAttempt, BConstants::BACKUP_SA_LOAD_MAX_ATTEMPTS);
        EXPECT_EQ(state->connectedCount, 0);
        EXPECT_EQ(state->diedCount, 1);
        EXPECT_FALSE(connection->IsSAExtConnected());
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SABackupConnectionTest-an exception occurred by LoadBackupSAExt retry exhausted.";
    }
    GTEST_LOG_(INFO) << "SABackupConnectionTest-end SUB_BackupConnection_LoadBackupSAExt_0400";
}

/**
 * @tc.number: SUB_BackupConnection_Call_0100
 * @tc.name: SUB_BackupConnection_Call_0100
 * @tc.desc: 测试 Call 链接回调接口调用成功
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SABackupConnectionTest, SUB_BackupConnection_Call_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SABackupConnectionTest-begin SUB_BackupConnection_Call_0100";
    try {
        auto res = backupCon_->CallBackupSA();
        EXPECT_EQ(res, BError(BError::Codes::OK).GetCode());

        res = backupCon_->CallRestoreSA(UniqueFd(-1));
        EXPECT_EQ(res, BError(BError::Codes::OK).GetCode());
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SABackupConnectionTest-an exception occurred by Call.";
    }
    GTEST_LOG_(INFO) << "SABackupConnectionTest-end SUB_BackupConnection_Call_0100";
}

/**
 * @tc.number: SUB_BackupConnection_InputParaSet_0100
 * @tc.name: SUB_BackupConnection_InputParaSet_0100
 * @tc.desc: 测试 InputParaSet 链接回调接口调用成功
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SABackupConnectionTest, SUB_BackupConnection_InputParaSet_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SABackupConnectionTest-begin SUB_BackupConnection_InputParaSet_0100";
    try {
        MessageParcel data;
        backupCon_->extension_ = BConstants::EXTENSION_BACKUP;
        EXPECT_CALL(*messageParcelMock, WriteString(_)).WillOnce(Return(false));
        auto res = backupCon_->InputParaSet(data);
        EXPECT_FALSE(res);

        EXPECT_CALL(*messageParcelMock, WriteString(_)).WillOnce(Return(true));
        res = backupCon_->InputParaSet(data);
        EXPECT_TRUE(res);

        backupCon_->extension_ = BConstants::EXTENSION_RESTORE;
        EXPECT_CALL(*messageParcelMock, WriteFileDescriptor(_)).WillOnce(Return(false));
        res = backupCon_->InputParaSet(data);
        EXPECT_FALSE(res);

        EXPECT_CALL(*messageParcelMock, WriteFileDescriptor(_)).WillOnce(Return(true));
        EXPECT_CALL(*messageParcelMock, WriteString(_)).WillOnce(Return(false));
        res = backupCon_->InputParaSet(data);
        EXPECT_FALSE(res);

        EXPECT_CALL(*messageParcelMock, WriteFileDescriptor(_)).WillOnce(Return(true));
        EXPECT_CALL(*messageParcelMock, WriteString(_)).WillOnce(Return(true));
        res = backupCon_->InputParaSet(data);
        EXPECT_TRUE(res);

        backupCon_->extension_ = "";
        res = backupCon_->InputParaSet(data);
        EXPECT_FALSE(res);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SABackupConnectionTest-an exception occurred by InputParaSet.";
    }
    GTEST_LOG_(INFO) << "SABackupConnectionTest-end SUB_BackupConnection_InputParaSet_0100";
}

/**
 * @tc.number: SUB_BackupConnection_OutputParaGet_0100
 * @tc.name: SUB_BackupConnection_OutputParaGet_0100
 * @tc.desc: 测试 OutputParaGet 链接回调接口调用成功
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SABackupConnectionTest, SUB_BackupConnection_OutputParaGet_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SABackupConnectionTest-begin SUB_BackupConnection_OutputParaGet_0100";
    try {
        MessageParcel data;
        auto res = backupCon_->OutputParaGet(data);
        EXPECT_TRUE(res);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SABackupConnectionTest-an exception occurred by OutputParaGet.";
    }
    GTEST_LOG_(INFO) << "SABackupConnectionTest-end SUB_BackupConnection_OutputParaGet_0100";
}

/**
 * @tc.number: SUB_BackupConnection_DisconnectBackupSAExt_0100
 * @tc.name: SUB_BackupConnection_DisconnectBackupSAExt_0100
 * @tc.desc: 测试 DisconnectBackupSAExt 链接回调接口调用成功
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SABackupConnectionTest, SUB_BackupConnection_DisconnectBackupSAExt_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SABackupConnectionTest-begin SUB_BackupConnection_DisconnectBackupSAExt_0100";
    try {
        backupCon_->isLoaded_.store(false);
        auto res = backupCon_->DisconnectBackupSAExt();
        EXPECT_EQ(res, BError(BError::Codes::OK).GetCode());

        backupCon_->isLoaded_.store(true);
        backupCon_->isConnected_.store(false);
        res = backupCon_->DisconnectBackupSAExt();
        EXPECT_EQ(res, BError(BError::Codes::OK).GetCode());

        backupCon_->isConnected_.store(true);
        backupCon_->proxy_ = nullptr;
        res = backupCon_->DisconnectBackupSAExt();
        EXPECT_EQ(res, BError(BError::Codes::OK).GetCode());
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SABackupConnectionTest-an exception occurred by DisconnectBackupSAExt.";
    }
    GTEST_LOG_(INFO) << "SABackupConnectionTest-end SUB_BackupConnection_DisconnectBackupSAExt_0100";
}

} // namespace OHOS::FileManagement::Backup

namespace OHOS {
sptr<ISystemAbilityManager> SystemAbilityManagerClient::GetSystemAbilityManager()
{
    return OHOS::FileManagement::Backup::SABackupConnectionTest::samgr_;
}
} // namespace OHOS
