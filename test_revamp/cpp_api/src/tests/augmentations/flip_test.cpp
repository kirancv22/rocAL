// Copyright (c) 2025 Advanced Micro Devices, Inc.
//
// Geometric (non-color) op suite: flip. This is the worked example for the Geometric op
// class, following the same shape as brightness_test.cpp but using the Geometric tolerance
// (which allows a little slack for boundary handling across the rocAL / RPP marshalling).
// Flip is a pure index permutation, so the oracle and rocAL output should match closely.
#include "tests/op_test_base.h"

#include "rocal_api.h"

namespace rocal_test {
namespace {

constexpr int kHorizontal = 1;  // mirror left-right
constexpr int kVertical = 0;

class FlipTest : public RocalOpTest {
 protected:
    std::string OpName() const override { return "Flip"; }
};

TEST_P(FlipTest, MatchesRppOracle) {
    const TestParam p = GetParam();
    const HostTensor decoded = DecodeFixture(fixture_dir(), p);

    const HostTensor actual = RunOp(fixture_dir(), p, [&](RocalContext ctx, RocalTensor in) {
        return rocalFlipFixed(ctx, in, kHorizontal, kVertical, /*is_output=*/true,
                              /*depth_flag=*/0, ToRocalLayout(p.layout),
                              ToRocalOutputType(p.dtype));
    });

    const HostTensor expected = CallRppFlip(decoded, kHorizontal, kVertical);

    EXPECT_TENSOR_NEAR(actual, expected, ToleranceFor(p, OpClass::Geometric));
}

INSTANTIATE_TEST_SUITE_P(Default, FlipTest, ::testing::ValuesIn(GridU8()), NameOf);

}  // namespace
}  // namespace rocal_test
