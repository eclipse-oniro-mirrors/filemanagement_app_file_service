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

#include "b_json/b_json_clear_data_config.h"

#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <filesystem>
#include <fstream>
#include <vector>
#include "unique_fd.h"
#include "filemgmt_libhilog.h"
#include "b_error/b_excep_utils.h"
#include "b_process/b_userid.h"
#include "b_resources/b_constants.h"

#include "cJSON.h"

namespace OHOS::FileManagement::Backup {
using namespace std;

namespace {
    const string CONFIG_NAME = "ClearDataConfig.json";

    string GetBackupHomePath(int32_t userId)
    {
        return BConstants::GetSaBundleBackupConfigHomeDir(userId >= 0 ? userId : BUserId::GetUserId());
    }
}

void BJsonClearDataConfig::SetUserId(int32_t userId)
{
    string filePath = GetBackupHomePath(userId) + CONFIG_NAME;
    lock_guard<mutex> autoLock(fileMutex_);
    userId_.store(userId);
    CreateConfigFileIfNotExist(filePath);
}

BJsonClearDataConfig::BJsonClearDataConfig()
{
    CreateConfigFileIfNotExist(GetBackupHomePath(userId_.load()) + CONFIG_NAME);
}

void BJsonClearDataConfig::CreateConfigFileIfNotExist(const string &filePath)
{
    std::error_code ec;
    string normalizedPath = std::filesystem::weakly_canonical(filePath, ec).string();
    if (ec || normalizedPath.empty()) {
        HILOGE("Invalid filePath :%{private}s", filePath.c_str());
        return;
    }
    if (access(normalizedPath.c_str(), F_OK) == 0) {
        HILOGI("file exist filePath:%{private}s", normalizedPath.c_str());
        return;
    }
    HILOGI("Failed to access filePath :%{private}s", normalizedPath.c_str());
    UniqueFd fd(open(normalizedPath.c_str(), O_RDWR | O_CREAT, S_IRUSR | S_IWUSR));
    if (fd < 0) {
        HILOGE("Failed to creat filePath :%{private}s", normalizedPath.c_str());
        return;
    }
    cJSON *jsonObjectDis = cJSON_CreateObject();
    if (jsonObjectDis == nullptr) {
        HILOGE("Creat json failed");
        return;
    }
    cJSON *jsonArray = cJSON_CreateArray();
    if (jsonArray == nullptr) {
        HILOGE("Creat json failed");
        cJSON_Delete(jsonObjectDis);
        return;
    }
    cJSON_AddItemToObject(jsonObjectDis, "ClearDataConfigFile", jsonArray);

    char *newStr = cJSON_Print(jsonObjectDis);
    if (newStr == nullptr) {
        HILOGE("cJSON_Print json failed");
        cJSON_Delete(jsonObjectDis);
        return;
    }
    ofstream outFile(normalizedPath);
    if (!outFile.is_open()) {
        HILOGE("open json failed");
        cJSON_free(newStr);
        cJSON_Delete(jsonObjectDis);
        return;
    }
    outFile << newStr;
    outFile.close();
    cJSON_free(newStr);
    cJSON_Delete(jsonObjectDis);
    HILOGI("Creat filePath ok :%{private}s", normalizedPath.c_str());
}

static cJSON* ReadClearConfigToCjson(const string &filePath)
{
    string normalizedPath = BExcepUltils::Canonicalize(filePath);
    if (normalizedPath.empty()) {
        HILOGE("Invalid filePath :%{private}s", filePath.c_str());
        return nullptr;
    }
    ifstream inFile(normalizedPath);
    if (!inFile.is_open()) {
        HILOGE("open json failed");
        return nullptr;
    }

    string jsonString((istreambuf_iterator<char>(inFile)), istreambuf_iterator<char>());
    inFile.close();

    return cJSON_Parse(jsonString.c_str());
}

bool BJsonClearDataConfig::HasClearBundleRecord()
{
    lock_guard<mutex> autoLock(fileMutex_);
    string filePath = GetBackupHomePath(userId_.load()) + CONFIG_NAME;
    cJSON *jsonObjectDis = ReadClearConfigToCjson(filePath);
    if (jsonObjectDis == nullptr) {
        HILOGE("parse json failed");
        return false;
    }

    cJSON *configArray = cJSON_GetObjectItem(jsonObjectDis, "ClearDataConfigFile");
    if (configArray == nullptr) {
        HILOGE("parse json failed");
        cJSON_Delete(jsonObjectDis);
        return false;
    }

    int recordSize = cJSON_GetArraySize(configArray);
    cJSON_Delete(jsonObjectDis);
    return recordSize > 0;
}

bool BJsonClearDataConfig::FindClearBundleRecord(const string& bundleName)
{
    lock_guard<mutex> autoLock(fileMutex_);
    string filePath = GetBackupHomePath(userId_.load()) + CONFIG_NAME;
    cJSON *jsonObjectDis = ReadClearConfigToCjson(filePath);
    if (jsonObjectDis == nullptr) {
        HILOGE("parse json failed");
        return false;
    }

    cJSON *configArray = cJSON_GetObjectItem(jsonObjectDis, "ClearDataConfigFile");
    if (configArray == nullptr) {
        HILOGE("parse json failed");
        cJSON_Delete(jsonObjectDis);
        return false;
    }
    bool ifBundlename = false;
    for (int i = 0; i < cJSON_GetArraySize(configArray); ++i) {
        cJSON *item = cJSON_GetArrayItem(configArray, i);
        if (item != nullptr && cJSON_GetObjectItem(item, "bundleName") != nullptr &&
            cJSON_GetObjectItem(item, "bundleName")->type == cJSON_String &&
            cJSON_GetObjectItem(item, "bundleName")->valuestring == bundleName) {
            ifBundlename = true;
        }
    }

    cJSON_Delete(jsonObjectDis);
    return ifBundlename;
}

bool BJsonClearDataConfig::InsertClearBundleRecord(const string& bundleName)
{
    lock_guard<mutex> autoLock(fileMutex_);
    string filePath = GetBackupHomePath(userId_.load()) + CONFIG_NAME;
    cJSON *jsonObjectDis = ReadClearConfigToCjson(filePath);
    if (jsonObjectDis == nullptr) {
        HILOGE("parse json failed");
        return false;
    }

    cJSON *configArray = cJSON_GetObjectItem(jsonObjectDis, "ClearDataConfigFile");
    if (configArray == nullptr) {
        HILOGE("parse json failed");
        cJSON_Delete(jsonObjectDis);
        return false;
    }

    for (int i = 0; i < cJSON_GetArraySize(configArray); ++i) {
        cJSON *item = cJSON_GetArrayItem(configArray, i);
        if (item != nullptr && cJSON_GetObjectItem(item, "bundleName") != nullptr &&
            cJSON_GetObjectItem(item, "bundleName")->type == cJSON_String &&
            cJSON_GetObjectItem(item, "bundleName")->valuestring == bundleName) {
            HILOGI("record already exist, bundleName=%{public}s", bundleName.c_str());
            cJSON_Delete(jsonObjectDis);
            return true;
        }
    }

    if (!WriteClearBundleRecord(bundleName, filePath)) {
        HILOGE("InsertClearBundleRecord Failed");
        cJSON_Delete(jsonObjectDis);
        return false;
    }

    HILOGI("InsertClearBundleRecord Ok");
    cJSON_Delete(jsonObjectDis);
    return true;
}

bool BJsonClearDataConfig::DeleteClearBundleRecord(const string& bundleName)
{
    lock_guard<mutex> autoLock(fileMutex_);
    string filePath = GetBackupHomePath(userId_.load()) + CONFIG_NAME;
    cJSON *jsonObjectDis = ReadClearConfigToCjson(filePath);
    if (jsonObjectDis == nullptr) {
        HILOGE("parse json failed");
        return false;
    }

    cJSON *configArray = cJSON_GetObjectItem(jsonObjectDis, "ClearDataConfigFile");
    if (configArray == nullptr) {
        cJSON_Delete(jsonObjectDis);
        return false;
    }
    for (int i = 0; i < cJSON_GetArraySize(configArray); ++i) {
        cJSON *item = cJSON_GetArrayItem(configArray, i);
        if (item != nullptr && cJSON_GetObjectItem(item, "bundleName") != nullptr &&
            cJSON_GetObjectItem(item, "bundleName")->type == cJSON_String &&
            cJSON_GetObjectItem(item, "bundleName")->valuestring == bundleName) {
            cJSON_DeleteItemFromArray(configArray, i);
            break;
        }
    }
    char *newStr = cJSON_Print(jsonObjectDis);
    if (newStr == nullptr) {
        HILOGE("cJSON_Print json failed");
        cJSON_Delete(jsonObjectDis);
        return false;
    }
    string normalizedPath = BExcepUltils::Canonicalize(filePath);
    if (normalizedPath.empty()) {
        HILOGE("Invalid filePath :%{private}s", filePath.c_str());
        cJSON_free(newStr);
        cJSON_Delete(jsonObjectDis);
        return false;
    }
    ofstream output(normalizedPath);
    if (!output.is_open()) {
        HILOGE("open json failed");
        cJSON_free(newStr);
        cJSON_Delete(jsonObjectDis);
        return false;
    }
    output << newStr;
    output.close();

    cJSON_free(newStr);
    cJSON_Delete(jsonObjectDis);
    return true;
}

vector<string> BJsonClearDataConfig::GetAllClearBundleRecords()
{
    lock_guard<mutex> autoLock(fileMutex_);
    string filePath = GetBackupHomePath(userId_.load()) + CONFIG_NAME;
    cJSON *jsonObjectDis = ReadClearConfigToCjson(filePath);
    if (jsonObjectDis == nullptr) {
        HILOGE("parse json failed");
        return {};
    }

    cJSON *configArray = cJSON_GetObjectItem(jsonObjectDis, "ClearDataConfigFile");
    if (configArray == nullptr) {
        HILOGE("parse json failed");
        cJSON_Delete(jsonObjectDis);
        return {};
    }
    vector<string> bundleNameList;
    for (int i = 0; i < cJSON_GetArraySize(configArray); ++i) {
        cJSON *item = cJSON_GetArrayItem(configArray, i);
        if (item != nullptr && cJSON_GetObjectItem(item, "bundleName") != nullptr &&
            cJSON_GetObjectItem(item, "bundleName")->type == cJSON_String) {
            bundleNameList.emplace_back(cJSON_GetObjectItem(item, "bundleName")->valuestring);
        }
    }
    cJSON_Delete(jsonObjectDis);
    return bundleNameList;
}

bool BJsonClearDataConfig::DeleteConfigFile()
{
    lock_guard<mutex> autoLock(fileMutex_);
    string filePath = GetBackupHomePath(userId_.load()) + CONFIG_NAME;
    if (access(filePath.c_str(), F_OK) != 0) {
        HILOGI("Clear data config file is not exist");
        return true;
    }
    string normalizedPath = BExcepUltils::Canonicalize(filePath);
    if (normalizedPath.empty()) {
        HILOGE("Invalid filePath :%{private}s", filePath.c_str());
        return false;
    }
    if (remove(normalizedPath.c_str()) != 0) {
        HILOGE("Delete ClearDataConfigFile failed");
        return false;
    }
    HILOGI("All Restore Finished, Delete ClearDataConfigFile OK");
    return true;
}

bool BJsonClearDataConfig::WriteClearBundleRecord(const string& bundleName, const string& filePath)
{
    cJSON *jsonObjectDis = ReadClearConfigToCjson(filePath);
    if (jsonObjectDis == nullptr) {
        HILOGE("parse json failed");
        return false;
    }

    cJSON *configArray = cJSON_GetObjectItem(jsonObjectDis, "ClearDataConfigFile");
    if (configArray == nullptr) {
        HILOGE("parse json failed");
        cJSON_Delete(jsonObjectDis);
        return false;
    }
    cJSON *newItem = cJSON_CreateObject();
    if (configArray == nullptr || newItem == nullptr) {
        HILOGE("parse json failed");
        cJSON_Delete(jsonObjectDis);
        return false;
    }

    cJSON_AddStringToObject(newItem, "bundleName", bundleName.c_str());
    cJSON_AddItemToArray(configArray, newItem);
    char *newStr = cJSON_Print(jsonObjectDis);
    if (newStr == nullptr) {
        HILOGE("cJSON_Print json failed");
        cJSON_Delete(jsonObjectDis);
        return false;
    }
    string normalizedPath = BExcepUltils::Canonicalize(filePath);
    if (normalizedPath.empty()) {
        HILOGE("Invalid filePath :%{private}s", filePath.c_str());
        cJSON_free(newStr);
        cJSON_Delete(jsonObjectDis);
        return false;
    }
    ofstream outFile(normalizedPath);
    if (!outFile.is_open()) {
        HILOGE("open json failed");
        cJSON_free(newStr);
        cJSON_Delete(jsonObjectDis);
        return false;
    }
    outFile << newStr;
    outFile.close();

    cJSON_free(newStr);
    cJSON_Delete(jsonObjectDis);
    return true;
}
} // namespace OHOS::FileManagement::Backup
