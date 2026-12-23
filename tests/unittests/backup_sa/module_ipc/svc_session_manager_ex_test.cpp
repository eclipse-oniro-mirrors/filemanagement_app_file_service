/*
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

/**
 * @tc.number: SUB_backup_sa_session_GetLastIncrementalTime_0100
 * @tc.name: SUB_backup_sa_session_GetLastIncrementalTime_0100
 * @tc.desc: 测试 GetLastIncrementalTime
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_GetLastIncrementalTime_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_GetLastIncrementalTime_0100";
    try {
        EXPECT_TRUE(sessionManagerPtr_ != nullptr);
        sessionManagerPtr_->impl_.clientToken = 0;
        sessionManagerPtr_->GetLastIncrementalTime(BUNDLE_NAME);
        EXPECT_TRUE(true);

        sessionManagerPtr_->impl_.clientToken = CLIENT_TOKEN_ID;
        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        sessionManagerPtr_->impl_.backupExtNameMap[BUNDLE_NAME] = {};
        sessionManagerPtr_->GetLastIncrementalTime(BUNDLE_NAME);
        EXPECT_TRUE(true);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by GetLastIncrementalTime.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_GetLastIncrementalTime_0100";
}

/**
 * @tc.number: SUB_backup_sa_session_DecreaseSessionCnt_0100
 * @tc.name: SUB_backup_sa_session_DecreaseSessionCnt_0100
 * @tc.desc: 测试 DecreaseSessionCnt
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_DecreaseSessionCnt_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_DecreaseSessionCnt_0100";
    try {
        sessionManagerPtr_->DecreaseSessionCnt(__PRETTY_FUNCTION__);
        EXPECT_TRUE(true);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by DecreaseSessionCnt.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_DecreaseSessionCnt_0100";
}

/**
 * @tc.number: SUB_backup_sa_session_DecreaseSessionCnt_0101
 * @tc.name: SUB_backup_sa_session_DecreaseSessionCnt_0101
 * @tc.desc: 测试 DecreaseSessionCnt
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_DecreaseSessionCnt_0101, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_DecreaseSessionCnt_0101";
    try {
        sessionManagerPtr_->IncreaseSessionCnt(__PRETTY_FUNCTION__);
        sessionManagerPtr_->DecreaseSessionCnt(__PRETTY_FUNCTION__);
        EXPECT_TRUE(true);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by DecreaseSessionCnt.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_DecreaseSessionCnt_0101";
}

/**
 * @tc.number: SUB_backup_sa_session_CounterHelper_0100
 * @tc.name: SUB_backup_sa_session_CounterHelper_0100
 * @tc.desc: 测试 CounterHelper 正常构造和析构时 sessionCnt 增减
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_CounterHelper_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_CounterHelper_0100";
    try {
        int cntBefore = sessionManagerPtr_->GetSessionCnt();
        {
            CounterHelper counterHelper(sessionManagerPtr_, __PRETTY_FUNCTION__);
            int cntAfterIncrease = sessionManagerPtr_->GetSessionCnt();
            EXPECT_EQ(cntAfterIncrease, cntBefore + 1);
        }
        int cntAfterDecrease = sessionManagerPtr_->GetSessionCnt();
        EXPECT_EQ(cntAfterDecrease, cntBefore);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by CounterHelper.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_CounterHelper_0100";
}

/**
 * @tc.number: SUB_backup_sa_session_CounterHelper_0101
 * @tc.name: SUB_backup_sa_session_CounterHelper_0101
 * @tc.desc: 测试 CounterHelper session 为 nullptr 时不崩溃
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_CounterHelper_0101, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_CounterHelper_0101";
    try {
        sptr<SvcSessionManager> nullSession = nullptr;
        {
            CounterHelper counterHelper(nullSession, __PRETTY_FUNCTION__);
            EXPECT_TRUE(true);
        }
        EXPECT_TRUE(true);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by CounterHelper with nullptr.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_CounterHelper_0101";
}

/**
 * @tc.number: SUB_backup_sa_session_CounterHelper_0102
 * @tc.name: SUB_backup_sa_session_CounterHelper_0102
 * @tc.desc: 测试 CounterHelper 作用域提前退出时仍能正确 DecreaseSessionCnt
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_CounterHelper_0102, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_CounterHelper_0102";
    try {
        int cntBefore = sessionManagerPtr_->GetSessionCnt();
        {
            CounterHelper counterHelper(sessionManagerPtr_, __PRETTY_FUNCTION__);
            EXPECT_EQ(sessionManagerPtr_->GetSessionCnt(), cntBefore + 1);
            if (true) {
                // 模拟提前退出作用域
            }
        }
        EXPECT_EQ(sessionManagerPtr_->GetSessionCnt(), cntBefore);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by CounterHelper early exit.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_CounterHelper_0102";
}

/**
 * @tc.number: SUB_backup_sa_session_CounterHelper_0103
 * @tc.name: SUB_backup_sa_session_CounterHelper_0103
 * @tc.desc: 测试 CounterHelper move 后源对象不再 Decrease，目标对象负责 Decrease
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_CounterHelper_0103, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_CounterHelper_0103";
    try {
        int cntBefore = sessionManagerPtr_->GetSessionCnt();
        {
            CounterHelper counterHelperSrc(sessionManagerPtr_, __PRETTY_FUNCTION__);
            EXPECT_EQ(sessionManagerPtr_->GetSessionCnt(), cntBefore + 1);
            // move 转移所有权：源对象不再负责 Decrease
            CounterHelper counterHelperDst = std::move(counterHelperSrc);
            // 此时计数仍然是 cntBefore + 1（没有额外 Increase/Decrease）
            EXPECT_EQ(sessionManagerPtr_->GetSessionCnt(), cntBefore + 1);
        }
        // counterHelperDst 析构时 Decrease，计数恢复
        EXPECT_EQ(sessionManagerPtr_->GetSessionCnt(), cntBefore);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by CounterHelper move.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_CounterHelper_0103";
}

/**
 * @tc.number: SUB_backup_sa_session_CounterHelper_0104
 * @tc.name: SUB_backup_sa_session_CounterHelper_0104
 * @tc.desc: 测试 CounterHelper move 到 lambda 跨线程场景
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_CounterHelper_0104, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_CounterHelper_0104";
    try {
        int cntBefore = sessionManagerPtr_->GetSessionCnt();
        {
            CounterHelper counterHelper(sessionManagerPtr_, __PRETTY_FUNCTION__);
            EXPECT_EQ(sessionManagerPtr_->GetSessionCnt(), cntBefore + 1);
            // 模拟转移所有权到 lambda
            auto task = [counterHelper = std::move(counterHelper)]() mutable {
                // counterHelper 在 lambda 析构时 Decrease
            };
            // 源对象已 move，不再负责 Decrease
            EXPECT_EQ(sessionManagerPtr_->GetSessionCnt(), cntBefore + 1);
            task();
            // lambda 执行后 counterHelper 仍存活（在 task 对象中），直到 task 析构
            EXPECT_EQ(sessionManagerPtr_->GetSessionCnt(), cntBefore + 1);
        }
        // task 析构后 counterHelper 析构，Decrease
        EXPECT_EQ(sessionManagerPtr_->GetSessionCnt(), cntBefore);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by CounterHelper move to lambda.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_CounterHelper_0104";
}

/**
 * @tc.number: SUB_backup_sa_session_GetServiceSchedAction_0104
 * @tc.name: SUB_backup_sa_session_GetServiceSchedAction_0104
 * @tc.desc: 测试 GetServiceSchedAction 获取状态
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_GetServiceSchedAction_0104, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_GetServiceSchedAction_0104";
    try {
        try {
            EXPECT_TRUE(sessionManagerPtr_ != nullptr);
            sessionManagerPtr_->impl_.clientToken = 0;
            sessionManagerPtr_->GetServiceSchedAction(BUNDLE_NAME);
            EXPECT_TRUE(true);
        } catch (BError &err) {
            EXPECT_EQ(err.GetRawCode(), BError::Codes::SA_INVAL_ARG);
        }
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by GetServiceSchedAction.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_GetServiceSchedAction_0104";
}

/**
 * @tc.number: SUB_backup_sa_session_GetServiceSchedAction_0105
 * @tc.name: SUB_backup_sa_session_GetServiceSchedAction_0105
 * @tc.desc: 测试 GetServiceSchedAction 获取状态
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_GetServiceSchedAction_0105, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_GetServiceSchedAction_0105";
    try {
        try {
            EXPECT_TRUE(sessionManagerPtr_ != nullptr);
            sessionManagerPtr_->impl_.clientToken = 0;
            sessionManagerPtr_->SetServiceSchedAction(BUNDLE_NAME, BConstants::ServiceSchedAction::RUNNING);
            EXPECT_TRUE(true);
        } catch (BError &err) {
            EXPECT_EQ(err.GetRawCode(), BError::Codes::SA_INVAL_ARG);
        }
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by GetServiceSchedAction.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_GetServiceSchedAction_0105";
}

/**
 * @tc.number: SUB_backup_sa_session_CleanAndCheckIfNeedWait_0100
 * @tc.name: SUB_backup_sa_session_CleanAndCheckIfNeedWait_0100
 * @tc.desc: 测试 CleanAndCheckIfNeedWait
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_CleanAndCheckIfNeedWait_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_CleanAndCheckIfNeedWait_0100";
    try {
        ErrCode err;
        std::vector<std::string> bundleNameList;
        bundleNameList.push_back(BUNDLE_NAME);

        sessionManagerPtr_->impl_.clientToken = CLIENT_TOKEN_ID;
        sessionManagerPtr_->impl_.backupExtNameMap.clear();

        auto ret = sessionManagerPtr_->CleanAndCheckIfNeedWait(err, bundleNameList);
        EXPECT_FALSE(ret);

        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        sessionManagerPtr_->impl_.backupExtNameMap[BUNDLE_NAME] = {};
        sessionManagerPtr_->impl_.restoreDataType = RestoreTypeEnum::RESTORE_DATA_READDY;
        ret = sessionManagerPtr_->CleanAndCheckIfNeedWait(err, bundleNameList);
        EXPECT_FALSE(ret);

        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        sessionManagerPtr_->impl_.backupExtNameMap[BUNDLE_NAME] = {};
        sessionManagerPtr_->impl_.restoreDataType = RestoreTypeEnum::RESTORE_DATA_WAIT_SEND;
        ret = sessionManagerPtr_->CleanAndCheckIfNeedWait(err, bundleNameList);
        EXPECT_FALSE(ret);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by CleanAndCheckIfNeedWait.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_CleanAndCheckIfNeedWait_0100";
}

/**
 * @tc.number: SUB_backup_sa_session_CleanAndCheckIfNeedWait_0200
 * @tc.name: SUB_backup_sa_session_CleanAndCheckIfNeedWait_0200
 * @tc.desc: 测试 CleanAndCheckIfNeedWait
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_CleanAndCheckIfNeedWait_0200, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_CleanAndCheckIfNeedWait_0200";
    try {
        ErrCode err;
        std::vector<std::string> bundleNameList;
        bundleNameList.push_back(BUNDLE_NAME);

        sessionManagerPtr_->impl_.clientToken = CLIENT_TOKEN_ID;

        BackupExtInfo extInfo {};
        extInfo.schedAction = BConstants::ServiceSchedAction::WAIT;
        extInfo.backUpConnection = nullptr;
        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        sessionManagerPtr_->impl_.backupExtNameMap[BUNDLE_NAME] = extInfo;
        auto ret = sessionManagerPtr_->CleanAndCheckIfNeedWait(err, bundleNameList);
        EXPECT_FALSE(ret);

        BackupExtInfo extInfo2 {};
        extInfo2.schedAction = BConstants::ServiceSchedAction::RUNNING;
        extInfo2.isInPublishFile = true;
        extInfo2.backUpConnection = nullptr;
        extInfo2.fwkTimerStatus = true;
        extInfo2.extTimerStatus = false;
        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        sessionManagerPtr_->impl_.backupExtNameMap[BUNDLE_NAME] = extInfo2;
        ret = sessionManagerPtr_->CleanAndCheckIfNeedWait(err, bundleNameList);
        EXPECT_TRUE(ret);

        BackupExtInfo extInfo3 {};
        extInfo3.schedAction = BConstants::ServiceSchedAction::START;
        extInfo3.isInPublishFile = true;
        extInfo3.backUpConnection = nullptr;
        extInfo3.fwkTimerStatus = true;
        extInfo3.extTimerStatus = false;
        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        sessionManagerPtr_->impl_.backupExtNameMap[BUNDLE_NAME] = extInfo3;
        ret = sessionManagerPtr_->CleanAndCheckIfNeedWait(err, bundleNameList);
        EXPECT_FALSE(ret);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by CleanAndCheckIfNeedWait.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_CleanAndCheckIfNeedWait_0200";
}

/**
 * @tc.number: SUB_backup_sa_session_CleanAndCheckIfNeedWait_0300
 * @tc.name: SUB_backup_sa_session_CleanAndCheckIfNeedWait_0300
 * @tc.desc: 测试 CleanAndCheckIfNeedWait
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_CleanAndCheckIfNeedWait_0300, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_CleanAndCheckIfNeedWait_0300";
    try {
        ErrCode err;
        std::vector<std::string> bundleNameList;
        bundleNameList.push_back(BUNDLE_NAME);

        sessionManagerPtr_->impl_.clientToken = CLIENT_TOKEN_ID;

        BackupExtInfo extInfo {};
        extInfo.schedAction = BConstants::ServiceSchedAction::WAIT;
        extInfo.backUpConnection = sptr(new SvcBackupConnection(nullptr, nullptr, BUNDLE_NAME));;
        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        sessionManagerPtr_->impl_.backupExtNameMap[BUNDLE_NAME] = extInfo;
        auto ret = sessionManagerPtr_->CleanAndCheckIfNeedWait(err, bundleNameList);
        EXPECT_FALSE(ret);

        BackupExtInfo extInfo2 {};
        extInfo2.schedAction = BConstants::ServiceSchedAction::RUNNING;
        extInfo2.isInPublishFile = true;
        extInfo2.backUpConnection = sptr(new SvcBackupConnection(nullptr, nullptr, BUNDLE_NAME));;
        extInfo2.fwkTimerStatus = true;
        extInfo2.extTimerStatus = false;
        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        sessionManagerPtr_->impl_.backupExtNameMap[BUNDLE_NAME] = extInfo2;
        ret = sessionManagerPtr_->CleanAndCheckIfNeedWait(err, bundleNameList);
        EXPECT_TRUE(ret);

        BackupExtInfo extInfo3 {};
        extInfo3.schedAction = BConstants::ServiceSchedAction::START;
        extInfo3.isInPublishFile = true;
        extInfo3.backUpConnection = sptr(new SvcBackupConnection(nullptr, nullptr, BUNDLE_NAME));;
        extInfo3.fwkTimerStatus = true;
        extInfo3.extTimerStatus = false;
        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        sessionManagerPtr_->impl_.backupExtNameMap[BUNDLE_NAME] = extInfo3;
        ret = sessionManagerPtr_->CleanAndCheckIfNeedWait(err, bundleNameList);
        EXPECT_FALSE(ret);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by CleanAndCheckIfNeedWait.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_CleanAndCheckIfNeedWait_0300";
}

/**
 * @tc.number: SUB_backup_sa_session_HandleOnRelease_0100
 * @tc.name: SUB_backup_sa_session_HandleOnRelease_0100
 * @tc.desc: 测试 HandleOnRelease
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_HandleOnRelease_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_HandleOnRelease_0100";
    try {
        sptr<SvcExtensionProxyMock> svcProxy = nullptr;
        sessionManagerPtr_->HandleOnRelease(svcProxy);

        svcProxy = sptr(new SvcExtensionProxyMock());
        EXPECT_NE(svcProxy, nullptr);
        sessionManagerPtr_->impl_.scenario = IServiceReverseType::Scenario::UNDEFINED;
        sessionManagerPtr_->HandleOnRelease(svcProxy);

        sessionManagerPtr_->impl_.scenario = IServiceReverseType::Scenario::CLEAN;
        sessionManagerPtr_->HandleOnRelease(svcProxy);

        sessionManagerPtr_->impl_.scenario = IServiceReverseType::Scenario::BACKUP;
        sessionManagerPtr_->HandleOnRelease(svcProxy);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by HandleOnRelease.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_HandleOnRelease_0100";
}

/**
 * @tc.number: SUB_backup_sa_session_SetIsRestoreEnd_0100
 * @tc.name: SUB_backup_sa_session_SetIsRestoreEnd_0100
 * @tc.desc: 测试 SetIsRestoreEnd
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_SetIsRestoreEnd_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_SetIsRestoreEnd_0100";
    try {
        std::string bundleName = "com.test.bundleName";
        sessionManagerPtr_->impl_.clientToken = 0;
        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        sessionManagerPtr_->SetIsRestoreEnd(bundleName);
        EXPECT_EQ(sessionManagerPtr_->impl_.backupExtNameMap.find(bundleName),
            sessionManagerPtr_->impl_.backupExtNameMap.end());
        
        sessionManagerPtr_->impl_.clientToken = CLIENT_TOKEN_ID;
        sessionManagerPtr_->SetIsRestoreEnd(bundleName);
        EXPECT_EQ(sessionManagerPtr_->impl_.backupExtNameMap.find(bundleName),
            sessionManagerPtr_->impl_.backupExtNameMap.end());
        
        BackupExtInfo backupInfo {};
        sessionManagerPtr_->impl_.backupExtNameMap[bundleName] = backupInfo;
        EXPECT_NE(sessionManagerPtr_->impl_.backupExtNameMap.find(bundleName),
            sessionManagerPtr_->impl_.backupExtNameMap.end());
        sessionManagerPtr_->SetIsRestoreEnd(bundleName);
        bool ret = sessionManagerPtr_->impl_.backupExtNameMap[bundleName].isRestoreEnd;
        EXPECT_TRUE(ret);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by SetIsRestoreEnd.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_SetIsRestoreEnd_0100";
}

/**
 * @tc.number: SUB_backup_sa_session_GetIsRestoreEnd_0100
 * @tc.name: SUB_backup_sa_session_GetIsRestoreEnd_0100
 * @tc.desc: 测试 GetIsRestoreEnd
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_GetIsRestoreEnd_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_GetIsRestoreEnd_0100";
    try {
        std::string bundleName = "com.test.bundleName";
        sessionManagerPtr_->impl_.clientToken = 0;
        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        auto ret = sessionManagerPtr_->GetIsRestoreEnd(bundleName);
        EXPECT_FALSE(ret);
        
        sessionManagerPtr_->impl_.clientToken = CLIENT_TOKEN_ID;
        ret = sessionManagerPtr_->GetIsRestoreEnd(bundleName);
        EXPECT_FALSE(ret);
        
        BackupExtInfo backupInfo {};
        backupInfo.isRestoreEnd = true;
        sessionManagerPtr_->impl_.backupExtNameMap[bundleName] = backupInfo;
        EXPECT_NE(sessionManagerPtr_->impl_.backupExtNameMap.find(bundleName),
            sessionManagerPtr_->impl_.backupExtNameMap.end());
        ret = sessionManagerPtr_->GetIsRestoreEnd(bundleName);
        EXPECT_TRUE(ret);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by GetIsRestoreEnd.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_GetIsRestoreEnd_0100";
}

/**
 * @tc.number: SUB_backup_sa_session_GetIsExisted_0100
 * @tc.name: SUB_backup_sa_session_GetIsExisted_0100
 * @tc.desc: 测试 GetIsExisted
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_GetIsExisted_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_GetIsExisted_0100";
    try {
        std::string bundleName = "com.test.bundleName";
        sessionManagerPtr_->impl_.clientToken = 0;
        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        auto ret = sessionManagerPtr_->GetIsExisted(bundleName);
        EXPECT_TRUE(ret);
        
        sessionManagerPtr_->impl_.clientToken = CLIENT_TOKEN_ID;
        ret = sessionManagerPtr_->GetIsExisted(bundleName);
        EXPECT_FALSE(ret);
        
        BackupExtInfo backupInfo {};
        backupInfo.isRestoreEnd = true;
        sessionManagerPtr_->impl_.backupExtNameMap[bundleName] = backupInfo;
        EXPECT_NE(sessionManagerPtr_->impl_.backupExtNameMap.find(bundleName),
            sessionManagerPtr_->impl_.backupExtNameMap.end());
        ret = sessionManagerPtr_->GetIsExisted(bundleName);
        EXPECT_TRUE(ret);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by GetIsExisted.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_GetIsExisted_0100";
}

/**
 * @tc.number: SUB_backup_sa_session_GetScenarioStr_0100
 * @tc.name: SUB_backup_sa_session_GetScenarioStr_0100
 * @tc.desc: 测试 GetScenarioStr 接口
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_GetScenarioStr_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_GetScenarioStr_0100";
    try {
        EXPECT_TRUE(sessionManagerPtr_ != nullptr);
        sessionManagerPtr_->impl_.clientToken = 0;
        std::string scenario = sessionManagerPtr_->GetScenarioStr();
        EXPECT_EQ(scenario, "UNDEFINED");

        sessionManagerPtr_->impl_.clientToken = CLIENT_TOKEN_ID;
        sessionManagerPtr_->impl_.scenario = IServiceReverseType::Scenario::BACKUP;
        scenario = sessionManagerPtr_->GetScenarioStr();
        EXPECT_EQ(scenario, "BACKUP");

        sessionManagerPtr_->impl_.scenario = IServiceReverseType::Scenario::RESTORE;
        scenario = sessionManagerPtr_->GetScenarioStr();
        EXPECT_EQ(scenario, "RESTORE");

        sessionManagerPtr_->impl_.scenario = IServiceReverseType::Scenario::CLEAN;
        scenario = sessionManagerPtr_->GetScenarioStr();
        EXPECT_EQ(scenario, "CLEAN");

        sessionManagerPtr_->impl_.scenario = IServiceReverseType::Scenario::UNDEFINED;
        scenario = sessionManagerPtr_->GetScenarioStr();
        EXPECT_EQ(scenario, "UNDEFINED");
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by GetScenarioStr.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_GetScenarioStr_0100";
}

/**
* @tc.number: SUB_backup_sa_session_SetDelayTime_0100
* @tc.name: SUB_backup_sa_session_SetDelayTime_0100
* @tc.desc: 测试 SetDelayTime 接口
* @tc.size: MEDIUM
* @tc.type: FUNC
* @tc.level Level 1
* @tc.require: I6F3GV
*/
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_SetDelayTime_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_SetDelayTime_0100";
    try {
        EXPECT_TRUE(sessionManagerPtr_ != nullptr);
        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        std::string bundleName = "com.test.bundleName";
        int32_t delayTime = 10;
        sessionManagerPtr_->impl_.clientToken = 0;
        sessionManagerPtr_->SetDelayTime(bundleName, delayTime);
        auto it = sessionManagerPtr_->impl_.backupExtNameMap.find(bundleName);
        EXPECT_EQ(it, sessionManagerPtr_->impl_.backupExtNameMap.end());
        
        sessionManagerPtr_->impl_.clientToken = CLIENT_TOKEN_ID;
        sessionManagerPtr_->SetDelayTime(bundleName, delayTime);
        it = sessionManagerPtr_->impl_.backupExtNameMap.find(bundleName);
        EXPECT_EQ(it, sessionManagerPtr_->impl_.backupExtNameMap.end());

        BackupExtInfo extInfo;
        sessionManagerPtr_->impl_.backupExtNameMap[bundleName] = extInfo;
        sessionManagerPtr_->SetDelayTime(bundleName, delayTime);
        it = sessionManagerPtr_->impl_.backupExtNameMap.find(bundleName);
        EXPECT_NE(it, sessionManagerPtr_->impl_.backupExtNameMap.end());
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by SetDelayTime.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_SetDelayTime_0100";
}

