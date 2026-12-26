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

#include <atomic>
#include <vector>

#include <gtest/gtest.h>

#include "b_session_backup.h"
#include "service_client.h"
#include "system_ability_definition.h"

namespace OHOS::FileManagement::Backup {
using namespace std;

namespace {
constexpr int INVALID_TEST_SA_ID = -1;
constexpr int32_t IMMEDIATE_TIMEOUT_MS = 0;
} // namespace

class TestRemoteObject : public IRemoteObject {
public:
    TestRemoteObject() : IRemoteObject(u"test_remote_object") {}
    ~TestRemoteObject() override = default;

    int SendRequest(uint32_t code, MessageParcel &data, MessageParcel &reply, MessageOption &option) override
    {
        return 0;
    }

    int32_t GetObjectRefCount() override
    {
        return 0;
    }

    bool CheckObjectLegality() const override
    {
        return true;
    }

    bool IsProxyObject() const override
    {
        return true;
    }

    bool AddDeathRecipient(const sptr<DeathRecipient> &recipient) override
    {
        addCount_.fetch_add(1);
        return addResult_;
    }

    bool RemoveDeathRecipient(const sptr<DeathRecipient> &recipient) override
    {
        removeCount_.fetch_add(1);
        return true;
    }

    sptr<IRemoteBroker> AsInterface() override
    {
        return nullptr;
    }

    bool Marshalling(Parcel &parcel) const override
    {
        return true;
    }

    u16string GetObjectDescriptor() const
    {
        return u"";
    }

    int Dump(int fd, const vector<u16string> &args) override
    {
        return 0;
    }

    int GetAddCount() const
    {
        return addCount_.load();
    }

    int GetRemoveCount() const
    {
        return removeCount_.load();
    }

    void SetAddResult(bool result)
    {
        addResult_ = result;
    }

private:
    atomic<int> addCount_ = 0;
    atomic<int> removeCount_ = 0;
    bool addResult_ = true;
};

class ServiceClientTest : public testing::Test {
public:
    void SetUp() override
    {
        ServiceClient::InvaildInstance();
    }

