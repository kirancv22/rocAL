// Copyright (c) 2025 Advanced Micro Devices, Inc.
//
// A compact console reporter, modelled on RPP #11802's framework/reporter.hpp. The op grid
// produces many cases, most passing or skipped, so GoogleTest's one-block-per-case output
// buries the few lines that matter. This prints:
//   * a banner naming the backend, fixtures and the RPP / reference versions that decide
//     attribution (so a failing run records which kernel / reference it ran against),
//   * every failure in full where it happens (the attribution verdict included),
//   * one summary line per suite, and a final tally.
// Skipped cases are only counted; the skip list is the record of what they are.
//
// It replaces only GoogleTest's console printer: --gtest_list_tests and --gtest_output=xml|json
// are untouched, so CTest/gtest_discover_tests and CI integrations work unchanged. Set
// ROCAL_TEST_PLAIN_OUTPUT=1 to keep stock GoogleTest output instead.
#ifndef ROCAL_TEST_FRAMEWORK_REPORTER_H
#define ROCAL_TEST_FRAMEWORK_REPORTER_H

#include <gtest/gtest.h>

#include <cstdlib>
#include <string>
#include <vector>

namespace rocal_test {

class ConsoleReporter : public ::testing::EmptyTestEventListener {
 public:
    explicit ConsoleReporter(std::string banner) : banner_(std::move(banner)) {}

    void OnTestProgramStart(const ::testing::UnitTest& unit) override {
        std::printf("================ rocAL C++ tests ================\n%s\n", banner_.c_str());
        std::printf("%d test(s) across %d suite(s)\n\n", unit.test_to_run_count(),
                    unit.test_suite_to_run_count());
    }

    void OnTestSuiteStart(const ::testing::TestSuite&) override {
        suite_pass_ = suite_fail_ = suite_skip_ = 0;
    }

    void OnTestEnd(const ::testing::TestInfo& info) override {
        const auto* result = info.result();
        if (result->Skipped()) {
            ++suite_skip_;
            return;
        }
        if (result->Passed()) {
            ++suite_pass_;
            return;
        }
        ++suite_fail_;
        const std::string name = std::string(info.test_suite_name()) + "/" + info.name();
        failed_cases_.push_back(name);
        std::printf("[ FAILED ] %s\n", name.c_str());
        for (int i = 0; i < result->total_part_count(); ++i) {
            const auto& part = result->GetTestPartResult(i);
            if (part.failed()) std::printf("    %s\n", part.message());
        }
    }

    void OnTestSuiteEnd(const ::testing::TestSuite& suite) override {
        std::printf("[ %-7s ] %s: %d passed, %d failed, %d skipped\n",
                    suite_fail_ ? "SUITE" : "ok", suite.name(), suite_pass_, suite_fail_,
                    suite_skip_);
    }

    void OnTestProgramEnd(const ::testing::UnitTest& unit) override {
        std::printf("\n================ summary ================\n");
        std::printf("passed  : %d\n", unit.successful_test_count());
        std::printf("skipped : %d (on the skip list)\n", unit.skipped_test_count());
        std::printf("failed  : %d\n", unit.failed_test_count());
        for (const auto& c : failed_cases_) std::printf("  FAILED %s\n", c.c_str());
    }

 private:
    std::string banner_;
    int suite_pass_ = 0, suite_fail_ = 0, suite_skip_ = 0;
    std::vector<std::string> failed_cases_;
};

// Install the console reporter unless ROCAL_TEST_PLAIN_OUTPUT=1. Call after InitGoogleTest.
inline void InstallConsoleReporter(const std::string& banner) {
    const char* plain = std::getenv("ROCAL_TEST_PLAIN_OUTPUT");
    if (plain != nullptr && std::string(plain) == "1") return;
    auto& listeners = ::testing::UnitTest::GetInstance()->listeners();
    delete listeners.Release(listeners.default_result_printer());
    listeners.Append(new ConsoleReporter(banner));
}

}  // namespace rocal_test

#endif  // ROCAL_TEST_FRAMEWORK_REPORTER_H
