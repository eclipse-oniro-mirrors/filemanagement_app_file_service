/*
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

#ifndef OHOS_FILEMGMT_BACKUP_EXT_RUNTIME_CONFIG_H
#define OHOS_FILEMGMT_BACKUP_EXT_RUNTIME_CONFIG_H

#include <cstdint>
#include <mutex>
#include <shared_mutex>
#include <set>
#include <string>
#include <vector>

#include "want.h"

namespace OHOS::FileManagement::Backup {
/**
 * @brief 扩展运行期配置
 *
 * 进程级单例，集中保存备份扩展在打开文件失败时需要跳过的错误码。
 * 错误码由 enhanceService 下发、SA 按应用解析后经 Want 透传，扩展连接时加载一次，
 * 之后扩展内所有打开文件失败的判定（含文件回传与打包 tar）均读取该配置。
 *
 * 无权限错误码（{@link BConstants::ERRNO_NO_PERMISSION}）为原有默认跳过项，
 * 始终生效，与下发列表取并集。
 */
class ExtRuntimeConfig {
public:
    ExtRuntimeConfig(const ExtRuntimeConfig &) = delete;
    ExtRuntimeConfig &operator=(const ExtRuntimeConfig &) = delete;
    ExtRuntimeConfig(ExtRuntimeConfig &&) = delete;
    ExtRuntimeConfig &operator=(ExtRuntimeConfig &&) = delete;

    /**
     * @brief 获取进程级单例
     *
     * @return 单例引用
     */
    static ExtRuntimeConfig &GetInstance();

    /**
     * @brief 从扩展连接时收到的 Want 中解析并加载运行期配置
     *
     * @param want 扩展 OnConnect 收到的 Want
     * @note 线程安全；在扩展连接阶段调用一次，未下发对应参数时按空列表处理
     */
    void InitFromWant(const AAFwk::Want &want);

    /**
     * @brief 用指定的错误码列表重置需跳过的错误码集合
     *
     * @param errnoList 需跳过的错误码列表
     * @note 线程安全；无论列表是否为空，都以本次内容整体替换现有集合
     */
    void LoadSkipErrno(const std::vector<int> &errnoList);

    /**
     * @brief 判断打开文件失败的错误码是否可跳过
     *
     * @param errCode 打开失败的错误码
     * @return 需跳过返回 true
     * @note 线程安全；无权限错误码始终返回 true
     */
    bool IsSkipErrno(int32_t errCode) const;

    /**
     * @brief 清空需跳过的错误码集合
     *
     * @note 线程安全；会话结束时调用，避免下一轮沿用本轮下发的内容
     */
    void ClearSkipErrno();

    /**
     * @brief 获取当前需跳过的错误码集合，供维测使用
     *
     * @return 需跳过的错误码集合（不含默认的无权限错误码）
     * @note 线程安全
     */
    std::set<int32_t> GetSkipErrno() const;

private:
    ExtRuntimeConfig() = default;
    ~ExtRuntimeConfig() = default;

    // 本类所有配置项共用此读写锁：连接期写入一次，运行期多处并发读取
    mutable std::shared_mutex configLock_;
    std::set<int32_t> skipErrno_;
};
} // namespace OHOS::FileManagement::Backup

#endif // OHOS_FILEMGMT_BACKUP_EXT_RUNTIME_CONFIG_H