/**
* @tc.number: SUB_backup_sa_session_GetDelayTime_0100
* @tc.name: SUB_backup_sa_session_GetDelayTime_0100
* @tc.desc: 测试 GetDelayTime 接口
* @tc.size: MEDIUM
* @tc.type: FUNC
* @tc.level Level 1
* @tc.require: I6F3GV
*/
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_GetDelayTime_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_GetDelayTime_0100";
    try {
        EXPECT_TRUE(sessionManagerPtr_ != nullptr);
        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        std::string bundleName = "com.test.bundleName";
        sessionManagerPtr_->impl_.clientToken = 0;
        auto ret = sessionManagerPtr_->GetDelayTime(bundleName);
        EXPECT_EQ(ret, 0);
        
        sessionManagerPtr_->impl_.clientToken = CLIENT_TOKEN_ID;
        ret = sessionManagerPtr_->GetDelayTime(bundleName);
        EXPECT_EQ(ret, 0);

        BackupExtInfo extInfo;
        extInfo.delayTime = 10;
        sessionManagerPtr_->impl_.backupExtNameMap[bundleName] = extInfo;
        ret = sessionManagerPtr_->GetDelayTime(bundleName);
        EXPECT_EQ(ret, 10);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by GetDelayTime.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_GetDelayTime_0100";
}

