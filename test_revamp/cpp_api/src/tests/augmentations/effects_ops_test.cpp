// Copyright (c) 2025 Advanced Micro Devices, Inc.
//
// Effects op-equivalence suite (vignette). Follows the brightness reference pattern: run the
// rocAL *Fixed op over the grid and compare against the matching rppt_* call in-process. The
// vignette node passes its single sdev parameter straight to rppt_vignette, so this is a clean
// A-vs-K marshalling check; it uses the PointwiseInt tolerance on the U8 grid.
#include "tests/op_test_base.h"

#include "rocal_api.h"

namespace rocal_test {
namespace {

// --- vignette --------------------------------------------------------------------------
constexpr float kVignetteSdev = 75.0f;

class VignetteTest : public RocalOpTest {
 protected:
    std::string OpName() const override { return "Vignette"; }
};

TEST_P(VignetteTest, MatchesRppOracle) {
    const TestParam p = GetParam();
    const HostTensor decoded = DecodeFixture(fixture_dir(), p);
    const HostTensor actual = RunOp(fixture_dir(), p, [&](RocalContext ctx, RocalTensor in) {
        return rocalVignetteFixed(ctx, in, kVignetteSdev, /*is_output=*/true,
                                  ToRocalLayout(p.layout), ToRocalOutputType(p.dtype));
    });
    const HostTensor expected = CallRppVignette(decoded, kVignetteSdev);
    EXPECT_TENSOR_NEAR(actual, expected, ToleranceFor(p, OpClass::PointwiseInt));
}

INSTANTIATE_TEST_SUITE_P(Default, VignetteTest, ::testing::ValuesIn(GridU8()), NameOf);

}  // namespace
}  // namespace rocal_test
