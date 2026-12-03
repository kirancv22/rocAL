// Copyright (c) 2025 Advanced Micro Devices, Inc.
//
// Reference op-equivalence suite. This is the worked example every other op suite follows:
//   1. DecodeFixture(dir, p)          -> the exact decoded buffer the op receives.
//   2. RunOp(dir, p, <rocal op>)      -> rocAL's output for this grid point.
//   3. CallRpp<Op>(decoded, params)   -> the same rppt_* call in-process (the oracle).
//   4. EXPECT_TENSOR_NEAR(actual, expected, ToleranceFor(p, op_class)).
// The shared RPP kernel cancels, leaving rocAL + amd_rpp marshalling under test.
#include "tests/op_test_base.h"

#include "rocal_api.h"

namespace rocal_test {
namespace {

constexpr float kAlpha = 1.90f;  // brightness multiplier
constexpr float kBeta = 20.0f;   // brightness offset

class BrightnessTest : public RocalOpTest {
 protected:
    std::string OpName() const override { return "Brightness"; }
};

TEST_P(BrightnessTest, MatchesRppOracle) {
    const TestParam p = GetParam();

    const HostTensor decoded = DecodeFixture(fixture_dir(), p);

    const HostTensor actual = RunOp(fixture_dir(), p, [&](RocalContext ctx, RocalTensor in) {
        return rocalBrightnessFixed(ctx, in, kAlpha, kBeta, /*is_output=*/true,
                                    /*conditional_execution=*/1,
                                    ToRocalLayout(p.layout), ToRocalOutputType(p.dtype));
    });

    const HostTensor expected = CallRppBrightness(decoded, kAlpha, kBeta);

    EXPECT_TENSOR_NEAR(actual, expected, ToleranceFor(p, OpClass::PointwiseInt));
}

INSTANTIATE_TEST_SUITE_P(Default, BrightnessTest, ::testing::ValuesIn(GridU8()), NameOf);

}  // namespace
}  // namespace rocal_test
