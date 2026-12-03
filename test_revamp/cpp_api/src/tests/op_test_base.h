// Copyright (c) 2025 Advanced Micro Devices, Inc.
//
// Shared base for the parameterised op suites. An op suite derives RocalOpTest, uses the
// DefaultGrid (or a filtered subset), and compares RunOp(...) against its rppt_* oracle.
#ifndef ROCAL_TEST_TESTS_OP_TEST_BASE_H
#define ROCAL_TEST_TESTS_OP_TEST_BASE_H

#include <gtest/gtest.h>

#include <string>
#include <sys/stat.h>
#include <vector>

#include "framework/grid.h"
#include "framework/rocal_pipeline.h"
#include "framework/rpp_oracle.h"
#include "framework/skip_list.h"
#include "framework/tensor_assert.h"
#include "framework/tolerance.h"

namespace rocal_test {

inline bool DirExists(const std::string& path) {
    struct stat st{};
    return stat(path.c_str(), &st) == 0 && (st.st_mode & S_IFDIR);
}

class RocalOpTest : public ::testing::TestWithParam<TestParam> {
 protected:
    // The op token used to match the Phase 0 skip list, e.g. "Brightness". The skip list uses
    // case-name prefixes, so returning the op name skips every grid point of a ticketed op.
    // Suites that need finer control may override OpName() to return a fuller case name.
    virtual std::string OpName() const = 0;

    void SetUp() override {
        const std::string reason = SkipReason(OpName());
        if (!reason.empty()) {
            GTEST_SKIP() << "on Phase 0 skip list ('" << reason
                         << "'); run with ROCAL_RUN_SKIPPED=1 to force it";
        }
        fixture_dir_ = FixtureDir();
        if (!DirExists(fixture_dir_)) {
            GTEST_SKIP() << "fixture directory not found: " << fixture_dir_
                         << " (set ROCAL_TEST_FIXTURES or generate fixtures first)";
        }
    }
    const std::string& fixture_dir() const { return fixture_dir_; }

 private:
    std::string fixture_dir_;
};

// GTest parameter-name generator: the structured, greppable name from the grid.
inline std::string NameOf(const ::testing::TestParamInfo<TestParam>& info) {
    return ParamName(info.param);
}

// The oracle currently materialises U8, so the suites instantiate over the U8 slice of the
// grid. Wider dtypes join as the oracle gains them.
inline std::vector<TestParam> GridU8() {
    std::vector<TestParam> out;
    for (const auto& p : DefaultGrid()) {
        if (p.dtype == DType::U8) out.push_back(p);
    }
    return out;
}

}  // namespace rocal_test

#endif  // ROCAL_TEST_TESTS_OP_TEST_BASE_H
