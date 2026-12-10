/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef OHOS_FILEMGMT_BACKUP_RESTORE_INTEGRITY_CHECK_PARALLEL_H
#define OHOS_FILEMGMT_BACKUP_RESTORE_INTEGRITY_CHECK_PARALLEL_H

#include <cstddef>
#include <map>
#include <string>
#include <sys/types.h>
#include <utility>
#include <vector>

#include "untar_file.h"

namespace OHOS::FileManagement::Backup {
namespace BIntegrityCheck {

/**
 * @brief 索引文件信息，路径映射到文件大小与是否已迁移
 */
using IdxFileInfo = std::map<std::string, std::pair<off_t, bool>>;

/**
 * @brief 恢复前检查的分片结果
 */
struct TmpDirCheckShardResult {
    std::vector<std::pair<std::string, off_t>> migratedFiles; // 已迁移文件及大小
    ErrFileInfo errFiles;                                     // 路径到错误码集合
};

/**
 * @brief 恢复后检查的分片结果
 */
struct RestoreCheckShardResult {
    // 指向 endFileInfos_ 的 key，该 map 在合并完成前保持只读
    std::vector<std::pair<const std::string *, int>> errInfos;
};

/**
 * @brief 根据待检查文件数计算并行度
 *
 * @param total 待检查文件数
 *
 * @return size_t 并行度，取值 1 到 INTEGRITY_CHECK_MAX_WORKERS
 */
size_t GetIntegrityCheckWorkerCount(size_t total);

/**
 * @brief 按 map 连续区间切分并执行恢复前检查，阻塞到全部分片完成
 *
 * @param items 待检查的索引 map
 * @param workerCount 分片数
 * @param shardResults 分片结果容器，由调用方分配，大小等于 workerCount
 */
void RunTmpDirCheckShards(const IdxFileInfo &items,
                          size_t workerCount,
                          std::vector<TmpDirCheckShardResult> &shardResults);

/**
 * @brief 按 map 连续区间切分并执行恢复后检查，阻塞到全部分片完成
 *
 * @param items 待检查的索引 map
 * @param workerCount 分片数
 * @param shardResults 分片结果容器，由调用方分配，大小等于 workerCount
 */
void RunRestoreCheckShards(const EndFileInfo &items,
                           size_t workerCount,
                           std::vector<RestoreCheckShardResult> &shardResults);

/**
 * @brief 在调用线程合并恢复前检查结果
 *
 * @param shardResults 分片结果，迁移路径会被移动
 * @param endFileInfos 合并目标 map
 * @param errFiles 合并目标错误集合
 */
void MergeTmpDirCheckResults(std::vector<TmpDirCheckShardResult> &shardResults,
                             EndFileInfo &endFileInfos,
                             ErrFileInfo &errFiles);

/**
 * @brief 在调用线程合并恢复后检查结果
 *
 * @param shardResults 分片结果
 * @param errFiles 合并目标错误路径
 * @param errFileInfos 合并目标错误码集合
 */
void MergeRestoreCheckResults(const std::vector<RestoreCheckShardResult> &shardResults,
                              std::vector<std::string> &errFiles,
                              std::map<std::string, std::vector<int>> &errFileInfos);
} // namespace BIntegrityCheck
} // namespace OHOS::FileManagement::Backup
#endif
