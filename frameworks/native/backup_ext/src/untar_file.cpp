/*
 * Copyright (c) 2023-2025 Huawei Device Co., Ltd.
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

#include "untar_file.h"

#include <algorithm>
#include <cstring>
#include <limits>

#include "b_anony/b_anony.h"
#include "b_filesystem/b_dir.h"
#include "directory_ex.h"
#include "filemgmt_libhilog.h"
#include "securec.h"
#include "unique_fd.h"

namespace OHOS::FileManagement::Backup {
using namespace std;
const int32_t OCTAL = 8;
constexpr size_t NSEC_DIGITS = 9;
constexpr int DECIMAL_RADIX = 10;
constexpr uint32_t MAX_PAX_BLOCK_SIZE = 64 * 1024;
constexpr size_t MAX_PAX_LEN_DIGITS = 6;

static void ParsePaxTimeValue(const string &value, off_t &sec, long &nsec)
{
    string cleanVal = value;
    if (!cleanVal.empty() && cleanVal.back() == '\n') {
        cleanVal.pop_back();
    }
    size_t dotPos = cleanVal.find('.');
    if (dotPos != string::npos) {
        sec = std::strtoll(cleanVal.substr(0, dotPos).c_str(), nullptr, DECIMAL_RADIX);
        string nsecStr = cleanVal.substr(dotPos + 1);
        nsecStr.resize(NSEC_DIGITS, '0');
        nsec = std::strtol(nsecStr.c_str(), nullptr, DECIMAL_RADIX);
    } else {
        sec = std::strtoll(cleanVal.c_str(), nullptr, DECIMAL_RADIX);
        nsec = 0;
    }
}

static bool ParsePaxRecordLen(const string &lenStr, uint32_t &recLen)
{
    if (lenStr.empty()) {
        return false;
    }
    uint64_t val = 0;
    for (char ch : lenStr) {
        if (ch < '0' || ch > '9') {
            return false;
        }
        val = val * DECIMAL_RADIX + static_cast<uint64_t>(ch - '0');
        if (val > MAX_PAX_BLOCK_SIZE) {
            return false;
        }
    }
    if (val == 0) {
        return false;
    }
    recLen = static_cast<uint32_t>(val);
    return true;
}

static bool IsAllDigits(const string &str, size_t start, size_t end)
{
    if (start >= end || (end - start) > MAX_PAX_LEN_DIGITS) {
        return false;
    }
    for (size_t i = start; i < end; ++i) {
        if (str[i] < '0' || str[i] > '9') {
            return false;
        }
    }
    return true;
}

static void HandlePaxKvPair(const string &key, const string &value,
    FileStatInfo &info, string &longName, int &err)
{
    if (key == "path") {
        longName = value;
        err = ERR_OK;
    } else if (key == "mtime") {
        ParsePaxTimeValue(value, info.mtime, info.mtimeNsec);
        err = ERR_OK;
    } else if (key == "atime") {
        ParsePaxTimeValue(value, info.atime, info.atimeNsec);
        err = ERR_OK;
    }
}

static bool IsEmptyBlock(const char *p)
{
    if (p != nullptr) {
        return (p[0] == '\0');
    }
    return true;
}

// 八进制字符串转十进制数字
static off_t ParseOctalStr(const string &octalStr, size_t destLen)
{
    off_t ret = 0;
    string::const_iterator it = octalStr.begin();

    while (it != octalStr.end() && (*it < '0' || *it > '7') && destLen > 0) {
        ++it;
        --destLen;
    }

    while (it != octalStr.end() && *it >= '0' && *it <= '7' && destLen > 0) {
        off_t digit = *it - '0';
        if (ret > (std::numeric_limits<off_t>::max() - digit) / OCTAL) {
            return std::numeric_limits<off_t>::max();
        }
        ret *= OCTAL;
        ret += digit;
        ++it;
        --destLen;
    }

    return ret;
}

static bool ForceCreateDirectoryWithMode(const string& path, mode_t mode)
{
    string::size_type index = 0;
    do {
        index = path.find('/', index + 1);
        string subPath = (index == string::npos) ? path : path.substr(0, index);
        if (access(subPath.c_str(), F_OK) != 0) {
            if (mkdir(subPath.c_str(), mode) != 0) {
                return false;
            }
        }
    } while (index != string::npos);
    return access(path.c_str(), F_OK) == 0;
}

static void RTrimNull(std::string &s)
{
    auto iter = std::find_if(s.rbegin(), s.rend(), [](unsigned char ch) { return ch != '\0'; });
    s.erase(iter.base(), s.end());
}

std::tuple<int, ErrFileInfo> UntarFile::ReadLongName(FileStatInfo &info)
{
    int ret = 0;
    if (tarFileSize_ >= 0 && tarFileSize_ <= static_cast<off_t>(BConstants::MAX_PATH_LEN)) {
        size_t nameLen = static_cast<size_t>(tarFileSize_);
        string tempName("");
        tempName.resize(nameLen);
        size_t read = fread(&(tempName[0]), sizeof(char), nameLen, tarFilePtr_);
        if (read < nameLen) {
            HILOGE("Failed to fread longName of %{private}s", info.fullPath.c_str());
            ret = -1;
        }
        info.longName = tempName;
    } else {
        HILOGE("longName of %{private}s exceed PATH_MAX_LEN", info.fullPath.c_str());
        ret = -1;
    }
    ErrFileInfo errFileInfo;
    if (ret != 0) {
        errFileInfo[info.fullPath].emplace_back(ret);
        return {-1, errFileInfo};
    }
    if (fseeko(tarFilePtr_, pos_ + tarFileBlockCnt_ * BLOCK_SIZE, SEEK_SET) != 0) {
        HILOGE("Failed to fseeko of %{private}s, err = %{public}d", info.fullPath.c_str(), errno);
        errFileInfo[info.fullPath].emplace_back(errno);
        return {-1, errFileInfo};
    }
    return {0, errFileInfo};
}

UntarFile &UntarFile::GetInstance()
{
    static UntarFile instance;
    return instance;
}

std::tuple<int, EndFileInfo, ErrFileInfo> UntarFile::UnPacket(
    const std::string &tarFile, const std::string &rootPath)
{
    tarFilePtr_ = fopen(tarFile.c_str(), "rb");
    if (tarFilePtr_ == nullptr) {
        HILOGE("Failed to open tar file %{public}s, err = %{public}d", tarFile.c_str(), errno);
        return {errno, {}, {}};
    }

    auto [ret, fileInfos, errInfos] = ParseTarFile(rootPath);
    if (ret != 0) {
        HILOGE("Failed to parse tar file");
    }

    fclose(tarFilePtr_);
    tarFilePtr_ = nullptr;

    return {0, fileInfos, errInfos};
}

std::tuple<int, EndFileInfo, ErrFileInfo> UntarFile::IncrementalUnPacket(
    const string &tarFile, const string &rootPath, const unordered_map<string, struct ReportFileInfo> &includes)
{
    includes_ = includes;
    UniqueFd fd(open(tarFile.c_str(), O_RDONLY | O_UNCACHE));
    if (fd < 0) {
        HILOGE("Failed to open tar file %{public}s, err = %{public}d", tarFile.c_str(), errno);
        return {errno, {}, {}};
    }
    // fdopen takes ownership, so detach the UniqueFd before it tags the descriptor.
    int rawFd = fd.Release();
    tarFilePtr_ = fdopen(rawFd, "rb");
    if (tarFilePtr_ == nullptr) {
        int err = errno;
        fd = UniqueFd(rawFd);
        HILOGE("Failed to fdopen , err = %{public}d", err);
        return {err, {}, {}};
    }

    auto [ret, fileInfos, errFileInfos] = ParseIncrementalTarFile(rootPath);
    if (ret != 0) {
        HILOGE("Failed to parse tar file");
    }

    fclose(tarFilePtr_);
    tarFilePtr_ = nullptr;

    return {0, fileInfos, errFileInfos};
}

off_t UntarFile::HandleTarBuffer(const string &buff, const string &name, FileStatInfo &info)
{
    info.mode = static_cast<mode_t>(ParseOctalStr(&buff[0] + TMODE_BASE, TMODE_LEN));
    info.uid = static_cast<uid_t>(ParseOctalStr(&buff[0] + TUID_BASE, TUID_LEN));
    info.gid = static_cast<gid_t>(ParseOctalStr(&buff[0] + TGID_BASE, TGID_LEN));
    info.mtime = ParseOctalStr(&buff[0] + TMTIME_BASE, MTIME_LEN);

    tarFileSize_ = ParseOctalStr(&buff[0] + TSIZE_BASE, TSIZE_LEN);
    if (tarFileSize_ < 0) {
        tarFileSize_ = 0;
    }
    tarFileBlockCnt_ = (tarFileSize_ / BLOCK_SIZE) + ((tarFileSize_ % BLOCK_SIZE != 0) ? 1 : 0);
    pos_ = ftello(tarFilePtr_);

    string realName = name;
    if (!info.longName.empty()) {
        realName = info.longName;
        info.longName.clear();
    }
    if (realName.length() > 0 && realName[0] == '/') {
        info.fullPath = realName.substr(1, realName.length() - 1);
        return tarFileSize_;
    }
    info.fullPath = realName;
    return tarFileSize_;
}

int UntarFile::CheckAndFillTarSize()
{
    // tarFileSize
    int ret = fseeko(tarFilePtr_, 0L, SEEK_END);
    if (ret != 0) {
        HILOGE("Failed to fseeko tarFileSize SEEK_SET, err = %{public}d", errno);
        return ret;
    }
    tarFileSize_ = ftello(tarFilePtr_);
    // reback file to begin
    ret = fseeko(tarFilePtr_, 0L, SEEK_SET);
    if (ret != 0) {
        HILOGE("Failed to fseeko reback SEEK_SET, err = %{public}d", errno);
        return ret;
    }
    return ret;
}

int UntarFile::DealParseTarFileResult(const std::tuple<int, bool, ErrFileInfo> &result,
    const off_t fileSize, const std::string &fileName, EndFileInfo &fileInfos, ErrFileInfo &errInfos)
{
    auto [ret, isFilter, subErrInfos] = result;
    if (ret != 0) {
        HILOGE("Failed to parse incremental file by type flag");
        return ret;
    }
    if (!isFilter) {
        fileInfos[fileName] = fileSize;
    }
    if (!errInfos.empty()) {
        errInfos.merge(subErrInfos);
    }
    return 0;
}

bool UntarFile::CheckIfTarBlockValid(char *buff, size_t buffLen, TarHeader *header, int &ret)
{
    // two empty continuous block indicate end of file
    if (buff == nullptr || buffLen != BLOCK_SIZE || header == nullptr) {
        return false;
    }
    if (IsEmptyBlock(buff) && header->typeFlag != GNUTYPE_LONGNAME) {
        char tailBuff[BLOCK_SIZE] = {0};
        size_t tailRead = fread(tailBuff, 1, BLOCK_SIZE, tarFilePtr_);
        if (tailRead == BLOCK_SIZE && IsEmptyBlock(tailBuff)) {
            HILOGE("Parsing tar file completed, tailBuff is empty.");
            ret = 0;
            return false;
        }
    }
    // check header
    if (!IsValidTarBlock(*header)) {
        // when split unpack, ftell size is over than file really size [0,READ_BUFF_SIZE]
        off_t curPos = ftello(tarFilePtr_);
        bool isOverSize = (tarFileSize_ >= 0 &&
            tarFileSize_ <= std::numeric_limits<off_t>::max() - READ_BUFF_SIZE &&
            curPos > (tarFileSize_ + READ_BUFF_SIZE));
        if (isOverSize || !IsEmptyBlock(buff)) {
            HILOGE("Invalid tar file format");
            ret = ERR_FORMAT;
        }
        HILOGE("invalid tar block header");
        return false;
    }
    return true;
}

std::tuple<int, EndFileInfo, ErrFileInfo> UntarFile::ParseTarFile(const string &rootPath)
{
    // re-parse tar header
    rootPath_ = rootPath;
    char buff[BLOCK_SIZE] = {0};
    FileStatInfo info {};
    int ret = 0;
    if ((ret = CheckAndFillTarSize()) != 0) {
        return {ret, {}, {}};
    }
    EndFileInfo fileInfos;
    ErrFileInfo errInfos;
    while (1) {
        readCnt_ = fread(buff, 1, BLOCK_SIZE, tarFilePtr_);
        if (readCnt_ < BLOCK_SIZE) {
            HILOGE("Parsing tar file completed, read data count is less then block size.");
            return {0, fileInfos, errInfos};
        }
        TarHeader *header = reinterpret_cast<TarHeader *>(buff);
        bool isValid = CheckIfTarBlockValid(buff, sizeof(buff), header, ret);
        if (!isValid) {
            return {ret, fileInfos, errInfos};
        }
        string entryName(header->name, strnlen(header->name, TNAME_LEN));
        off_t fileSize = HandleTarBuffer(string(buff, BLOCK_SIZE), entryName, info);
        auto result = ParseFileByTypeFlag(header->typeFlag, info);
        if ((ret = DealParseTarFileResult(result, fileSize, info.fullPath, fileInfos, errInfos)) != 0) {
            return {ret, fileInfos, errInfos};
        }
    }

    return {ret, fileInfos, errInfos};
}

int UntarFile::DealIncreParseTarFileResult(const std::tuple<int, bool, ErrFileInfo> &result,
    const off_t fileSize, const std::string &fileName, EndFileInfo &fileInfos, ErrFileInfo &errInfos)
{
    auto [ret, isFilter, subErrInfo] = result;
    if (!isFilter) {
        fileInfos[fileName] = fileSize;
    }
    if (!subErrInfo.empty()) {
        errInfos.merge(subErrInfo);
    }
    if (ret != 0) {
        HILOGE("Failed to parse incremental file by type flag");
        return ret;
    }
    return 0;
}

std::tuple<int, EndFileInfo, ErrFileInfo> UntarFile::ParseIncrementalTarFile(const string &rootPath)
{
    // re-parse tar header
    rootPath_ = rootPath;
    char buff[BLOCK_SIZE] = {0};
    FileStatInfo info {};
    int ret = 0;
    if ((ret = CheckAndFillTarSize()) != 0) {
        return {ret, {}, {}};
    }
    EndFileInfo fileInfos;
    ErrFileInfo errFileInfo;
    do {
        readCnt_ = fread(buff, 1, BLOCK_SIZE, tarFilePtr_);
        if (readCnt_ < BLOCK_SIZE) {
            HILOGE("Parsing tar file completed, read data count is less then block size.");
            return {0, fileInfos, errFileInfo};
        }
        TarHeader *header = reinterpret_cast<TarHeader *>(buff);
        bool isValid = CheckIfTarBlockValid(buff, sizeof(buff), header, ret);
        if (!isValid) {
            return {ret, fileInfos, errFileInfo};
        }
        string entryName(header->name, strnlen(header->name, TNAME_LEN));
        off_t fileSize = HandleTarBuffer(string(buff, BLOCK_SIZE), entryName, info);
        auto result = ParseIncrementalFileByTypeFlag(header->typeFlag, info);
        ret = DealIncreParseTarFileResult(result, fileSize, info.fullPath, fileInfos, errFileInfo);
        if (ret != 0) {
            return {ret, fileInfos, errFileInfo};
        }
    } while (readCnt_ >= BLOCK_SIZE);

    return {ret, fileInfos, errFileInfo};
}

void UntarFile::MatchAregType(bool &isRightRes, FileStatInfo &info, ErrFileInfo &errFileInfo, bool &isFilter)
{
    info.fullPath = GenRealPath(rootPath_, info.fullPath);
    if (info.fullPath.length() >= PATH_MAX) {
        HILOGE("File path exceeds PATH_MAX : %{public}s, skip it", GetAnonyPath(info.fullPath).c_str());
        errFileInfo[info.fullPath].emplace_back(ERR_INVALID_PATH);
        if (fseeko(tarFilePtr_, pos_ + tarFileBlockCnt_ * BLOCK_SIZE, SEEK_SET) != 0) {
            HILOGE("Failed to skip file data, err = %{public}d", errno);
            isRightRes = false;
        }
        isFilter = true;
        return;
    }
    if (!BDir::IsFilePathValid(info.fullPath)) {
        HILOGE("Check file path : %{public}s err, path is forbidden", GetAnonyPath(info.fullPath).c_str());
        isRightRes = false;
        return;
    }
    errFileInfo = ParseRegularFile(info);
    isFilter = false;
}

void UntarFile::MatchDirType(bool &isRightRes, FileStatInfo &info, ErrFileInfo &errFileInfo, bool &isFilter)
{
    info.fullPath = GenRealPath(rootPath_, info.fullPath);
    if (!BDir::IsFilePathValid(info.fullPath)) {
        HILOGE("Check file path : %{public}s err, path is forbidden", GetAnonyPath(info.fullPath).c_str());
        isRightRes = false;
        return;
    }
    errFileInfo = CreateDir(info.fullPath, info.mode);
    isFilter = false;
}

void UntarFile::MatchGnuTypeLongName(bool &isRightRes, FileStatInfo &info, ErrFileInfo &errFileInfo, bool &isFilter)
{
    auto result = ReadLongName(info);
    if (!BDir::IsFilePathValid(info.fullPath) || !BDir::IsFilePathValid(info.longName)) {
        HILOGE("Check file path : %{public}s or long name : %{public}s err, path is forbidden",
            GetAnonyPath(info.fullPath).c_str(), GetAnonyPath(info.longName).c_str());
        isRightRes = false;
        return;
    }
    errFileInfo = std::get<SECOND_PARAM>(result);
    isFilter = true;
    isRightRes = (std::get<FIRST_PARAM>(result) == ERR_OK) ? true : false;
}

void UntarFile::MatchExtHeader(bool &isRightRes, FileStatInfo &info, bool &isFilter)
{
    auto [err, LongName] = ParsePaxBlock(info);
    if (err != ERR_OK) {
        isRightRes = false;
        return;
    }
    CheckLongName(LongName, info);
    isFilter = true;
}

void UntarFile::MatchDefault(bool &isRightRes, FileStatInfo &info)
{
    if (fseeko(tarFilePtr_, tarFileBlockCnt_ * BLOCK_SIZE, SEEK_CUR) != 0) {
        HILOGE("Failed to fseeko of %{private}s, err = %{public}d", info.fullPath.c_str(), errno);
        isRightRes = false;
    }
}

tuple<int, bool, ErrFileInfo> UntarFile::ParseFileByTypeFlag(char typeFlag, FileStatInfo &info)
{
    HILOGD("untar file: %{public}s, rootPath: %{public}s", GetAnonyPath(info.fullPath).c_str(), rootPath_.c_str());
    bool isFilter = true;
    ErrFileInfo errFileInfo;
    bool isRightRes = true;
    switch (typeFlag) {
        case REGTYPE:
        case AREGTYPE:
            MatchAregType(isRightRes, info, errFileInfo, isFilter);
            break;
        case SYMTYPE:
            break;
        case DIRTYPE:
            MatchDirType(isRightRes, info, errFileInfo, isFilter);
            break;
        case GNUTYPE_LONGNAME:
            MatchGnuTypeLongName(isRightRes, info, errFileInfo, isFilter);
            break;
        case EXTENSION_HEADER:
            MatchExtHeader(isRightRes, info, isFilter);
            break;
        default:
            MatchDefault(isRightRes, info);
    }
    if (!isRightRes) {
        return {DEFAULT_ERR, true, {{info.fullPath, {DEFAULT_ERR}}}};
    }
    return {0, isFilter, errFileInfo};
}

bool UntarFile::DealFileTag(ErrFileInfo &errFileInfo,
    FileStatInfo &info, bool &isFilter, const std::string &tmpFullPath)
{
    if (!includes_.empty() && includes_.find(tmpFullPath) == includes_.end()) { // not in includes
        if (fseeko(tarFilePtr_, pos_ + tarFileBlockCnt_ * BLOCK_SIZE, SEEK_SET) != 0) {
            HILOGE("Failed to fseeko of %{private}s, err = %{public}d", info.fullPath.c_str(), errno);
            errFileInfo[info.fullPath].emplace_back(ERR_FSEEKO);
            return false;
        }
        isFilter = true;
        return true;
    }
    info.fullPath = GenRealPath(rootPath_, info.fullPath);
    if (info.fullPath.length() >= PATH_MAX) {
        HILOGE("File path exceeds PATH_MAX : %{public}s, skip it", GetAnonyPath(info.fullPath).c_str());
        errFileInfo[info.fullPath].emplace_back(ERR_INVALID_PATH);
        if (fseeko(tarFilePtr_, pos_ + tarFileBlockCnt_ * BLOCK_SIZE, SEEK_SET) != 0) {
            HILOGE("Failed to skip file data, err = %{public}d", errno);
            return false;
        }
        isFilter = true;
        return true;
    }
    if (!BDir::IsFilePathValid(info.fullPath)) {
        HILOGE("Check file path : %{public}s err, path is forbidden", GetAnonyPath(info.fullPath).c_str());
        errFileInfo[info.fullPath].emplace_back(ERR_INVALID_PATH);
        return false;
    }
    errFileInfo = ParseRegularFile(info);
    if (errFileInfo.find(info.fullPath) != errFileInfo.end() && errFileInfo[info.fullPath].size() > 0 &&
        errFileInfo[info.fullPath][0] == ERR_INVALID_TAR) {
        return false;
    }
    isFilter = false;
    return true;
}

std::tuple<int, bool, ErrFileInfo> UntarFile::MatchIncrementalScenario(bool isFilter, ErrFileInfo &errFileInfo,
    string tmpFullPath, char typeFlag, FileStatInfo &info)
{
    switch (typeFlag) {
        case REGTYPE:
        case AREGTYPE: {
            if (!DealFileTag(errFileInfo, info, isFilter, tmpFullPath)) {
                return {DEFAULT_ERR, true, errFileInfo};
            }
            break;
        }
        case SYMTYPE:
            break;
        case DIRTYPE:
            info.fullPath = GenRealPath(rootPath_, info.fullPath);
            if (!BDir::IsFilePathValid(info.fullPath)) {
                HILOGE("Check file path : %{public}s err, path is forbidden", GetAnonyPath(info.fullPath).c_str());
                return {DEFAULT_ERR, true, {{info.fullPath, {ERR_INVALID_PATH}}}};
            }
            errFileInfo = CreateDir(info.fullPath, info.mode);
            isFilter = false;
            break;
        case GNUTYPE_LONGNAME: {
            auto result = ReadLongName(info);
            if (!BDir::IsFilePathValid(info.fullPath)) {
                HILOGE("Check file path : %{public}s err, path is forbidden", GetAnonyPath(info.fullPath).c_str());
                return {DEFAULT_ERR, true, {{info.fullPath, {ERR_INVALID_PATH}}}};
            }
            return {std::get<FIRST_PARAM>(result), isFilter, std::get<SECOND_PARAM>(result)};
            break;
        }
        case EXTENSION_HEADER: { // pax x header
            auto [err, LongName] = ParsePaxBlock(info);
            if (err == ERR_OK) {
                CheckLongName(LongName, info);
                return {err, true, errFileInfo};
            }
            return {err, isFilter, {{info.fullPath, {ERR_PARSE_PAX}}}};
            break;
        }
        default: {
            if (fseeko(tarFilePtr_, tarFileBlockCnt_ * BLOCK_SIZE, SEEK_CUR) != 0) {
                HILOGE("Failed to fseeko of %{private}s, err = %{public}d", info.fullPath.c_str(), errno);
                return {DEFAULT_ERR, true, {{info.fullPath, {ERR_FSEEKO}}}};
            }
            break;
        }
    }
    return {0, isFilter, errFileInfo};
}

std::tuple<int, bool, ErrFileInfo> UntarFile::ParseIncrementalFileByTypeFlag(char typeFlag, FileStatInfo &info)
{
    HILOGD("untar file: %{public}s, rootPath: %{public}s", GetAnonyPath(info.fullPath).c_str(), rootPath_.c_str());
    string tmpFullPath = info.fullPath;
    bool isFilter = true;
    ErrFileInfo errFileInfo;
    RTrimNull(tmpFullPath);
    return MatchIncrementalScenario(isFilter, errFileInfo, tmpFullPath, typeFlag, info);
}

void UntarFile::SetFileTime(int fd, FileStatInfo &info, ErrFileInfo &errFileInfo)
{
    if (info.mtime == 0) {
        return;
    }
    struct timespec ts[2];
    if (info.atime != 0) {
        ts[0].tv_sec = info.atime;
        ts[0].tv_nsec = info.atimeNsec;
    } else {
        struct stat attr;
        if (fstat(fd, &attr) != 0) {
            errFileInfo[info.fullPath].emplace_back(errno);
            HILOGE("Failed to get stat of %{public}s, err = %{public}d",
                GetAnonyPath(info.fullPath).c_str(), errno);
            ts[0].tv_sec = info.mtime;
            ts[0].tv_nsec = info.mtimeNsec;
        } else {
            ts[0].tv_sec = attr.st_atime;
            ts[0].tv_nsec = 0;
        }
    }
    ts[1].tv_sec = info.mtime;
    ts[1].tv_nsec = info.mtimeNsec;
    if (futimens(fd, ts) != 0) {
        errFileInfo[info.fullPath].emplace_back(errno);
        HILOGE("Failed to set mtime of %{public}s, err = %{public}d",
            GetAnonyPath(info.fullPath).c_str(), errno);
    }
}

ErrFileInfo UntarFile::ParseRegularFile(FileStatInfo &info)
{
    ErrFileInfo errFileInfo;
    FILE *destFile = CreateFile(info.fullPath);
    if (destFile != nullptr) {
        if (!UnTarFileInner(destFile)) {
            errFileInfo[info.fullPath].emplace_back(ERR_INVALID_TAR);
            HILOGE("UnTarFileInner fail path:%{public}s", GetAnonyPath(info.fullPath).c_str());
            (void)fclose(destFile);
            fseeko(tarFilePtr_, pos_ + tarFileBlockCnt_ * BLOCK_SIZE, SEEK_SET);
            return errFileInfo;
        }
        int fd = fileno(destFile);
        if (fd < 0) {
            HILOGE("Failed to get fd of %{public}s, err = %{public}d", GetAnonyPath(info.fullPath).c_str(), errno);
            errFileInfo[info.fullPath].emplace_back(errno);
        } else {
            if (fchmod(fd, info.mode) != 0) {
                HILOGE("Failed to chmod of %{public}s, err = %{public}d",
                    GetAnonyPath(info.fullPath).c_str(), errno);
                errFileInfo[info.fullPath].emplace_back(errno);
            }
            SetFileTime(fd, info, errFileInfo);
        }
        (void)fclose(destFile);
        fseeko(tarFilePtr_, pos_ + tarFileBlockCnt_ * BLOCK_SIZE, SEEK_SET);
    } else {
        HILOGE("Failed to create file %{public}s, err = %{public}d", GetAnonyPath(info.fullPath).c_str(), errno);
        errFileInfo[info.fullPath].emplace_back(errno);
        fseeko(tarFilePtr_, tarFileBlockCnt_ * BLOCK_SIZE, SEEK_CUR);
    }
    return errFileInfo;
}

bool UntarFile::UnTarFileInner(FILE *destFile)
{
    if (tarFilePtr_ == nullptr || destFile == nullptr || tarFileSize_ < 0) {
        HILOGE("tarFilePtr_ or destFile is nullptr or tarFileSize_ invalid");
        return false;
    }
    string destStr("");
    destStr.resize(READ_BUFF_SIZE);
    off_t remainSize = tarFileSize_;
    size_t readBuffSize = READ_BUFF_SIZE;
    size_t writeSize = READ_BUFF_SIZE;
    while (remainSize > 0 && writeSize > 0) {
        readBuffSize = (remainSize < READ_BUFF_SIZE) ? static_cast<size_t>(remainSize) :
            static_cast<size_t>(READ_BUFF_SIZE);
        auto readSize = fread(&destStr[0], sizeof(char), readBuffSize, tarFilePtr_);
        if (readSize == 0 && readBuffSize > 0) {
            HILOGE("Failed to fread");
            return false;
        }
        if (readSize > readBuffSize) {
            HILOGE("Invalid fread size");
            return false;
        }
        if (readSize != readBuffSize) {
            readBuffSize = readSize;
        }
        writeSize = 0;
        size_t fwriteSize = 0;
        do {
            fwriteSize = fwrite(&destStr[writeSize], sizeof(char), readBuffSize - writeSize, destFile);
            if (fwriteSize > readBuffSize - writeSize) {
                HILOGE("Invalid fwrite size");
                return false;
            }
            writeSize += fwriteSize;
        } while (writeSize < readBuffSize && fwriteSize > 0);
        remainSize -= static_cast<off_t>(writeSize);
    }
    if (remainSize > 0) {
        return false;
    }
    if (fflush(destFile) != 0) {
        HILOGE("Failed to flush, err = %{public}d", errno);
        return false;
    }
    return true;
}

bool UntarFile::VerifyChecksum(TarHeader &header)
{
    vector<uint8_t> buffer {};
    buffer.resize(sizeof(header));
    buffer.assign(reinterpret_cast<uint8_t *>(&header), reinterpret_cast<uint8_t *>(&header) + sizeof(header));
    int sum = 0;
    for (uint32_t index = 0; index < BLOCK_SIZE; ++index) {
        if (index < CHKSUM_BASE || index > CHKSUM_BASE + CHKSUM_LEN - 1) {
            // Standard tar checksum adds unsigned bytes.
            sum += (buffer[index] & 0xFF);
        } else {
            sum += BLANK_SPACE;
        }
    }
    string strChksum;
    strChksum.assign(buffer.begin(), buffer.end());
    return (sum == ParseOctalStr(&strChksum[0] + CHKSUM_BASE, CHKSUM_LEN));
}

bool UntarFile::IsValidTarBlock(TarHeader &header)
{
    // check magic && checksum
    if (strncmp(header.magic, TMAGIC.c_str(), TMAGIC_LEN - 1) == 0 && VerifyChecksum(header)) {
        return true;
    }
    HILOGE("Invalid tar block");
    return false;
}

string UntarFile::GenRealPath(const string &rootPath, const string &realName)
{
    if (rootPath.empty() || realName.empty()) {
        return "";
    }
    string realPath(rootPath);
    size_t len = realPath.length();
    if (realPath[len - 1] == '/') {
        realPath = realPath.substr(0, len - 1);
    }
    realPath.append((realName[0] == '/') ? realName : ("/" + realName));
    if (realPath[0] == '/') {
        realPath = realPath.substr(1, realPath.length());
    }
    return realPath;
}

ErrFileInfo UntarFile::CreateDir(string &path, mode_t mode)
{
    ErrFileInfo errFileInfo;
    if (path.empty()) {
        return errFileInfo;
    }
    size_t len = path.length();
    if (path[len - 1] == '/') {
        path[len - 1] = '\0';
    }
    if (access(path.c_str(), F_OK) != 0) {
        HILOGD("directory does not exist, path:%{public}s, err = %{public}d", GetAnonyPath(path).c_str(), errno);
        if (!ForceCreateDirectoryWithMode(path, mode)) {
            HILOGD("Failed to force create directory %{public}s, err = %{public}d", GetAnonyPath(path).c_str(), errno);
            errFileInfo[path].emplace_back(errno);
        }
    }
    return errFileInfo;
}

FILE *UntarFile::CreateFile(string &filePath)
{
    FILE *f = nullptr;
    char rpath[PATH_MAX] = {0};
    if (realpath(filePath.c_str(), rpath)) {
        f = fopen(filePath.c_str(), "wb+");
        if (f == nullptr) {
            HILOGE("Failed to create file %{public}s, err = %{public}d", GetAnonyPath(filePath).c_str(), errno);
        }
        return f;
    }

    uint32_t len = filePath.length();
    HILOGD("Failed to open file %{public}d, %{public}s, err = %{public}d, Will create", len,
        GetAnonyPath(filePath).c_str(), errno);
    size_t pos = filePath.rfind('/');
    if (pos == string::npos) {
        return nullptr;
    }

    string path = filePath.substr(0, pos);
    if (ForceCreateDirectory(path)) {
        if (!realpath(path.c_str(), rpath)) {
            HILOGE("Failed to access path %{public}s, err = %{public}d", GetAnonyPath(path).c_str(), errno);
            return nullptr;
        }
        f = fopen(filePath.c_str(), "wb+");
        if (f == nullptr) {
            HILOGE("Failed to open file %{public}s, err = %{public}d", GetAnonyPath(filePath).c_str(), errno);
        }
    }

    return f;
}

static bool ParsePaxRecordPrefix(const string &content, size_t pos, size_t lenEnd,
    uint32_t &recLen, size_t &prefixAndSpaceLen)
{
    string pathLen = content.substr(pos, lenEnd - pos);
    if (!ParsePaxRecordLen(pathLen, recLen)) {
        HILOGE("Invalid pax record length prefix.");
        return false;
    }
    prefixAndSpaceLen = lenEnd - pos + 1;
    if (recLen <= prefixAndSpaceLen) {
        HILOGE("Invalid pax record length %{public}u, prefixAndSpaceLen %{public}zu.",
            recLen, prefixAndSpaceLen);
        return false;
    }
    return true;
}

static bool HandlePaxRecord(const string &content, size_t valuePos, size_t valueLen,
    FileStatInfo &info, string &longName, int &err)
{
    if (valuePos > content.size() || valueLen > content.size() - valuePos) {
        return false;
    }
    string kvPair = content.substr(valuePos, valueLen);
    if (kvPair.empty() || kvPair.back() != '\n') {
        HILOGE("Invalid pax record: missing trailing newline.");
        return false;
    }
    size_t eqPos = kvPair.find('=');
    if (eqPos == string::npos || eqPos == 0) {
        HILOGE("Invalid pax record: missing key=value.");
        return false;
    }
    string key = kvPair.substr(0, eqPos);
    string value = kvPair.substr(eqPos + 1);
    HandlePaxKvPair(key, value, info, longName, err);
    return true;
}

static bool ParseSingleBlockPax(const string &content, FileStatInfo &info, string &longName,
    int &err, uint32_t &recLen, uint32_t &allLen, bool &isLongName, size_t &parsedRecords)
{
    size_t pos = 0;
    while (pos < BLOCK_SIZE) {
        if (content[pos] == '\0') {
            break;
        }
        size_t lenEnd = content.find(' ', pos);
        if (lenEnd == string::npos) {
            if (!IsAllDigits(content, pos, BLOCK_SIZE)) {
                HILOGE("Invalid pax block: missing space delimiter.");
                return false;
            }
            isLongName = true;
            allLen = BLOCK_SIZE + BLOCK_SIZE;
            return true;
        }
        size_t prefixAndSpaceLen = 0;
        if (!ParsePaxRecordPrefix(content, pos, lenEnd, recLen, prefixAndSpaceLen)) {
            return false;
        }
        allLen = static_cast<uint32_t>(pos) + recLen;
        if (allLen > BLOCK_SIZE) {
            isLongName = true;
            return true;
        }
        if (!HandlePaxRecord(content, lenEnd + 1, recLen - prefixAndSpaceLen, info, longName, err)) {
            return false;
        }
        ++parsedRecords;
        pos += recLen;
    }
    return true;
}

static bool InitPaxContent(uint32_t allLen, string &content, size_t &curSize, FILE *tarFilePtr)
{
    off_t curPos = ftello(tarFilePtr);
    if (curPos < static_cast<off_t>(BLOCK_SIZE)) {
        HILOGE("ftello failed");
        return false;
    }
    if (fseeko(tarFilePtr, curPos - static_cast<off_t>(BLOCK_SIZE), SEEK_SET) != 0) {
        HILOGE("fseeko failed");
        return false;
    }
    uint32_t blockCnt = (allLen + BLOCK_SIZE - 1) / BLOCK_SIZE;
    curSize = static_cast<size_t>(blockCnt) * BLOCK_SIZE;
    content.assign(curSize, '\0');
    auto readCnt = fread(&content[0], 1, curSize, tarFilePtr);
    if (readCnt < curSize) {
        HILOGE("Parsing tar file completed, read data count is less then block size.");
        return false;
    }
    return true;
}

static bool TryReadNextPaxBlock(string &content, size_t &curSize, FILE *tarFilePtr)
{
    if (curSize + BLOCK_SIZE > MAX_PAX_BLOCK_SIZE) {
        return false;
    }
    content.resize(curSize + BLOCK_SIZE, '\0');
    if (fread(&content[curSize], 1, BLOCK_SIZE, tarFilePtr) < BLOCK_SIZE) {
        return false;
    }
    curSize += BLOCK_SIZE;
    return true;
}

static bool ExpandPaxContent(string &content, size_t neededEnd, size_t &curSize, FILE *tarFilePtr)
{
    if (neededEnd > MAX_PAX_BLOCK_SIZE) {
        return false;
    }
    size_t extraBytes = ((neededEnd + BLOCK_SIZE - 1) / BLOCK_SIZE) * BLOCK_SIZE - curSize;
    content.resize(curSize + extraBytes, '\0');
    if (fread(&content[curSize], 1, extraBytes, tarFilePtr) < extraBytes) {
        return false;
    }
    curSize += extraBytes;
    return true;
}

static bool ParseExpandedPaxRecord(string &content, size_t &pos, size_t lenEnd, size_t &curSize,
    FILE *tarFilePtr, FileStatInfo &info, string &longName, int &err)
{
    uint32_t curRecLen = 0;
    size_t prefixAndSpaceLen = 0;
    if (!ParsePaxRecordPrefix(content, pos, lenEnd, curRecLen, prefixAndSpaceLen)) {
        return false;
    }
    if (curRecLen > curSize - pos &&
        !ExpandPaxContent(content, pos + curRecLen, curSize, tarFilePtr)) {
        return false;
    }
    if (!HandlePaxRecord(content, lenEnd + 1, curRecLen - prefixAndSpaceLen, info, longName, err)) {
        return false;
    }
    pos += curRecLen;
    return true;
}

std::tuple<int, std::string> UntarFile::ParsePaxBlock(FileStatInfo &info)
{
    int err = DEFAULT_ERR;
    char block[BLOCK_SIZE] = {0};
    if (tarFilePtr_ == nullptr) {
        HILOGE("tarFilePtr_ is null");
        return {DEFAULT_ERR, ""};
    }
    auto readCnt = fread(block, 1, BLOCK_SIZE, tarFilePtr_);
    if (readCnt < BLOCK_SIZE) {
        HILOGE("Parsing tar file completed, read data count is less then block size.");
        return {err, ""};
    }
    string content(block, BLOCK_SIZE);
    string longName = "";
    uint32_t recLen = 0;
    uint32_t allLen = 0;
    bool isLongName = false;
    size_t parsedRecords = 0;
    bool parseOk = ParseSingleBlockPax(content, info, longName, err, recLen, allLen, isLongName, parsedRecords);
    if (isLongName) {
        HILOGI("is long name");
        return GetLongName(recLen, allLen, info);
    }
    if (!parseOk || parsedRecords == 0) {
        return {DEFAULT_ERR, ""};
    }
    return {ERR_OK, longName};
}

void UntarFile::CheckLongName(std::string longName, FileStatInfo &info)
{
    if (!longName.empty() && longName.back() == '\n') {
        longName.pop_back();
        info.longName = longName;
    }
}

std::tuple<int, std::string> UntarFile::GetLongName(uint32_t recLen, uint32_t allLen, FileStatInfo &info)
{
    (void)recLen;
    int err = DEFAULT_ERR;
    if (allLen == 0 || allLen > MAX_PAX_BLOCK_SIZE) {
        HILOGE("Invalid pax total length %{public}u", allLen);
        return {err, ""};
    }
    string content;
    size_t curSize = 0;
    if (!InitPaxContent(allLen, content, curSize, tarFilePtr_)) {
        return {err, ""};
    }
    string longName = "";
    size_t pos = 0;
    bool parseFailed = false;
    size_t parsedRecords = 0;
    while (pos < curSize) {
        if (content[pos] == '\0') {
            break;
        }
        size_t lenEnd = content.find(' ', pos);
        if (lenEnd == string::npos) {
            if (!IsAllDigits(content, pos, curSize) ||
                !TryReadNextPaxBlock(content, curSize, tarFilePtr_)) {
                parseFailed = true;
                break;
            }
            continue;
        }
        if (!ParseExpandedPaxRecord(content, pos, lenEnd, curSize, tarFilePtr_,
            info, longName, err)) {
            parseFailed = true;
            break;
        }
        ++parsedRecords;
    }
    if (parseFailed || parsedRecords == 0) {
        return {DEFAULT_ERR, ""};
    }
    return {ERR_OK, longName};
}
} // namespace OHOS::FileManagement::Backup