    void TearDown() override
    {
        ServiceClient::InvaildInstance();
    }
};

HWTEST_F(ServiceClientTest, SUB_service_client_test_0100, testing::ext::TestSize.Level1)
{
    sptr<ServiceClient::ServiceProxyLoadCallback> callback = sptr(new ServiceClient::ServiceProxyLoadCallback());
    callback->OnLoadSystemAbilityFail(FILEMANAGEMENT_BACKUP_SERVICE_SA_ID);
    sptr<IRemoteObject> remoteObject = nullptr;
    EXPECT_TRUE(callback->WaitLoadResult(IMMEDIATE_TIMEOUT_MS, remoteObject));
    EXPECT_TRUE(remoteObject == nullptr);
}

HWTEST_F(ServiceClientTest, SUB_service_client_test_0200, testing::ext::TestSize.Level1)
{
    sptr<TestRemoteObject> remote = sptr(new TestRemoteObject());
    sptr<ServiceClient::ServiceProxyLoadCallback> callback = sptr(new ServiceClient::ServiceProxyLoadCallback());
    callback->OnLoadSystemAbilitySuccess(INVALID_TEST_SA_ID, remote);
    sptr<IRemoteObject> remoteObject = nullptr;
    EXPECT_TRUE(callback->WaitLoadResult(IMMEDIATE_TIMEOUT_MS, remoteObject));
    EXPECT_TRUE(remoteObject == nullptr);

    sptr<ServiceClient::ServiceProxyLoadCallback> nullCallback =
        sptr(new ServiceClient::ServiceProxyLoadCallback());
    nullCallback->OnLoadSystemAbilitySuccess(FILEMANAGEMENT_BACKUP_SERVICE_SA_ID, nullptr);
    EXPECT_TRUE(nullCallback->WaitLoadResult(IMMEDIATE_TIMEOUT_MS, remoteObject));
    EXPECT_TRUE(remoteObject == nullptr);
}

HWTEST_F(ServiceClientTest, SUB_service_client_test_0300, testing::ext::TestSize.Level1)
{
    sptr<TestRemoteObject> remote = sptr(new TestRemoteObject());
    sptr<ServiceClient::ServiceProxyLoadCallback> callback = sptr(new ServiceClient::ServiceProxyLoadCallback());
    callback->OnLoadSystemAbilitySuccess(FILEMANAGEMENT_BACKUP_SERVICE_SA_ID, remote);
    sptr<IRemoteObject> remoteObject = nullptr;
    EXPECT_TRUE(callback->WaitLoadResult(IMMEDIATE_TIMEOUT_MS, remoteObject));
    ASSERT_TRUE(remoteObject != nullptr);
    EXPECT_TRUE(remoteObject.GetRefPtr() == static_cast<IRemoteObject *>(remote.GetRefPtr()));
}

HWTEST_F(ServiceClientTest, SUB_service_client_test_0400, testing::ext::TestSize.Level1)
{
    sptr<ServiceClient::ServiceProxyLoadCallback> callback = sptr(new ServiceClient::ServiceProxyLoadCallback());
    sptr<IRemoteObject> remoteObject = nullptr;
    EXPECT_FALSE(callback->WaitLoadResult(IMMEDIATE_TIMEOUT_MS, remoteObject));
    EXPECT_TRUE(remoteObject == nullptr);
}

HWTEST_F(ServiceClientTest, SUB_service_client_test_0500, testing::ext::TestSize.Level1)
{
    sptr<TestRemoteObject> remote = sptr(new TestRemoteObject());
    sptr<IRemoteObject> remoteObject = remote;
    sptr<IService> proxy = iface_cast<IService>(remoteObject);
    ASSERT_TRUE(proxy != nullptr);
    ServiceClient::serviceProxy_ = proxy;
    ServiceClient::deathRecipient_ = ServiceClient::CreateDeathRecipient();
    ServiceClient client;
    EXPECT_TRUE(client.CheckServiceProxy());
    ServiceClient::InvaildInstance();
    EXPECT_TRUE(ServiceClient::serviceProxy_ == nullptr);
    EXPECT_TRUE(ServiceClient::deathRecipient_ == nullptr);
    EXPECT_EQ(remote->GetRemoveCount(), 1);
    EXPECT_FALSE(client.CheckServiceProxy());
}

HWTEST_F(ServiceClientTest, SUB_service_client_test_0600, testing::ext::TestSize.Level1)
{
    sptr<TestRemoteObject> current = sptr(new TestRemoteObject());
    sptr<TestRemoteObject> stale = sptr(new TestRemoteObject());
    sptr<IRemoteObject> currentObject = current;
    ServiceClient::serviceProxy_ = iface_cast<IService>(currentObject);
    ASSERT_TRUE(ServiceClient::serviceProxy_ != nullptr);
    ServiceClient::deathRecipient_ = ServiceClient::CreateDeathRecipient();
    ServiceClient::InvalidInstanceForRemote(stale);
    ASSERT_TRUE(ServiceClient::serviceProxy_ != nullptr);
    EXPECT_TRUE(ServiceClient::serviceProxy_->AsObject().GetRefPtr() == current.GetRefPtr());
    ServiceClient::InvalidInstanceForRemote(current);
    EXPECT_TRUE(ServiceClient::serviceProxy_ == nullptr);
    EXPECT_TRUE(ServiceClient::deathRecipient_ == nullptr);
}

HWTEST_F(ServiceClientTest, SUB_service_client_test_0700, testing::ext::TestSize.Level1)
{
    sptr<TestRemoteObject> remote = sptr(new TestRemoteObject());
    sptr<IRemoteObject> remoteObject = remote;
    ServiceClient::serviceProxy_ = iface_cast<IService>(remoteObject);
    ASSERT_TRUE(ServiceClient::serviceProxy_ != nullptr);
    {
        BSessionBackup session;
        session.RegisterBackupServiceDied([]() {});
        EXPECT_EQ(remote->GetAddCount(), 1);
        ASSERT_TRUE(session.deathRecipient_ != nullptr);
        session.RegisterBackupServiceDied([]() {});
        EXPECT_EQ(remote->GetRemoveCount(), 1);
        EXPECT_EQ(remote->GetAddCount(), 2);
        ASSERT_TRUE(session.deathRecipient_ != nullptr);
    }
    EXPECT_EQ(remote->GetRemoveCount(), 2);
}

HWTEST_F(ServiceClientTest, SUB_service_client_test_0800, testing::ext::TestSize.Level1)
{
    sptr<TestRemoteObject> remote = sptr(new TestRemoteObject());
    remote->SetAddResult(false);
    sptr<IRemoteObject> remoteObject = remote;
    ServiceClient::serviceProxy_ = iface_cast<IService>(remoteObject);
    ASSERT_TRUE(ServiceClient::serviceProxy_ != nullptr);
    BSessionBackup session;
    session.RegisterBackupServiceDied([]() {});
    EXPECT_EQ(remote->GetAddCount(), 1);
    EXPECT_TRUE(session.deathRecipient_ == nullptr);
    EXPECT_TRUE(session.deathRemote_.promote() == nullptr);
}
} // namespace OHOS::FileManagement::Backup
