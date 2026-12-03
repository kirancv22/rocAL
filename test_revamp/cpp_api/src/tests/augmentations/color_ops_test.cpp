// Copyright (c) 2025 Advanced Micro Devices, Inc.
//
// Color-op equivalence suites (gamma, contrast, exposure). Each follows the brightness
// reference pattern in brightness_test.cpp: run the rocAL *Fixed op over the grid and compare
// against the matching rppt_* call in-process. These are pointwise ops, so they use the
// PointwiseInt tolerance class on the U8 grid.
#include "tests/op_test_base.h"

#include "rocal_api.h"

namespace rocal_test {
namespace {

// --- gamma -----------------------------------------------------------------------------
constexpr float kGamma = 0.6f;

class GammaTest : public RocalOpTest {
 protected:
    std::string OpName() const override { return "Gamma"; }
};

TEST_P(GammaTest, MatchesRppOracle) {
    const TestParam p = GetParam();
    const HostTensor decoded = DecodeFixture(fixture_dir(), p);
    const HostTensor actual = RunOp(fixture_dir(), p, [&](RocalContext ctx, RocalTensor in) {
        return rocalGammaFixed(ctx, in, kGamma, /*is_output=*/true,
                               ToRocalLayout(p.layout), ToRocalOutputType(p.dtype));
    });
    const HostTensor expected = CallRppGamma(decoded, kGamma);
    EXPECT_TENSOR_NEAR(actual, expected, ToleranceFor(p, OpClass::PointwiseInt));
}

INSTANTIATE_TEST_SUITE_P(Default, GammaTest, ::testing::ValuesIn(GridU8()), NameOf);

// --- contrast --------------------------------------------------------------------------
constexpr float kContrastFactor = 2.96f;
constexpr float kContrastCenter = 128.0f;

class ContrastTest : public RocalOpTest {
 protected:
    std::string OpName() const override { return "Contrast"; }
};

TEST_P(ContrastTest, MatchesRppOracle) {
    const TestParam p = GetParam();
    const HostTensor decoded = DecodeFixture(fixture_dir(), p);
    const HostTensor actual = RunOp(fixture_dir(), p, [&](RocalContext ctx, RocalTensor in) {
        return rocalContrastFixed(ctx, in, kContrastFactor, kContrastCenter, /*is_output=*/true,
                                  ToRocalLayout(p.layout), ToRocalOutputType(p.dtype));
    });
    const HostTensor expected = CallRppContrast(decoded, kContrastFactor, kContrastCenter);
    EXPECT_TENSOR_NEAR(actual, expected, ToleranceFor(p, OpClass::PointwiseInt));
}

INSTANTIATE_TEST_SUITE_P(Default, ContrastTest, ::testing::ValuesIn(GridU8()), NameOf);

// --- exposure --------------------------------------------------------------------------
constexpr float kExposure = 1.4f;

class ExposureTest : public RocalOpTest {
 protected:
    std::string OpName() const override { return "Exposure"; }
};

TEST_P(ExposureTest, MatchesRppOracle) {
    const TestParam p = GetParam();
    const HostTensor decoded = DecodeFixture(fixture_dir(), p);
    const HostTensor actual = RunOp(fixture_dir(), p, [&](RocalContext ctx, RocalTensor in) {
        return rocalExposureFixed(ctx, in, kExposure, /*is_output=*/true,
                                  ToRocalLayout(p.layout), ToRocalOutputType(p.dtype));
    });
    const HostTensor expected = CallRppExposure(decoded, kExposure);
    EXPECT_TENSOR_NEAR(actual, expected, ToleranceFor(p, OpClass::PointwiseInt));
}

INSTANTIATE_TEST_SUITE_P(Default, ExposureTest, ::testing::ValuesIn(GridU8()), NameOf);

// --- color temperature -----------------------------------------------------------------
constexpr int kColorTempAdjustment = 40;  // node passes this straight to rppt_color_temperature

class ColorTemperatureTest : public RocalOpTest {
 protected:
    std::string OpName() const override { return "ColorTemperature"; }
};

TEST_P(ColorTemperatureTest, MatchesRppOracle) {
    const TestParam p = GetParam();
    const HostTensor decoded = DecodeFixture(fixture_dir(), p);
    const HostTensor actual = RunOp(fixture_dir(), p, [&](RocalContext ctx, RocalTensor in) {
        return rocalColorTempFixed(ctx, in, kColorTempAdjustment, /*is_output=*/true,
                                   ToRocalLayout(p.layout), ToRocalOutputType(p.dtype));
    });
    const HostTensor expected = CallRppColorTemperature(decoded, kColorTempAdjustment);
    EXPECT_TENSOR_NEAR(actual, expected, ToleranceFor(p, OpClass::PointwiseInt));
}

INSTANTIATE_TEST_SUITE_P(Default, ColorTemperatureTest, ::testing::ValuesIn(GridU8()), NameOf);

}  // namespace
}  // namespace rocal_test
