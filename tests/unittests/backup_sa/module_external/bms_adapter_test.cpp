/*)
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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
#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <vector>

#include "b_jsonutil_mock.h"
#include "b_sa_utils_mock.h"
#include "if_system_ability_manager.h"
#include "iremote_stub.h"
#include "iservice_registry.h"
#include "module_external/bms_adapter.h"

namespace OHOS {
using namespace std;
using namespace testing;
using namespace FileManagement::Backup;

const string HAP_CODE_PATH = "1";
const string LINUX_HAP_CODE_PATH = "2";
const string BUNDLE_NAME = "com.example.app2backup";
const int32_t USER_ID = 100;

class SystemAbilityManagerMock : public ISystemAbilityManager {
public:
    MOCK_METHOD((sptr<IRemoteObject>), AsObject, ());
    MOCK_METHOD((std::vector<std::u16string>), ListSystemAbilities, (unsigned int));
    MOCK_METHOD((sptr<IRemoteObject>), GetSystemAbility, (int32_t));
    MOCK_METHOD((sptr<IRemoteObject>), CheckSystemAbility, (int32_t));
    MOCK_METHOD(int32_t, RemoveSystemAbility, (int32_t));
    MOCK_METHOD(int32_t, SubscribeSystemAbility, (int32_t, (const sptr<ISystemAbilityStatusChange>&)));
    MOCK_METHOD(int32_t, UnSubscribeSystemAbility, (int32_t, (const sptr<ISystemAbilityStatusChange>&)));
    MOCK_METHOD((sptr<IRemoteObject>), GetSystemAbility, (int32_t, const std::string&));
    MOCK_METHOD(sptr<IRemoteObject>, CheckSystemAbility, (int32_t, const std::string&));
    MOCK_METHOD(int32_t, AddOnDemandSystemAbilityInfo, (int32_t, const std::u16string&));
    MOCK_METHOD((sptr<IRemoteObject>), CheckSystemAbility, (int32_t, bool&));
    MOCK_METHOD(int32_t, AddSystemAbility, (int32_t, (const sptr<IRemoteObject>&), const SAExtraProp&));
    MOCK_METHOD(int32_t, AddSystemProcess, (const std::u16string&, (const sptr<IRemoteObject>&)));
    MOCK_METHOD((sptr<IRemoteObject>), LoadSystemAbility, (int32_t, int32_t));
    MOCK_METHOD(int32_t, LoadSystemAbility, (int32_t, (const sptr<ISystemAbilityLoadCallback>&)));
    MOCK_METHOD(int32_t, LoadSystemAbility, (int32_t, const std::string&, (const sptr<ISystemAbilityLoadCallback>&)));
    MOCK_METHOD(int32_t, UnloadSystemAbility, (int32_t));
    MOCK_METHOD(int32_t, CancelUnloadSystemAbility, (int32_t));
    MOCK_METHOD(int32_t, UnloadAllIdleSystemAbility, ());
    MOCK_METHOD(int32_t, GetSystemProcessInfo, (int32_t, SystemProcessInfo&));
    MOCK_METHOD(int32_t, GetRunningSystemProcess, (std::list<SystemProcessInfo>&));
    MOCK_METHOD(int32_t, SubscribeSystemProcess, (const sptr<ISystemProcessStatusChange>&));
    MOCK_METHOD(int32_t, SendStrategy, (int32_t, (std::vector<int32_t>&), int32_t, std::string&));
    MOCK_METHOD(int32_t, UnSubscribeSystemProcess, (const sptr<ISystemProcessStatusChange>&));
    MOCK_METHOD(int32_t, GetOnDemandReasonExtraData, (int64_t, MessageParcel&));
    MOCK_METHOD(int32_t, GetOnDemandPolicy, (int32_t, OnDemandPolicyType, (std::vector<SystemAbilityOnDemandEvent>&)));
    MOCK_METHOD(int32_t, UpdateOnDemandPolicy, (int32_t, OnDemandPolicyType,
        (const std::vector<SystemAbilityOnDemandEvent>&)));
    MOCK_METHOD(int32_t, GetOnDemandSystemAbilityIds, (std::vector<int32_t>&));
    MOCK_METHOD(int32_t, GetExtensionSaIds, (const std::string&, std::vector<int32_t>&));
    MOCK_METHOD(int32_t, GetExtensionRunningSaList, (const std::string&, (std::vector<sptr<IRemoteObject>>&)));
    MOCK_METHOD(int32_t, GetRunningSaExtensionInfoList, (const std::string&, (std::vector<SaExtensionInfo>&)));
    MOCK_METHOD(int32_t, GetCommonEventExtraDataIdlist, (int32_t, (std::vector<int64_t>&), const std::string&));
};

class BundleMgrMock : public IRemoteStub<AppExecFwk::IBundleMgr> {
public:
    MOCK_METHOD((sptr<IRemoteObject>), AsObject, ());
    MOCK_METHOD(bool, GetBundleInfos, (const AppExecFwk::BundleFlag, (std::vector<AppExecFwk::BundleInfo>&), int32_t));
    MOCK_METHOD(ErrCode, GetCloneBundleInfo, (const std::string&, int32_t, int32_t, AppExecFwk::BundleInfo&, int32_t));
};

class BmsAdapterTest : public testing::Test {
public:
    static void SetUpTestCase(void);
    static void TearDownTestCase();
    void SetUp() override {};
    void TearDown() override {};
public:
    static inline sptr<BundleMgrMock> bms = nullptr;
    static inline sptr<SystemAbilityManagerMock> sam = nullptr;
    static inline shared_ptr<SAUtilsMock> saUtils = nullptr;
    static inline shared_ptr<BJsonUtilMock> jsonUtil = nullptr;
};

void BmsAdapterTest::SetUpTestCase()
{
    sam = sptr<SystemAbilityManagerMock>(new SystemAbilityManagerMock());
    bms = sptr<BundleMgrMock>(new BundleMgrMock());
    saUtils = make_shared<SAUtilsMock>();
    SAUtilsMock::utils = saUtils;
    jsonUtil = make_shared<BJsonUtilMock>();
    BJsonUtilMock::jsonUtil = jsonUtil;
}

void BmsAdapterTest::TearDownTestCase()
{
    bms = nullptr;
    sam = nullptr;
    SAUtilsMock::utils = nullptr;
    saUtils = nullptr;
    BJsonUtilMock::jsonUtil = nullptr;
    jsonUtil = nullptr;
}

sptr<ISystemAbilityManager> SystemAbilityManagerClient::GetSystemAbilityManager()
{
    return BmsAdapterTest::sam;
}

/**
 * @tc.number: SUB_bms_adapter_GetBundleInfosForLocalCapabilities_test_0100
 * @tc.name: SUB_bms_adapter_GetBundleInfosForLocalCapabilities_test_0100
 * @tc.desc: 测试 GetBundleInfosForLocalCapabilities 接口
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: issuesI9KPRL
 */
