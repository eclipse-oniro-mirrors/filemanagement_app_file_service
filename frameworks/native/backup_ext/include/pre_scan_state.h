/**
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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
 * @file pre_scan_state.h
 * @brief 预扫描（onBackup 期间并行扫描 preBackupIncludes）的产物与会话状态。
 */

#ifndef OHOS_FILEMGMT_BACKUP_PRE_SCAN_STATE_H
#define OHOS_FILEMGMT_BACKUP_PRE_SCAN_STATE_H

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace OHOS::FileManagement::Backup {

/**
 * @brief 预扫描产物：已完成扫描的根及字节数。
 *
 * 成功时 scanRoots 为已完成扫描的根，阶段2据此剪枝；
 * 失败时由调用方终止备份；中止时阶段2不执行。
 */
struct PreScanResult {
    std::vector<std::string> scanRoots; ///< 已预扫描的根（阶段2据此剪除）
    int64_t bigFileBytes = 0;           ///< 预扫描大文件字节数
    int64_t smallFileBytes = 0;         ///< 预扫描小文件字节数
    bool isAborted = false;             ///< 是否因中止提前返回
    bool isFailed = false;              ///< 预扫描是否失败
    bool isTimedOut = false;            ///< 等待预扫描产物是否超时
    int32_t errorCode = 0;              ///< 预扫描失败错误码（BError::Codes 原始值）

    static PreScanResult Failed(int32_t code)
    {
        PreScanResult result;
        result.isFailed = true;
        result.errorCode = code;
        return result;
    }

    static PreScanResult Aborted()
    {
        PreScanResult result;
        result.isAborted = true;
        return result;
    }

    static PreScanResult TimedOut()
    {
        PreScanResult result;
        result.isTimedOut = true;
        return result;
    }

    static PreScanResult Success(std::vector<std::string> roots, int64_t bigBytes, int64_t smallBytes)
    {
        PreScanResult result;
        result.scanRoots = std::move(roots);
        result.bigFileBytes = bigBytes;
        result.smallFileBytes = smallBytes;
        return result;
    }

    std::string ToString() const
    {
        return "roots=" + std::to_string(scanRoots.size()) + ", big=" + std::to_string(bigFileBytes) +
               ", small=" + std::to_string(smallFileBytes) + ", failed=" + std::to_string(isFailed) +
               ", aborted=" + std::to_string(isAborted) + ", timedOut=" + std::to_string(isTimedOut) +
               ", err=" + std::to_string(errorCode);
    }
};

/**
 * @brief 预扫描会话状态，按会话创建，避免上一次会话的任务污染新会话。
 */
struct PreScanState {
    mutable std::mutex mutex;
    std::condition_variable stateCv;
    bool isDone = false;
    bool isAborted = false;
    PreScanResult result;

    bool RequestAbort()
    {
        {
            std::lock_guard<std::mutex> lock(mutex);
            if (isDone) {
                return false;
            }
            isAborted = true;
        }
        stateCv.notify_all();
        return true;
    }

    bool IsAborted() const
    {
        std::lock_guard<std::mutex> lock(mutex);
        return isAborted;
    }

    bool IsDone() const
    {
        std::lock_guard<std::mutex> lock(mutex);
        return isDone;
    }

    /**
     * @brief 等待预扫描中止或完成；中止时立即返回，不等当前扫描结束。
     */
    PreScanResult WaitResult()
    {
        std::unique_lock<std::mutex> lock(mutex);
        stateCv.wait(lock, [this] { return isDone || isAborted; });
        if (!isDone) {
            return PreScanResult::Aborted();
        }
        return result;
    }

    /**
     * @brief 带超时的产物等待；超时返回 isTimedOut，由调用方按失败处理。
     */
    PreScanResult WaitResultFor(int32_t timeoutMs)
    {
        std::unique_lock<std::mutex> lock(mutex);
        if (!stateCv.wait_for(lock, std::chrono::milliseconds(timeoutMs), [this] { return isDone || isAborted; })) {
            return PreScanResult::TimedOut();
        }
        if (!isDone) {
            return PreScanResult::Aborted();
        }
        return result;
    }

    /**
     * @brief 严格等待扫描线程完成（isDone），用于会话隔离；返回是否在超时内完成。
     */
    bool WaitDoneFor(int32_t timeoutMs)
    {
        std::unique_lock<std::mutex> lock(mutex);
        return stateCv.wait_for(lock, std::chrono::milliseconds(timeoutMs), [this] { return isDone; });
    }

    void Finish(PreScanResult finishResult)
    {
        {
            std::lock_guard<std::mutex> lock(mutex);
            isDone = true;
            result = std::move(finishResult);
        }
        stateCv.notify_all();
    }

    std::string ToString() const
    {
        std::lock_guard<std::mutex> lock(mutex);
        return "done=" + std::to_string(isDone) + ", aborted=" + std::to_string(isAborted) + ", " + result.ToString();
    }
};

} // namespace OHOS::FileManagement::Backup

#endif // OHOS_FILEMGMT_BACKUP_PRE_SCAN_STATE_H