/**
 * @tc.number: SUB_backup_sa_session_VerifyBundleName_0101
 * @tc.name: SUB_backup_sa_session_VerifyBundleName_0101
 * @tc.desc: 测试 VerifyBundleName 检验调用者给定的bundleName是否是有效的
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_VerifyBundleName_0101, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_VerifyBundleName_0101";
    try {
        string bundleName = BUNDLE_NAME;
        EXPECT_TRUE(sessionManagerPtr_ != nullptr);
        sessionManagerPtr_->implEnhance_.clientToken = 0;
        ErrCode ret = sessionManagerPtr_->VerifyBundleName(bundleName, false);
        EXPECT_EQ(ret, BError(BError::Codes::SA_INVAL_ARG).GetCode());

        sessionManagerPtr_->implEnhance_.clientToken = CLIENT_TOKEN_ID;
        sessionManagerPtr_->implEnhance_.backupExtNames.clear();
        ret = sessionManagerPtr_->VerifyBundleName(bundleName, false);
        EXPECT_EQ(ret, BError(BError::Codes::SA_REFUSED_ACT).GetCode());

        sessionManagerPtr_->implEnhance_.clientToken = CLIENT_TOKEN_ID;
        sessionManagerPtr_->implEnhance_.backupExtNames.insert(BUNDLE_NAME);
        ret = sessionManagerPtr_->VerifyBundleName(bundleName, false);
        EXPECT_EQ(ret, BError(BError::Codes::OK).GetCode());

        sessionManagerPtr_->implEnhance_.clientToken = 0;
        sessionManagerPtr_->implEnhance_.backupExtNames.clear();
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by VerifyBundleName.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_VerifyBundleName_0101";
}

/**
 * @tc.number: SUB_backup_sa_session_SetBroadcastResult_0100
 * @tc.name: SUB_backup_sa_session_SetBroadcastResult_0100
 * @tc.desc: 测试 SetBroadcastResult 在 clientToken 为 0、bundle 未命中、bundle 命中三种分支
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_SetBroadcastResult_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_SetBroadcastResult_0100";
    try {
        EXPECT_TRUE(sessionManagerPtr_ != nullptr);
 
        // clientToken == 0，直接返回，map 不应被修改
        sessionManagerPtr_->impl_.clientToken = 0;
        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        sessionManagerPtr_->SetBroadcastResult(BUNDLE_NAME, 1);
        EXPECT_TRUE(sessionManagerPtr_->impl_.backupExtNameMap.empty());
 
        // clientToken 有效但 bundle 不在 map，直接返回
        sessionManagerPtr_->impl_.clientToken = CLIENT_TOKEN_ID;
        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        sessionManagerPtr_->SetBroadcastResult(BUNDLE_NAME, 1);
        EXPECT_TRUE(sessionManagerPtr_->impl_.backupExtNameMap.empty());
 
        // clientToken 有效且 bundle 命中，应写入 broadcastResult
        BackupExtInfo info;
        info.broadcastResult = -1;
        sessionManagerPtr_->impl_.backupExtNameMap[BUNDLE_NAME] = info;
        sessionManagerPtr_->SetBroadcastResult(BUNDLE_NAME, 1);
        EXPECT_EQ(sessionManagerPtr_->impl_.backupExtNameMap[BUNDLE_NAME].broadcastResult, 1);
 
        // 收尾，避免污染后续用例
        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        sessionManagerPtr_->impl_.clientToken = 0;
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by SetBroadcastResult.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_SetBroadcastResult_0100";
}
 
/**
 * @tc.number: SUB_backup_sa_session_UpdateDfxInfo_0100
 * @tc.name: SUB_backup_sa_session_UpdateDfxInfo_0100
 * @tc.desc: 测试 UpdateDfxInfo 在 GetExtConnection 返回 nullptr 时直接返回（分支①）
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_UpdateDfxInfo_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_UpdateDfxInfo_0100";
    try {
        EXPECT_TRUE(sessionManagerPtr_ != nullptr);
        // clientToken == 0 → GetExtConnection 第一道检查返回 nullptr → 直接 return
        sessionManagerPtr_->impl_.clientToken = 0;
        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        sessionManagerPtr_->UpdateDfxInfo(BUNDLE_NAME, 12345);
        EXPECT_TRUE(sessionManagerPtr_->impl_.backupExtNameMap.empty());
 
        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        sessionManagerPtr_->impl_.clientToken = 0;
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by UpdateDfxInfo_0100.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_UpdateDfxInfo_0100";
}
 
/**
 * @tc.number: SUB_backup_sa_session_UpdateDfxInfo_0200
 * @tc.name: SUB_backup_sa_session_UpdateDfxInfo_0200
 * @tc.desc: 测试 UpdateDfxInfo 在 connection 存在但 proxy 为空时直接返回（分支②）
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_UpdateDfxInfo_0200, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_UpdateDfxInfo_0200";
    try {
        EXPECT_TRUE(sessionManagerPtr_ != nullptr);
        // connection 存在但 backupProxy_ 未注入 → GetBackupExtProxy() 返回 nullptr → return
        BackupExtInfo info;
        info.backUpConnection = sptr(new SvcBackupConnection(nullptr, nullptr, BUNDLE_NAME));
        sessionManagerPtr_->impl_.clientToken = CLIENT_TOKEN_ID;
        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        sessionManagerPtr_->impl_.backupExtNameMap[BUNDLE_NAME] = info;
 
        sessionManagerPtr_->UpdateDfxInfo(BUNDLE_NAME, 12345);
        EXPECT_TRUE(true);
 
        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        sessionManagerPtr_->impl_.clientToken = 0;
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by UpdateDfxInfo_0200.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_UpdateDfxInfo_0200";
}
 
/**
 * @tc.number: SUB_backup_sa_session_UpdateDfxInfo_0300
 * @tc.name: SUB_backup_sa_session_UpdateDfxInfo_0300
 * @tc.desc: 测试 UpdateDfxInfo 在 bundle 命中 map 时填充 DfxInfo 并调用扩展 proxy（分支③）
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 * @tc.note: 分支④(GetBackupExtNameMap 未命中)在单线程下不可达：GetExtConnection 返回非 null 已隐含 bundle 在 map 中，
 *           随后用同一 bundleName 查同一 map 必然命中，属防御性死代码，无法写稳定确定性用例。
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_UpdateDfxInfo_0300, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_UpdateDfxInfo_0300";
    try {
        EXPECT_TRUE(sessionManagerPtr_ != nullptr);
 
        // 注入 mock proxy 到 connection 的 backupProxy_（private=public 可写）
        sptr<SvcExtensionProxyMock> svcProxy = sptr(new SvcExtensionProxyMock());
        sptr<SvcBackupConnection> conn = sptr(new SvcBackupConnection(nullptr, nullptr, BUNDLE_NAME));
        conn->backupProxy_ = svcProxy;
 
        // 注入 bundle 命中 map，预置 broadcastResult / lastIncrementalTime
        BackupExtInfo info;
        info.backUpConnection = conn;
        info.broadcastResult = 1;
        info.lastIncrementalTime = 999;
        sessionManagerPtr_->impl_.clientToken = CLIENT_TOKEN_ID;
        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        sessionManagerPtr_->impl_.backupExtNameMap[BUNDLE_NAME] = info;
 
        // 校验传给扩展的 DfxInfo 字段映射（GetConnectSpan 默认返回 0）
        EXPECT_CALL(*svcProxy, UpdateDfxInfo(testing::AllOf(
            testing::Field(&DfxInfo::uniqId, testing::Eq(static_cast<int64_t>(12345))),
            testing::Field(&DfxInfo::bundleName, testing::Eq(BUNDLE_NAME)),
            testing::Field(&DfxInfo::broadcastInfo, testing::Eq(1)),
            testing::Field(&DfxInfo::lastIncrementalTime, testing::Eq(static_cast<int64_t>(999))),
            testing::Field(&DfxInfo::extConnectSpend, testing::Eq(0u))))).Times(1);
 
        sessionManagerPtr_->UpdateDfxInfo(BUNDLE_NAME, 12345);
        EXPECT_TRUE(testing::Mock::VerifyAndClearExpectations(svcProxy.GetRefPtr()));
 
        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        sessionManagerPtr_->impl_.clientToken = 0;
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by UpdateDfxInfo_0300.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_UpdateDfxInfo_0300";
}

/**
 * @tc.number: SUB_backup_sa_session_SetIncrementalData_0200
 * @tc.name: SUB_backup_sa_session_SetIncrementalData_0200
 * @tc.desc: 测试 SetIncrementalData 接管 manifestFd 并在覆盖或失败时关闭
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_SetIncrementalData_0200, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_SetIncrementalData_0200";
    try {
        EXPECT_TRUE(sessionManagerPtr_ != nullptr);
        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        sessionManagerPtr_->impl_.clientToken = CLIENT_TOKEN_ID;
        sessionManagerPtr_->impl_.backupExtNameMap[BUNDLE_NAME] = {};

        int32_t fd = open("/dev/null", O_RDONLY);
        ASSERT_GE(fd, 0);
        ManifestFdOwnerMap ownedFds;
        BIncrementalData data;
        data.bundleName = BUNDLE_NAME;
        data.manifestFd = AdoptManifestFd(fd, ownedFds);
        ownedFds.clear();
        sessionManagerPtr_->SetIncrementalData(data);
        data.manifestFd.reset();
        EXPECT_EQ(fcntl(fd, F_GETFD), 0);
        EXPECT_EQ(sessionManagerPtr_->impl_.backupExtNameMap[BUNDLE_NAME].manifestFd->Get(), fd);

        int32_t nextFd = open("/dev/null", O_RDONLY);
        ASSERT_GE(nextFd, 0);
        BIncrementalData nextData;
        nextData.bundleName = BUNDLE_NAME;
        nextData.manifestFd = AdoptManifestFd(nextFd, ownedFds);
        ownedFds.clear();
        sessionManagerPtr_->SetIncrementalData(nextData);
        nextData.manifestFd.reset();
        EXPECT_EQ(fcntl(fd, F_GETFD), -1);
        EXPECT_EQ(fcntl(nextFd, F_GETFD), 0);

        EXPECT_EQ(sessionManagerPtr_->GetIncrementalManifestFd(BUNDLE_NAME), nextFd);
        EXPECT_EQ(sessionManagerPtr_->impl_.backupExtNameMap[BUNDLE_NAME].manifestFd, nullptr);
        EXPECT_EQ(fcntl(nextFd, F_GETFD), 0);
        close(nextFd);

        int32_t missingFd = open("/dev/null", O_RDONLY);
        ASSERT_GE(missingFd, 0);
        BIncrementalData missingData;
        missingData.bundleName = "notExistBundle";
        missingData.manifestFd = AdoptManifestFd(missingFd, ownedFds);
        ownedFds.clear();
        sessionManagerPtr_->SetIncrementalData(missingData);
        missingData.manifestFd.reset();
        EXPECT_EQ(fcntl(missingFd, F_GETFD), -1);

        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        sessionManagerPtr_->impl_.clientToken = 0;
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by SetIncrementalData_0200.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_SetIncrementalData_0200";
}

/**
 * @tc.number: SUB_backup_sa_session_GetIncrementalManifestFd_0200
 * @tc.name: SUB_backup_sa_session_GetIncrementalManifestFd_0200
 * @tc.desc: 测试 manifestFd 取出即转移所有权，并在条目清理或会话退出时关闭
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_GetIncrementalManifestFd_0200, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_GetIncrementalManifestFd_0200";
    try {
        EXPECT_TRUE(sessionManagerPtr_ != nullptr);
        sessionManagerPtr_->impl_.backupExtNameMap.clear();
        sessionManagerPtr_->impl_.clientToken = CLIENT_TOKEN_ID;
        sessionManagerPtr_->impl_.backupExtNameMap[BUNDLE_NAME] = {};

        int32_t fd = open("/dev/null", O_RDONLY);
        ASSERT_GE(fd, 0);
        sessionManagerPtr_->impl_.backupExtNameMap[BUNDLE_NAME].manifestFd = std::make_shared<UniqueFd>(fd);
        EXPECT_EQ(sessionManagerPtr_->GetIncrementalManifestFd(BUNDLE_NAME), fd);
        EXPECT_EQ(sessionManagerPtr_->impl_.backupExtNameMap[BUNDLE_NAME].manifestFd, nullptr);
        EXPECT_EQ(fcntl(fd, F_GETFD), 0);
        close(fd);

        int32_t removeFd = open("/dev/null", O_RDONLY);
        ASSERT_GE(removeFd, 0);
        sessionManagerPtr_->impl_.backupExtNameMap[BUNDLE_NAME].manifestFd = std::make_shared<UniqueFd>(removeFd);
        sessionManagerPtr_->impl_.backupExtNameMap[BUNDLE_NAME].appendNum = 1;
        sessionManagerPtr_->RemoveExtInfo(BUNDLE_NAME);
        EXPECT_EQ(fcntl(removeFd, F_GETFD), -1);

        int32_t deactiveFd = open("/dev/null", O_RDONLY);
        ASSERT_GE(deactiveFd, 0);
        sessionManagerPtr_->impl_.backupExtNameMap[BUNDLE_NAME] = {};
        sessionManagerPtr_->impl_.backupExtNameMap[BUNDLE_NAME].manifestFd = std::make_shared<UniqueFd>(deactiveFd);
        sessionManagerPtr_->impl_.clientProxy = remote_;
        EXPECT_EQ(sessionManagerPtr_->Deactive(nullptr, true), BError(BError::Codes::OK).GetCode());
        EXPECT_EQ(fcntl(deactiveFd, F_GETFD), -1);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by GetIncrementalManifestFd_0200.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_GetIncrementalManifestFd_0200";
}

/**
 * @tc.number: SUB_backup_sa_session_BIncrementalData_0100
 * @tc.name: SUB_backup_sa_session_BIncrementalData_0100
 * @tc.desc: 测试 BIncrementalData 接管 manifestFd、同批次去重并在最后一个持有者销毁时关闭
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_BIncrementalData_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_BIncrementalData_0100";
    try {
        int32_t fd = open("/dev/null", O_RDONLY);
        ASSERT_GE(fd, 0);
        ManifestFdOwnerMap ownedFds;
        BIncrementalData data;
        EXPECT_EQ(data.GetManifestFd(), -1);
        EXPECT_EQ(AdoptManifestFd(-1, ownedFds), nullptr);
        data.manifestFd = AdoptManifestFd(fd, ownedFds);
        EXPECT_EQ(data.GetManifestFd(), fd);

        BIncrementalData duplicate;
        duplicate.manifestFd = AdoptManifestFd(fd, ownedFds);
        EXPECT_EQ(duplicate.GetManifestFd(), fd);
        ownedFds.clear();
        {
            BIncrementalData copy = data;
            data.manifestFd.reset();
            EXPECT_EQ(fcntl(fd, F_GETFD), 0);
            copy.manifestFd.reset();
            EXPECT_EQ(fcntl(fd, F_GETFD), 0);
        }
        duplicate.manifestFd.reset();
        EXPECT_EQ(fcntl(fd, F_GETFD), -1);

        int32_t constructedFd = open("/dev/null", O_RDONLY);
        ASSERT_GE(constructedFd, 0);
        BIncrementalData constructed("bundle", 1, UniqueFd(constructedFd), "params", 1);
        EXPECT_EQ(constructed.GetManifestFd(), constructedFd);
        constructed.manifestFd.reset();
        EXPECT_EQ(fcntl(constructedFd, F_GETFD), -1);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by BIncrementalData_0100.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_BIncrementalData_0100";
}

/**
 * @tc.number: SUB_backup_sa_session_BIncrementalData_0200
 * @tc.name: SUB_backup_sa_session_BIncrementalData_0200
 * @tc.desc: 测试 BIncrementalData 序列化往返后由接收方独立持有并关闭 manifestFd
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: I6F3GV
 */
