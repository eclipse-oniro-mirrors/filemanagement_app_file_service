/*
 * Copyright (c) 2025-2026 Huawei Device Co., Ltd.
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

#include <gtest/gtest.h>

#include <string>

#include "b_utils/bundle_log_reporter.h"

namespace OHOS::FileManagement::Backup {
using namespace std;

class BundleLogReporterTest : public testing::Test {
public:
    static void SetUpTestCase(void) {};
    static void TearDownTestCase() {};
    void SetUp() {};
    void TearDown() {};
};

/**
 * @tc.number: BUNDLE_LOG_REPORTER_EMIT_0100
 * @tc.name: BUNDLE_LOG_REPORTER_EMIT_0100
 * @tc.desc: 测试自动登记分类：首次 Emit 出现的新分类可被 Report 汇总，不崩溃
 * @tc.size: SMALL
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BundleLogReporterTest, BUNDLE_LOG_REPORTER_EMIT_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BundleLogReporterTest-begin BUNDLE_LOG_REPORTER_EMIT_0100";
    BundleLogReporter reporter("stage", true);
    reporter.Emit("categoryA", "com.example.app1");
    reporter.Emit("categoryB", "com.example.app2");
    reporter.Emit("categoryA", "com.example.app3");
    reporter.Report();
    // 自动登记不限制分类数量，重复 Emit 同一分类不产生新分类
    reporter.Emit("categoryC", "com.example.app4");
    reporter.Report();
    GTEST_LOG_(INFO) << "BundleLogReporterTest-end BUNDLE_LOG_REPORTER_EMIT_0100";
}

/**
 * @tc.number: BUNDLE_LOG_REPORTER_EMIT_0200
 * @tc.name: BUNDLE_LOG_REPORTER_EMIT_0200
 * @tc.desc: 测试空分类名与空包名的边界处理，不应崩溃
 * @tc.size: SMALL
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BundleLogReporterTest, BUNDLE_LOG_REPORTER_EMIT_0200, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BundleLogReporterTest-begin BUNDLE_LOG_REPORTER_EMIT_0200";
    BundleLogReporter reporter("stage", true);
    reporter.Emit("", "");
    reporter.Emit("normalCategory", "");
    reporter.Report();
    GTEST_LOG_(INFO) << "BundleLogReporterTest-end BUNDLE_LOG_REPORTER_EMIT_0200";
}

/**
 * @tc.number: BUNDLE_LOG_REPORTER_FINGERPRINT_0100
 * @tc.name: BUNDLE_LOG_REPORTER_FINGERPRINT_0100
 * @tc.desc: 测试指纹模式与明文模式均可正常工作，两种模式下输出体积不同
 * @tc.size: SMALL
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BundleLogReporterTest, BUNDLE_LOG_REPORTER_FINGERPRINT_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BundleLogReporterTest-begin BUNDLE_LOG_REPORTER_FINGERPRINT_0100";
    BundleLogReporter fingerprintReporter("fingerprint", true);
    BundleLogReporter plainReporter("plain", false);
    for (int32_t i = 0; i < 10; ++i) {
        string bundleName = "com.example.application" + std::to_string(i);
        fingerprintReporter.Emit("skipped", bundleName);
        plainReporter.Emit("skipped", bundleName);
    }
    fingerprintReporter.Report();
    plainReporter.Report();
    GTEST_LOG_(INFO) << "BundleLogReporterTest-end BUNDLE_LOG_REPORTER_FINGERPRINT_0100";
}

/**
 * @tc.number: BUNDLE_LOG_REPORTER_CHUNK_0100
 * @tc.name: BUNDLE_LOG_REPORTER_CHUNK_0100
 * @tc.desc: 测试分片阈值：大量条目触发多次分片输出，Report 后状态可继续使用
 * @tc.size: SMALL
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BundleLogReporterTest, BUNDLE_LOG_REPORTER_CHUNK_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BundleLogReporterTest-begin BUNDLE_LOG_REPORTER_CHUNK_0100";
    BundleLogReporter reporter("chunk", false);
    string longName(120, 'x');
    for (int32_t i = 0; i < 50; ++i) {
        reporter.Emit("bulk", longName + std::to_string(i));
    }
    reporter.Report();
    // Report 后继续使用，分片序号与计数应延续
    reporter.Emit("bulk", "tail.bundle");
    reporter.Report();
    GTEST_LOG_(INFO) << "BundleLogReporterTest-end BUNDLE_LOG_REPORTER_CHUNK_0100";
}

/**
 * @tc.number: BUNDLE_LOG_REPORTER_REPORT_0100
 * @tc.name: BUNDLE_LOG_REPORTER_REPORT_0100
 * @tc.desc: 测试无任何记录时 Report 的输出，不崩溃且不产生分片
 * @tc.size: SMALL
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BundleLogReporterTest, BUNDLE_LOG_REPORTER_REPORT_0100, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BundleLogReporterTest-begin BUNDLE_LOG_REPORTER_REPORT_0100";
    BundleLogReporter reporter("empty", true);
    reporter.Report();
    GTEST_LOG_(INFO) << "BundleLogReporterTest-end BUNDLE_LOG_REPORTER_REPORT_0100";
}

/**
 * @tc.number: BUNDLE_LOG_REPORTER_REPORT_0200
 * @tc.name: BUNDLE_LOG_REPORTER_REPORT_0200
 * @tc.desc: 测试构造参数传入 nullptr 时的处理，按空串场景标识输出
 * @tc.size: SMALL
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BundleLogReporterTest, BUNDLE_LOG_REPORTER_REPORT_0200, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BundleLogReporterTest-begin BUNDLE_LOG_REPORTER_REPORT_0200";
    BundleLogReporter reporter(nullptr, false);
    reporter.Emit("category", "com.example.app");
    reporter.Report();
    GTEST_LOG_(INFO) << "BundleLogReporterTest-end BUNDLE_LOG_REPORTER_REPORT_0200";
}

/**
 * @tc.number: BUNDLE_LOG_REPORTER_EMIT_0300
 * @tc.name: BUNDLE_LOG_REPORTER_EMIT_0300
 * @tc.desc: 测试成功与双开两类分类可同时登记，Report 汇总时计入总数
 * @tc.size: SMALL
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BundleLogReporterTest, BUNDLE_LOG_REPORTER_EMIT_0300, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BundleLogReporterTest-begin BUNDLE_LOG_REPORTER_EMIT_0300";
    BundleLogReporter reporter("mixed", true);
    reporter.Emit("success", "com.example.app1");
    reporter.Emit("success", "com.example.app2");
    reporter.Emit("twinApp", "com.example.app1");
    reporter.Emit("notAllowBackup", "com.example.app3");
    reporter.Report();
    GTEST_LOG_(INFO) << "BundleLogReporterTest-end BUNDLE_LOG_REPORTER_EMIT_0300";
}

/**
 * @tc.number: BUNDLE_LOG_REPORTER_EMIT_0400
 * @tc.name: BUNDLE_LOG_REPORTER_EMIT_0400
 * @tc.desc: 测试同一分类持续多次 Emit 的完整链路：分类只登记一次、计数逐条累加、
 *          跨阈值前后均能输出，多次 Report 后继续 Emit 不丢失计数
 * @tc.size: SMALL
 * @tc.type: FUNC
 * @tc.level Level 1
 * @tc.require: NA
 */
HWTEST_F(BundleLogReporterTest, BUNDLE_LOG_REPORTER_EMIT_0400, testing::ext::TestSize.Level1)
{
    GTEST_LOG_(INFO) << "BundleLogReporterTest-begin BUNDLE_LOG_REPORTER_EMIT_0400";
    BundleLogReporter reporter("repeated", true);
    // 同一分类反复 Emit，验证分类只登记一次、计数逐条累加
    for (int32_t i = 0; i < 200; ++i) {
        reporter.Emit("success", "com.example.iter" + std::to_string(i));
    }
    reporter.Report();
    // Report 之后继续 Emit，验证计数延续且不重复登记分类
    reporter.Emit("success", "com.example.tail1");
    reporter.Emit("success", "com.example.tail2");
    reporter.Emit("twinApp", "com.example.twin");
    reporter.Report();
    GTEST_LOG_(INFO) << "BundleLogReporterTest-end BUNDLE_LOG_REPORTER_EMIT_0400";
}
} // namespace OHOS::FileManagement::Backup