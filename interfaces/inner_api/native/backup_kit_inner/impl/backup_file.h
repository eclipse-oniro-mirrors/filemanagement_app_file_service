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

#ifndef OHOS_FILEMGMT_BACKUP_FILE_H
#define OHOS_FILEMGMT_BACKUP_FILE_H

#include <set>
#include <string>
#include <unistd.h>
#include <utility>
#include <vector>

namespace OHOS::FileManagement::Backup {
struct BackupFile {
    std::string bundleName;
    std::string uri;
    int32_t fd = -1;
    int32_t manifestFd = -1;
    int32_t errCode = 0;
};

/**
 * @brief Close file descriptors owned by the backup service.
 *
 * A descriptor that appears more than once is closed only once, so that a
 * descriptor already released and reused by another thread is not closed by
 * accident.
 *
 * @param fds Descriptors to close; negative values are ignored.
 */
inline void CloseFileDescriptors(const std::vector<int> &fds)
{
    std::set<int> closedFds;
    for (int32_t fd : fds) {
        if (fd >= 0 && closedFds.insert(fd).second) {
            close(fd);
        }
    }
}

/**
 * @brief Close the descriptors carried by a batch of backup files.
 *
 * A descriptor shared by the main file and the manifest file, or by several
 * entries, is closed only once.
 *
 * @param files Files whose descriptors are owned by the backup service.
 */
inline void CloseBackupFileFds(const std::vector<BackupFile> &files)
{
    std::set<int> closedFds;
    for (const auto &file : files) {
        for (int32_t fd : {file.fd, file.manifestFd}) {
            if (fd >= 0 && closedFds.insert(fd).second) {
                close(fd);
            }
        }
    }
}

/**
 * @brief Owns the descriptors of one reported file batch.
 *
 * Call Release() once the descriptors have been handed over to the
 * application. Otherwise the descriptors are closed on destruction, which also
 * covers the case where the scheduled callback never runs.
 */
class BackupFileFdHolder final {
public:
    explicit BackupFileFdHolder(std::vector<BackupFile> files) : files_(std::move(files))
    {
    }

    ~BackupFileFdHolder()
    {
        Close();
    }

    BackupFileFdHolder(const BackupFileFdHolder &) = delete;
    BackupFileFdHolder &operator=(const BackupFileFdHolder &) = delete;

    /**
     * @brief Give up ownership without closing, after the descriptors have
     * been delivered to the application.
     */
    void Release()
    {
        for (auto &file : files_) {
            file.fd = -1;
            file.manifestFd = -1;
        }
    }

    /**
     * @brief Close all descriptors that have not been released.
     */
    void Close()
    {
        CloseBackupFileFds(files_);
        Release();
    }

private:
    std::vector<BackupFile> files_;
};
}  // namespace OHOS::FileManagement::Backup

#endif  // OHOS_FILEMGMT_BACKUP_FILE_H