HWTEST_F(BmsAdapterTest, SUB_bms_adapter_GetBundleInfosForLocalCapabilities_test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BmsAdapterTest-begin SUB_bms_adapter_GetBundleInfosForLocalCapabilities_test_0100";
    try {
        EXPECT_CALL(*sam, GetSystemAbility(_)).WillOnce(Return(bms));
        EXPECT_CALL(*bms, GetBundleInfos(_, _, _)).WillOnce(Return(false));
        auto bundleInfo = BundleMgrAdapter::GetBundleInfosForLocalCapabilities(100);
        EXPECT_EQ(bundleInfo.size(), 0);

        AppExecFwk::BundleInfo info;
        std::vector<AppExecFwk::BundleInfo> infos;
        info.applicationInfo.codePath = HAP_CODE_PATH;
        infos.emplace_back(info);
        info.applicationInfo.codePath = LINUX_HAP_CODE_PATH;
        infos.emplace_back(info);
        info.applicationInfo.codePath = "5";
        info.appIndex = 1;
        infos.emplace_back(info);
        EXPECT_CALL(*sam, GetSystemAbility(_)).WillOnce(Return(bms)).WillOnce(Return(bms));
        EXPECT_CALL(*bms, GetBundleInfos(_, _, _)).WillOnce(DoAll(SetArgReferee<1>(infos), Return(true)));
        EXPECT_CALL(*bms, GetCloneBundleInfo(_, _, _, _, _)).WillOnce(Return(1));
        EXPECT_CALL(*sam, GetExtensionSaIds(_, _)).WillOnce(Return(0));
        bundleInfo = BundleMgrAdapter::GetBundleInfosForLocalCapabilities(100);
        EXPECT_EQ(bundleInfo.size(), 0);

        infos.clear();
        info.applicationInfo.codePath = "5";
        info.appIndex = 0;
        infos.emplace_back(info);
        EXPECT_CALL(*sam, GetSystemAbility(_)).WillOnce(Return(bms)).WillOnce(Return(bms));
        EXPECT_CALL(*bms, GetBundleInfos(_, _, _)).WillOnce(DoAll(SetArgReferee<1>(infos), Return(true)));
        EXPECT_CALL(*sam, GetExtensionSaIds(_, _)).WillOnce(Return(0));
        bundleInfo = BundleMgrAdapter::GetBundleInfosForLocalCapabilities(100);
        EXPECT_EQ(bundleInfo.size(), 0);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "BmsAdapterTest-an exception occurred by GetBundleInfosForLocalCapabilities.";
    }
    GTEST_LOG_(INFO) << "BmsAdapterTest-end SUB_bms_adapter_GetBundleInfosForLocalCapabilities_test_0100";
}

/**
 * @tc.number: SUB_bms_adapter_GetBundleInfosForIndex_test_0100
 * @tc.name: SUB_bms_adapter_GetBundleInfosForIndex_test_0100
 * @tc.desc: 测试 GetBundleInfosForIndex 接口
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: issuesI9KPRL
 */
