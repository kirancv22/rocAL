// Copyright (c) 2025 Advanced Micro Devices, Inc.
//
// Entry point for the rocAL C++ op-equivalence tests. GoogleTest owns argument parsing
// (--gtest_filter, --gtest_list_tests, etc); gtest_discover_tests uses --gtest_list_tests at
// build time to register one CTest case per TEST_P instantiation.
#include <gtest/gtest.h>

#include <string>

#include "framework/grid.h"
#include "framework/reporter.h"
#include "framework/rocal_pipeline.h"

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    // Banner records what decides attribution: the backend, the fixtures, and (when the
    // attribution arm is linked) the installed RPP version and the pinned reference SHA, so a
    // failing run names which kernel / reference it ran against.
    const std::string banner =
        std::string("backend : ") + rocal_test::ToString(rocal_test::CurrentBackend()) +
        "\nfixtures: " + rocal_test::FixtureDir() +
        "\n" + rocal_test::VersionBanner();
    rocal_test::InstallConsoleReporter(banner);
    return RUN_ALL_TESTS();
}