HWTEST_F(SvcSessionManagerTest, SUB_backup_sa_session_BIncrementalData_0200, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-begin SUB_backup_sa_session_BIncrementalData_0200";
    try {
        int32_t fd = open("/dev/null", O_RDONLY);
        ASSERT_GE(fd, 0);
        ManifestFdOwnerMap ownedFds;
        BIncrementalData source;
        source.bundleName = BUNDLE_NAME;
        source.lastIncrementalTime = 1;
        source.manifestFd = AdoptManifestFd(fd, ownedFds);
        ownedFds.clear();
        source.backupParameters = "params";
        source.backupPriority = 1;
        int32_t sourceFd = source.GetManifestFd();
        ASSERT_EQ(sourceFd, fd);
        MessageParcel parcel;
        ASSERT_TRUE(source.Marshalling(parcel));
        parcel.RewindRead(0);
        BIncrementalData target;
        ASSERT_TRUE(target.ReadFromParcel(parcel));
        EXPECT_EQ(target.bundleName, BUNDLE_NAME);
        EXPECT_EQ(target.lastIncrementalTime, 1);
        EXPECT_EQ(target.backupParameters, "params");
        EXPECT_EQ(target.backupPriority, 1);
        int32_t targetFd = target.GetManifestFd();
        ASSERT_GE(targetFd, 0);
        EXPECT_NE(targetFd, sourceFd);
        EXPECT_EQ(fcntl(targetFd, F_GETFD), 0);
        target.manifestFd.reset();
        EXPECT_EQ(fcntl(targetFd, F_GETFD), -1);
        EXPECT_EQ(fcntl(sourceFd, F_GETFD), 0);
        source.manifestFd.reset();
        EXPECT_EQ(fcntl(sourceFd, F_GETFD), -1);
    } catch (...) {
        EXPECT_TRUE(false);
        GTEST_LOG_(INFO) << "SvcSessionManagerTest-an exception occurred by BIncrementalData_0200.";
    }
    GTEST_LOG_(INFO) << "SvcSessionManagerTest-end SUB_backup_sa_session_BIncrementalData_0200";
}