HWTEST_F(BmsAdapterTest, SUB_bms_adapter_GetBundleInfosForIndex_test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BmsAdapterTest-begin SUB_bms_adapter_GetBundleInfosForIndex_test_0100";
    try {
        vector<string> bundleNames;
        bundleNames.emplace_back("bundleName");
        EXPECT_CALL(*sam, GetSystemAbility(_)).WillOnce(Return(bms));
        EXPECT_CALL(*bms, GetCloneBundleInfo(_, _, _, _, _)).WillOnce(Return(1));
        auto bundleInfo = BundleMgrAdapter::GetBundleInfosForIndex(bundleNames, 100);
        EXPECT_EQ(bundleInfo.size(), 0);

        AppExecFwk::BundleInfo info;
        info.applicationInfo.codePath = "5";
        EXPECT_CALL(*sam, GetSystemAbility(_)).WillOnce(Return(bms));
        EXPECT_CALL(*bms, GetCloneBundleInfo(_, _, _, _, _)).WillOnce(DoAll(SetArgReferee<3>(info), Return(ERR_OK)));
        bundleInfo = BundleMgrAdapter::GetBundleInfosForIndex(bundleNames, 100);
        EXPECT_EQ(bundleInfo.size(), 0);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "BmsAdapterTest-an exception occurred by GetBundleInfosForIndex.";
    }
    GTEST_LOG_(INFO) << "BmsAdapterTest-end SUB_bms_adapter_GetBundleInfosForIndex_test_0100";
}

/**
 * @tc.number: SUB_bms_adapter_CreatBackupEnv_test_0000
 * @tc.name: SUB_bms_adapter_CreatBackupEnv_test_0000
 * @tc.desc: 测试 CreatBackupEnv 接口
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: issuesI9KPRL
 */
HWTEST_F(BmsAdapterTest, SUB_bms_adapter_CreatBackupEnv_test_0000, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BmsAdapterTest-begin SUB_bms_adapter_CreatBackupEnv_test_0000";
    try {
        std::vector<BIncrementalData> bundleNameList;
        BIncrementalData data;
        data.bundleName = BUNDLE_NAME;
        data.lastIncrementalTime = 0;
        bundleNameList.push_back(data);
        EXPECT_CALL(*sam, GetSystemAbility(_)).WillOnce(Return(bms));
        EXPECT_CALL(*saUtils, IsSABundleName(_)).WillOnce(Return(true));
        BundleMgrAdapter::CreatBackupEnv(bundleNameList, USER_ID);
        EXPECT_TRUE(true);

        BJsonUtil::BundleDetailInfo info;
        EXPECT_CALL(*sam, GetSystemAbility(_)).WillOnce(Return(bms));
        EXPECT_CALL(*saUtils, IsSABundleName(_)).WillOnce(Return(false));
        EXPECT_CALL(*jsonUtil, ParseBundleNameIndexStr(_)).WillOnce(Return(info));
        EXPECT_CALL(*bms, GetCloneBundleInfo(_, _, _, _, _)).WillOnce(Return(1));
        BundleMgrAdapter::CreatBackupEnv(bundleNameList, USER_ID);
        EXPECT_TRUE(true);

        AppExecFwk::BundleInfo bundleInfo;
        bundleInfo.applicationInfo.codePath = "5";
        EXPECT_CALL(*sam, GetSystemAbility(_)).WillOnce(Return(bms));
        EXPECT_CALL(*saUtils, IsSABundleName(_)).WillOnce(Return(false));
        EXPECT_CALL(*jsonUtil, ParseBundleNameIndexStr(_)).WillOnce(Return(info));
        EXPECT_CALL(*bms, GetCloneBundleInfo(_, _, _, _, _))
            .WillOnce(DoAll(SetArgReferee<3>(bundleInfo), Return(ERR_OK)));
        BundleMgrAdapter::CreatBackupEnv(bundleNameList, USER_ID);
        EXPECT_TRUE(true);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "BmsAdapterTest-an exception occurred by CreatBackupEnv.";
    }
    GTEST_LOG_(INFO) << "BmsAdapterTest-end SUB_bms_adapter_CreatBackupEnv_test_0000";
}

