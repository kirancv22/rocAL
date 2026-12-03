// Copyright (c) 2025 Advanced Micro Devices, Inc.
//
// Structural (non-augmentation) coverage: the decode path itself. Before trusting any op
// suite we check that DecodeFixture produces a tensor of the expected rank, batch, channel
// count and spatial size for every grid point, and that the data is in-range. This is the
// "Oracle C: structural" check from TESTING.md, and it isolates decode/layout regressions
// from op regressions.
#include "tests/op_test_base.h"

namespace rocal_test {
namespace {

class DecodeFixtureTest : public RocalOpTest {
 protected:
    // Not an augmentation; never skipped by the op skip list.
    std::string OpName() const override { return "DecodeFixture"; }
};

TEST_P(DecodeFixtureTest, ProducesWellFormedTensor) {
    const TestParam p = GetParam();
    const HostTensor t = DecodeFixture(fixture_dir(), p);

    EXPECT_EQ(t.n, 1u) << "batch size is pinned to 1 for the op suites";
    EXPECT_EQ(t.c, 3u) << "fixtures are 3-channel RGB JPEGs";
    EXPECT_GT(t.h, 0u);
    EXPECT_GT(t.w, 0u);
    EXPECT_EQ(t.layout, p.layout);
    EXPECT_EQ(t.numel(), t.n * t.c * t.h * t.w);

    for (float v : t.data) {
        EXPECT_GE(v, 0.0f);
        EXPECT_LE(v, 255.0f);
    }
}

INSTANTIATE_TEST_SUITE_P(Default, DecodeFixtureTest, ::testing::ValuesIn(GridU8()), NameOf);

}  // namespace
}  // namespace rocal_test