/**
 * @tc.number: SUB_bms_adapter_RefreshBundleIncrementalData_test_0000
 * @tc.name: SUB_bms_adapter_RefreshBundleIncrementalData_test_0000
 * @tc.desc: 测试 RefreshBundleIncrementalData 接口
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BmsAdapterTest, SUB_bms_adapter_RefreshBundleIncrementalData_test_0000, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BmsAdapterTest-begin SUB_bms_adapter_RefreshBundleIncrementalData_test_0000";
    try {
        std::vector<BIncrementalData> bundleNameList;
        std::vector<BIncrementalData> outBundleNames;
        BIncrementalData data;
        data.bundleName = BUNDLE_NAME;
        data.lastIncrementalTime = 123;
        bundleNameList.push_back(data);
        string paraBundleName = "noMatchBundle";
        BundleMgrAdapter::RefreshBundleIncrementalData(paraBundleName, outBundleNames, bundleNameList);
        ASSERT_TRUE(!outBundleNames.empty());
        BIncrementalData ret = outBundleNames[0];
        EXPECT_EQ(ret.lastIncrementalTime, 0);
        outBundleNames.clear();

        paraBundleName = BUNDLE_NAME;
        BundleMgrAdapter::RefreshBundleIncrementalData(paraBundleName, outBundleNames, bundleNameList);
        ASSERT_TRUE(!outBundleNames.empty());
        ret = outBundleNames[0];
        EXPECT_EQ(ret.lastIncrementalTime, 123);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "BmsAdapterTest-an exception occurred by RefreshBundleIncrementalData.";
    }
    GTEST_LOG_(INFO) << "BmsAdapterTest-end SUB_bms_adapter_RefreshBundleIncrementalData_test_0000";
}

/**
 * @tc.number: SUB_bms_adapter_GetBundleIndexName_test_0000
 * @tc.name: SUB_bms_adapter_GetBundleIndexName_test_0000
 * @tc.desc: 测试 GetBundleIndexName 接口
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BmsAdapterTest, SUB_bms_adapter_GetBundleIndexName_test_0000, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BmsAdapterTest-begin SUB_bms_adapter_GetBundleIndexName_test_0000";
    try {
        string bundleName = "bundlename:1";
        BJsonUtil::BundleDetailInfo info;
        info.bundleIndex = 0;
        info.bundleName = "bundlename";
        EXPECT_CALL(*jsonUtil, ParseBundleNameIndexStr(_)).WillOnce(Return(info));
        string bundleIdxName = BundleMgrAdapter::GetBundleIndexName(bundleName);
        EXPECT_EQ(bundleIdxName, "bundlename");

        info.bundleIndex = 1;
        EXPECT_CALL(*jsonUtil, ParseBundleNameIndexStr(_)).WillOnce(Return(info));
        bundleIdxName = BundleMgrAdapter::GetBundleIndexName(bundleName);
        EXPECT_NE(bundleIdxName, "bundlename");
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "BmsAdapterTest-an exception occurred by GetBundleIndexName.";
    }
    GTEST_LOG_(INFO) << "BmsAdapterTest-end SUB_bms_adapter_GetBundleIndexName_test_0000";
}

/**
 * @tc.number: SUB_bms_adapter_GetBundleInfosForIncremental_test_0000
 * @tc.name: SUB_bms_adapter_GetBundleInfosForIncremental_test_0000
 * @tc.desc: 测试 GetBundleInfosForIncremental 接口
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BmsAdapterTest, SUB_bms_adapter_GetBundleInfosForIncremental_test_0000, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BmsAdapterTest-begin SUB_bms_adapter_GetBundleInfosForIncremental_test_0000";
    try {
        std::vector<BIncrementalData> bundleNameList;

        BJsonUtil::BundleDetailInfo bundleDetailInfo;
        AppExecFwk::BundleInfo info;
        std::vector<AppExecFwk::BundleInfo> infos;
        info.applicationInfo.codePath = "5";
        info.name = "bundlename";
        info.appIndex = 1;
        infos.emplace_back(info);
        info.appIndex = 0;
        infos.emplace_back(info);
        EXPECT_CALL(*sam, GetSystemAbility(_)).WillOnce(Return(bms)).WillOnce(Return(bms));
        EXPECT_CALL(*bms, GetBundleInfos(_, _, _)).WillOnce(DoAll(SetArgReferee<1>(infos), Return(true)));
        EXPECT_CALL(*jsonUtil, BuildBundleNameIndexInfo(_, _)).WillOnce(Return("bundlename"));
        EXPECT_CALL(*jsonUtil, ParseBundleNameIndexStr(_)).WillOnce(Return(bundleDetailInfo));
        EXPECT_CALL(*bms, GetCloneBundleInfo(_, _, _, _, _)).WillOnce(Return(1));
        EXPECT_CALL(*sam, GetExtensionSaIds(_, _)).WillOnce(Return(0));
        auto bundleInfo = BundleMgrAdapter::GetBundleInfosForIncremental(100, bundleNameList);
        EXPECT_EQ(bundleInfo.size(), 1);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "BmsAdapterTest-an exception occurred by GetBundleInfosForIncremental.";
    }
    GTEST_LOG_(INFO) << "BmsAdapterTest-end SUB_bms_adapter_GetBundleInfosForIncremental_test_0000";
}

/**
 * @tc.number: SUB_bms_adapter_GetUidGidForBundleName_test_0100
 * @tc.name: SUB_bms_adapter_GetUidGidForBundleName_test_0100
 * @tc.desc: 测试 GetUidGidForBundleName 接口
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BmsAdapterTest, SUB_bms_adapter_GetUidGidForBundleName_test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BmsAdapterTest-begin SUB_bms_adapter_GetUidGidForBundleName_test_0100";
    try {
        uid_t uid = 0;
        gid_t gid = 0;
        bool ret = BundleMgrAdapter::GetUidGidForBundleName("", USER_ID, uid, gid);
        EXPECT_FALSE(ret);

        BJsonUtil::BundleDetailInfo bundleDetailInfo;
        bundleDetailInfo.bundleName = BUNDLE_NAME;
        bundleDetailInfo.bundleIndex = 0;
        EXPECT_CALL(*sam, GetSystemAbility(_)).WillOnce(Return(bms));
        EXPECT_CALL(*jsonUtil, ParseBundleNameIndexStr(_)).WillOnce(Return(bundleDetailInfo));
        EXPECT_CALL(*bms, GetCloneBundleInfo(_, _, _, _, _)).WillOnce(Return(1));
        ret = BundleMgrAdapter::GetUidGidForBundleName(BUNDLE_NAME, USER_ID, uid, gid);
        EXPECT_FALSE(ret);

        AppExecFwk::BundleInfo bundleInfo;
        bundleInfo.uid = 20010001;
        bundleInfo.gid = 20010001;
        EXPECT_CALL(*sam, GetSystemAbility(_)).WillOnce(Return(bms));
        EXPECT_CALL(*jsonUtil, ParseBundleNameIndexStr(_)).WillOnce(Return(bundleDetailInfo));
        EXPECT_CALL(*bms, GetCloneBundleInfo(_, _, _, _, _))
            .WillOnce(DoAll(SetArgReferee<3>(bundleInfo), Return(ERR_OK)));
        ret = BundleMgrAdapter::GetUidGidForBundleName(BUNDLE_NAME, USER_ID, uid, gid);
        EXPECT_TRUE(ret);
        EXPECT_EQ(uid, 20010001);
        EXPECT_EQ(gid, 20010001);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "BmsAdapterTest-an exception occurred by GetUidGidForBundleName.";
    }
    GTEST_LOG_(INFO) << "BmsAdapterTest-end SUB_bms_adapter_GetUidGidForBundleName_test_0100";
}

/**
 * @tc.number: SUB_bms_adapter_GetExtName_test_0100
 * @tc.name: SUB_bms_adapter_GetExtName_test_0100
 * @tc.desc: 测试 GetExtName 接口 - GetCloneBundleInfo 失败时抛异常
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BmsAdapterTest, SUB_bms_adapter_GetExtName_test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BmsAdapterTest-begin SUB_bms_adapter_GetExtName_test_0100";
    try {
        BJsonUtil::BundleDetailInfo bundleDetailInfo;
        bundleDetailInfo.bundleName = BUNDLE_NAME;
        bundleDetailInfo.bundleIndex = 0;
        EXPECT_CALL(*sam, GetSystemAbility(_)).WillOnce(Return(bms));
        EXPECT_CALL(*jsonUtil, ParseBundleNameIndexStr(_)).WillOnce(Return(bundleDetailInfo));
        EXPECT_CALL(*bms, GetCloneBundleInfo(_, _, _, _, _)).WillOnce(Return(1));
        bool hasException = false;
        try {
            BundleMgrAdapter::GetExtName(BUNDLE_NAME, USER_ID);
        } catch (...) {
            hasException = true;
        }
        EXPECT_TRUE(hasException);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "BmsAdapterTest-an exception occurred by GetExtName.";
    }
    GTEST_LOG_(INFO) << "BmsAdapterTest-end SUB_bms_adapter_GetExtName_test_0100";
}

/**
 * @tc.number: SUB_bms_adapter_GetExtName_test_0200
 * @tc.name: SUB_bms_adapter_GetExtName_test_0200
 * @tc.desc: 测试 GetExtName 接口 - codePath 为 HAP_CODE_PATH 时返回默认值
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BmsAdapterTest, SUB_bms_adapter_GetExtName_test_0200, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BmsAdapterTest-begin SUB_bms_adapter_GetExtName_test_0200";
    try {
        BJsonUtil::BundleDetailInfo bundleDetailInfo;
        bundleDetailInfo.bundleName = BUNDLE_NAME;
        bundleDetailInfo.bundleIndex = 0;
        AppExecFwk::BundleInfo bundleInfo;
        bundleInfo.applicationInfo.codePath = HAP_CODE_PATH;
        EXPECT_CALL(*sam, GetSystemAbility(_)).WillOnce(Return(bms));
        EXPECT_CALL(*jsonUtil, ParseBundleNameIndexStr(_)).WillOnce(Return(bundleDetailInfo));
        EXPECT_CALL(*bms, GetCloneBundleInfo(_, _, _, _, _))
            .WillOnce(DoAll(SetArgReferee<3>(bundleInfo), Return(ERR_OK)));
        std::string extName = BundleMgrAdapter::GetExtName(BUNDLE_NAME, USER_ID);
        EXPECT_EQ(extName, "BackupExtensionAbility");

        bundleInfo.applicationInfo.codePath = LINUX_HAP_CODE_PATH;
        EXPECT_CALL(*sam, GetSystemAbility(_)).WillOnce(Return(bms));
        EXPECT_CALL(*jsonUtil, ParseBundleNameIndexStr(_)).WillOnce(Return(bundleDetailInfo));
        EXPECT_CALL(*bms, GetCloneBundleInfo(_, _, _, _, _))
            .WillOnce(DoAll(SetArgReferee<3>(bundleInfo), Return(ERR_OK)));
        extName = BundleMgrAdapter::GetExtName(BUNDLE_NAME, USER_ID);
        EXPECT_EQ(extName, "BackupExtensionAbility");
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "BmsAdapterTest-an exception occurred by GetExtName.";
    }
    GTEST_LOG_(INFO) << "BmsAdapterTest-end SUB_bms_adapter_GetExtName_test_0200";
}

/**
 * @tc.number: SUB_bms_adapter_GetExtName_test_0300
 * @tc.name: SUB_bms_adapter_GetExtName_test_0300
 * @tc.desc: 测试 GetExtName 接口 - 找到 BACKUP 类型 extension 时返回 ext.name
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BmsAdapterTest, SUB_bms_adapter_GetExtName_test_0300, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BmsAdapterTest-begin SUB_bms_adapter_GetExtName_test_0300";
    try {
        BJsonUtil::BundleDetailInfo bundleDetailInfo;
        bundleDetailInfo.bundleName = BUNDLE_NAME;
        bundleDetailInfo.bundleIndex = 0;

        AppExecFwk::ExtensionAbilityInfo extInfo;
        extInfo.type = AppExecFwk::ExtensionAbilityType::BACKUP;
        extInfo.name = "MyBackupExtAbility";
        AppExecFwk::HapModuleInfo hapModuleInfo;
        hapModuleInfo.extensionInfos.emplace_back(extInfo);

        AppExecFwk::BundleInfo bundleInfo;
        bundleInfo.applicationInfo.codePath = "normal_path";
        bundleInfo.hapModuleInfos.emplace_back(hapModuleInfo);

        EXPECT_CALL(*sam, GetSystemAbility(_)).WillOnce(Return(bms));
        EXPECT_CALL(*jsonUtil, ParseBundleNameIndexStr(_)).WillOnce(Return(bundleDetailInfo));
        EXPECT_CALL(*bms, GetCloneBundleInfo(_, _, _, _, _))
            .WillOnce(DoAll(SetArgReferee<3>(bundleInfo), Return(ERR_OK)));
        std::string extName = BundleMgrAdapter::GetExtName(BUNDLE_NAME, USER_ID);
        EXPECT_EQ(extName, "MyBackupExtAbility");
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "BmsAdapterTest-an exception occurred by GetExtName.";
    }
    GTEST_LOG_(INFO) << "BmsAdapterTest-end SUB_bms_adapter_GetExtName_test_0300";
}

/**
 * @tc.number: SUB_bms_adapter_GetExtName_test_0400
 * @tc.name: SUB_bms_adapter_GetExtName_test_0400
 * @tc.desc: 测试 GetExtName 接口 - 未找到 BACKUP 类型 extension 时返回默认值
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BmsAdapterTest, SUB_bms_adapter_GetExtName_test_0400, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BmsAdapterTest-begin SUB_bms_adapter_GetExtName_test_0400";
    try {
        BJsonUtil::BundleDetailInfo bundleDetailInfo;
        bundleDetailInfo.bundleName = BUNDLE_NAME;
        bundleDetailInfo.bundleIndex = 0;

        AppExecFwk::ExtensionAbilityInfo extInfo;
        extInfo.type = AppExecFwk::ExtensionAbilityType::FORM;
        extInfo.name = "FormExtAbility";
        AppExecFwk::HapModuleInfo hapModuleInfo;
        hapModuleInfo.extensionInfos.emplace_back(extInfo);

        AppExecFwk::BundleInfo bundleInfo;
        bundleInfo.applicationInfo.codePath = "normal_path";
        bundleInfo.hapModuleInfos.emplace_back(hapModuleInfo);

        EXPECT_CALL(*sam, GetSystemAbility(_)).WillOnce(Return(bms));
        EXPECT_CALL(*jsonUtil, ParseBundleNameIndexStr(_)).WillOnce(Return(bundleDetailInfo));
        EXPECT_CALL(*bms, GetCloneBundleInfo(_, _, _, _, _))
            .WillOnce(DoAll(SetArgReferee<3>(bundleInfo), Return(ERR_OK)));
        std::string extName = BundleMgrAdapter::GetExtName(BUNDLE_NAME, USER_ID);
        EXPECT_EQ(extName, "BackupExtensionAbility");
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "BmsAdapterTest-an exception occurred by GetExtName.";
    }
    GTEST_LOG_(INFO) << "BmsAdapterTest-end SUB_bms_adapter_GetExtName_test_0400";
}

/**
 * @tc.number: SUB_bms_adapter_GetExtName_test_0500
 * @tc.name: SUB_bms_adapter_GetExtName_test_0500
 * @tc.desc: 测试 GetExtName 接口 - 多个 hapModule 时正确找到 BACKUP extension
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BmsAdapterTest, SUB_bms_adapter_GetExtName_test_0500, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BmsAdapterTest-begin SUB_bms_adapter_GetExtName_test_0500";
    try {
        BJsonUtil::BundleDetailInfo bundleDetailInfo;
        bundleDetailInfo.bundleName = BUNDLE_NAME;
        bundleDetailInfo.bundleIndex = 0;

        AppExecFwk::ExtensionAbilityInfo extInfo1;
        extInfo1.type = AppExecFwk::ExtensionAbilityType::FORM;
        extInfo1.name = "FormExtAbility";
        AppExecFwk::HapModuleInfo hapModuleInfo1;
        hapModuleInfo1.extensionInfos.emplace_back(extInfo1);

        AppExecFwk::ExtensionAbilityInfo extInfo2;
        extInfo2.type = AppExecFwk::ExtensionAbilityType::BACKUP;
        extInfo2.name = "SecondModuleBackupExt";
        AppExecFwk::HapModuleInfo hapModuleInfo2;
        hapModuleInfo2.extensionInfos.emplace_back(extInfo2);

        AppExecFwk::BundleInfo bundleInfo;
        bundleInfo.applicationInfo.codePath = "normal_path";
        bundleInfo.hapModuleInfos.emplace_back(hapModuleInfo1);
        bundleInfo.hapModuleInfos.emplace_back(hapModuleInfo2);

        EXPECT_CALL(*sam, GetSystemAbility(_)).WillOnce(Return(bms));
        EXPECT_CALL(*jsonUtil, ParseBundleNameIndexStr(_)).WillOnce(Return(bundleDetailInfo));
        EXPECT_CALL(*bms, GetCloneBundleInfo(_, _, _, _, _))
            .WillOnce(DoAll(SetArgReferee<3>(bundleInfo), Return(ERR_OK)));
        std::string extName = BundleMgrAdapter::GetExtName(BUNDLE_NAME, USER_ID);
        EXPECT_EQ(extName, "SecondModuleBackupExt");
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "BmsAdapterTest-an exception occurred by GetExtName.";
    }
    GTEST_LOG_(INFO) << "BmsAdapterTest-end SUB_bms_adapter_GetExtName_test_0500";
}

/**
 * @tc.number: SUB_bms_adapter_GetExtName_test_0600
 * @tc.name: SUB_bms_adapter_GetExtName_test_0600
 * @tc.desc: 测试 GetExtName 接口 - 克隆应用带 bundleIndex 时正确解析并查询
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BmsAdapterTest, SUB_bms_adapter_GetExtName_test_0600, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BmsAdapterTest-begin SUB_bms_adapter_GetExtName_test_0600";
    try {
        const std::string cloneBundleName = "+clone-1+" + BUNDLE_NAME;
        BJsonUtil::BundleDetailInfo bundleDetailInfo;
        bundleDetailInfo.bundleName = BUNDLE_NAME;
        bundleDetailInfo.bundleIndex = 1;

        AppExecFwk::ExtensionAbilityInfo extInfo;
        extInfo.type = AppExecFwk::ExtensionAbilityType::BACKUP;
        extInfo.name = "CloneBackupExt";
        AppExecFwk::HapModuleInfo hapModuleInfo;
        hapModuleInfo.extensionInfos.emplace_back(extInfo);

        AppExecFwk::BundleInfo bundleInfo;
        bundleInfo.applicationInfo.codePath = "normal_path";
        bundleInfo.hapModuleInfos.emplace_back(hapModuleInfo);

        EXPECT_CALL(*sam, GetSystemAbility(_)).WillOnce(Return(bms));
        EXPECT_CALL(*jsonUtil, ParseBundleNameIndexStr(cloneBundleName)).WillOnce(Return(bundleDetailInfo));
        EXPECT_CALL(*bms, GetCloneBundleInfo(BUNDLE_NAME, _, 1, _, _))
            .WillOnce(DoAll(SetArgReferee<3>(bundleInfo), Return(ERR_OK)));
        std::string extName = BundleMgrAdapter::GetExtName(cloneBundleName, USER_ID);
        EXPECT_EQ(extName, "CloneBackupExt");
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "BmsAdapterTest-an exception occurred by GetExtName.";
    }
    GTEST_LOG_(INFO) << "BmsAdapterTest-end SUB_bms_adapter_GetExtName_test_0600";
}

/**
 * @tc.number: SUB_bms_adapter_GetExtName_test_0700
 * @tc.name: SUB_bms_adapter_GetExtName_test_0700
 * @tc.desc: 测试 GetExtName 接口 - hapModuleInfos 为空时返回默认值
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BmsAdapterTest, SUB_bms_adapter_GetExtName_test_0700, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BmsAdapterTest-begin SUB_bms_adapter_GetExtName_test_0700";
    try {
        BJsonUtil::BundleDetailInfo bundleDetailInfo;
        bundleDetailInfo.bundleName = BUNDLE_NAME;
        bundleDetailInfo.bundleIndex = 0;

        AppExecFwk::BundleInfo bundleInfo;
        bundleInfo.applicationInfo.codePath = "normal_path";
        // hapModuleInfos 为空，不进入循环

        EXPECT_CALL(*sam, GetSystemAbility(_)).WillOnce(Return(bms));
        EXPECT_CALL(*jsonUtil, ParseBundleNameIndexStr(_)).WillOnce(Return(bundleDetailInfo));
        EXPECT_CALL(*bms, GetCloneBundleInfo(_, _, _, _, _))
            .WillOnce(DoAll(SetArgReferee<3>(bundleInfo), Return(ERR_OK)));
        std::string extName = BundleMgrAdapter::GetExtName(BUNDLE_NAME, USER_ID);
        EXPECT_EQ(extName, "BackupExtensionAbility");
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "BmsAdapterTest-an exception occurred by GetExtName.";
    }
    GTEST_LOG_(INFO) << "BmsAdapterTest-end SUB_bms_adapter_GetExtName_test_0700";
}

/**
 * @tc.number: SUB_bms_adapter_GetFullBundleInfos_test_0000
 * @tc.name: SUB_bms_adapter_GetFullBundleInfos_test_0000
 * @tc.desc: 测试 GetFullBundleInfos，覆盖 bms 查询失败与空包名分支
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BmsAdapterTest, SUB_bms_adapter_GetFullBundleInfos_test_0000, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BmsAdapterTest-begin SUB_bms_adapter_GetFullBundleInfos_test_0000";
    try {
        // 1. bms 查询失败，期望返回空列表且不进入信息打印
        EXPECT_CALL(*sam, GetSystemAbility(_)).WillOnce(Return(bms));
        EXPECT_CALL(*bms, GetBundleInfos(_, _, _)).WillOnce(Return(false));
        auto bundleInfos = BundleMgrAdapter::GetFullBundleInfos(USER_ID);
        EXPECT_TRUE(bundleInfos.empty());

        // 2. 查询成功但包名为空，覆盖空包名跳过分支
        std::vector<AppExecFwk::BundleInfo> installedBundles;
        AppExecFwk::BundleInfo emptyNameBundle;
        installedBundles.emplace_back(emptyNameBundle);
        EXPECT_CALL(*sam, GetSystemAbility(_)).WillRepeatedly(Return(bms));
        EXPECT_CALL(*bms, GetBundleInfos(_, _, _))
            .WillOnce(DoAll(SetArgReferee<1>(installedBundles), Return(true)));
        EXPECT_CALL(*sam, GetExtensionSaIds(_, _)).WillOnce(Return(ERR_OK));
        bundleInfos = BundleMgrAdapter::GetFullBundleInfos(USER_ID);
        EXPECT_TRUE(bundleInfos.empty());
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "BmsAdapterTest-an exception occurred by GetFullBundleInfos.";
    }
    GTEST_LOG_(INFO) << "BmsAdapterTest-end SUB_bms_adapter_GetFullBundleInfos_test_0000";
}

/**
 * @tc.number: SUB_bms_adapter_GetFullBundleInfos_test_0100
 * @tc.name: SUB_bms_adapter_GetFullBundleInfos_test_0100
 * @tc.desc: 测试 GetFullBundleInfos 的分类收集，覆盖非鸿蒙应用、双开应用与不支持备份分支
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BmsAdapterTest, SUB_bms_adapter_GetFullBundleInfos_test_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BmsAdapterTest-begin SUB_bms_adapter_GetFullBundleInfos_test_0100";
    try {
        std::vector<AppExecFwk::BundleInfo> installedBundles;
        // 非鸿蒙应用：codePath 为 HAP_CODE_PATH
        AppExecFwk::BundleInfo hapBundle;
        hapBundle.name = "hap.bundle";
        hapBundle.applicationInfo.codePath = HAP_CODE_PATH;
        installedBundles.emplace_back(hapBundle);
        // 非鸿蒙应用：codePath 为 LINUX_HAP_CODE_PATH
        AppExecFwk::BundleInfo linuxHapBundle;
        linuxHapBundle.name = "linux.hap.bundle";
        linuxHapBundle.applicationInfo.codePath = LINUX_HAP_CODE_PATH;
        installedBundles.emplace_back(linuxHapBundle);
        // 双开应用：appIndex 大于 0
        AppExecFwk::BundleInfo twinBundle;
        twinBundle.name = BUNDLE_NAME;
        twinBundle.applicationInfo.codePath = "5";
        twinBundle.appIndex = 1;
        installedBundles.emplace_back(twinBundle);

        BJsonUtil::BundleDetailInfo detailInfo;
        EXPECT_CALL(*sam, GetSystemAbility(_)).WillRepeatedly(Return(bms));
        EXPECT_CALL(*bms, GetBundleInfos(_, _, _))
            .WillOnce(DoAll(SetArgReferee<1>(installedBundles), Return(true)));
        EXPECT_CALL(*jsonUtil, BuildBundleNameIndexInfo(_, _)).WillOnce(Return("twin.index"));
        EXPECT_CALL(*jsonUtil, ParseBundleNameIndexStr(_)).WillOnce(Return(detailInfo));
        EXPECT_CALL(*bms, GetCloneBundleInfo(_, _, _, _, _)).WillOnce(Return(1));
        EXPECT_CALL(*sam, GetExtensionSaIds(_, _)).WillOnce(Return(ERR_OK));
        auto bundleInfos = BundleMgrAdapter::GetFullBundleInfos(USER_ID);
        EXPECT_EQ(bundleInfos.size(), 0);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "BmsAdapterTest-an exception occurred by GetFullBundleInfos classification.";
    }
    GTEST_LOG_(INFO) << "BmsAdapterTest-end SUB_bms_adapter_GetFullBundleInfos_test_0100";
}
} // namespace OHOS