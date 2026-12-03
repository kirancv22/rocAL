// Copyright (c) 2025 Advanced Micro Devices, Inc.
//
// Non-RPP node suites. node_uniform_distribution, node_normal_distribution and
// node_python_function do not route to an rppt_* kernel, so the RPP oracle does not apply.
// Their correctness is asserted with a *property / contract* oracle instead of a pixel match
// (see TESTING.md, "Fused-path and non-RPP ops"):
//
//   * UniformDistribution - every sample lies inside the requested [lo, hi] range, and with a
//     fixed seed the output is reproducible run-to-run.
//   * NormalDistribution  - the sample mean and standard deviation match the requested
//     parameters within statistical bounds (fixed seed).
//   * PythonFunction      - the reference is the Python callable itself; that belongs to the
//     Phase 2 Python harness (pybind), so here it is a documented, skipped contract placeholder
//     rather than a faked C++ reference.
#include "tests/op_test_base.h"

#include <cmath>
#include <vector>

#include "rocal_api.h"
#include "rocal_api_parameters.h"

namespace rocal_test {
namespace {

// A single FP32 point: these nodes produce float samples, and the statistical properties do
// not depend on the layout/size sweep the pixel ops need.
std::vector<TestParam> Fp32Point() {
    TestParam p;
    p.backend = CurrentBackend();
    p.dtype = DType::F32;
    p.layout = Layout::NHWC;
    p.out_layout = Layout::NHWC;
    p.full_roi = true;
    p.size = Size::Default;
    SizeDims(p.size, p.h, p.w);
    return {p};
}

double Mean(const std::vector<float>& v) {
    double s = 0.0;
    for (float x : v) s += x;
    return v.empty() ? 0.0 : s / static_cast<double>(v.size());
}

double StdDev(const std::vector<float>& v, double mean) {
    if (v.size() < 2) return 0.0;
    double s = 0.0;
    for (float x : v) s += (x - mean) * (x - mean);
    return std::sqrt(s / static_cast<double>(v.size()));
}

// --- uniform distribution --------------------------------------------------------------
constexpr float kUniformLo = -5.0f;
constexpr float kUniformHi = 7.0f;

class UniformDistributionTest : public RocalOpTest {
 protected:
    std::string OpName() const override { return "UniformDistribution"; }
};

TEST_P(UniformDistributionTest, SamplesStayInRangeAndAreReproducible) {
    const TestParam p = GetParam();

    rocalSetSeed(1234u);
    std::vector<float> range = {kUniformLo, kUniformHi};
    const HostTensor a = RunOp(fixture_dir(), p, [&](RocalContext ctx, RocalTensor in) {
        return rocalUniformDistribution(ctx, in, /*is_output=*/true, range);
    });

    // Property 1: every sample is inside the requested range.
    for (float x : a.data) {
        EXPECT_GE(x, kUniformLo);
        EXPECT_LE(x, kUniformHi);
    }

    // Property 2: with the same seed the output reproduces bit-for-bit.
    rocalSetSeed(1234u);
    std::vector<float> range2 = {kUniformLo, kUniformHi};
    const HostTensor b = RunOp(fixture_dir(), p, [&](RocalContext ctx, RocalTensor in) {
        return rocalUniformDistribution(ctx, in, /*is_output=*/true, range2);
    });
    EXPECT_TENSOR_NEAR(a, b, 0.0);
}

INSTANTIATE_TEST_SUITE_P(Default, UniformDistributionTest,
                         ::testing::ValuesIn(Fp32Point()), NameOf);

// --- normal distribution ---------------------------------------------------------------
constexpr float kNormalMean = 3.0f;
constexpr float kNormalStd = 2.0f;

class NormalDistributionTest : public RocalOpTest {
 protected:
    std::string OpName() const override { return "NormalDistribution"; }
};

TEST_P(NormalDistributionTest, SampleMeanAndStdMatchParameters) {
    const TestParam p = GetParam();

    rocalSetSeed(4321u);
    const HostTensor a = RunOp(fixture_dir(), p, [&](RocalContext ctx, RocalTensor in) {
        return rocalNormalDistribution(ctx, in, /*is_output=*/true, kNormalMean, kNormalStd);
    });

    ASSERT_FALSE(a.data.empty());
    const double n = static_cast<double>(a.data.size());
    const double mean = Mean(a.data);
    const double sd = StdDev(a.data, mean);

    // Statistical bounds: the standard error of the mean is std/sqrt(N); 5 sigma keeps this
    // a non-flaky assertion while still catching a wrong mean. N here is large (H*W*C).
    const double mean_tol = 5.0 * kNormalStd / std::sqrt(n);
    EXPECT_NEAR(mean, kNormalMean, mean_tol);
    // The sample std should be within 10% of the requested std for this sample size.
    EXPECT_NEAR(sd, kNormalStd, 0.10 * kNormalStd);
}

INSTANTIATE_TEST_SUITE_P(Default, NormalDistributionTest,
                         ::testing::ValuesIn(Fp32Point()), NameOf);

// --- python function (contract placeholder) --------------------------------------------
class PythonFunctionTest : public RocalOpTest {
 protected:
    std::string OpName() const override { return "PythonFunction"; }
};

TEST_P(PythonFunctionTest, ReferenceIsThePythonCallable) {
    GTEST_SKIP() << "node_python_function's oracle is the Python callable itself; it is "
                    "asserted in the Phase 2 Python (pybind) harness, not from C++. This "
                    "placeholder records the contract so the node is not silently untested.";
}

INSTANTIATE_TEST_SUITE_P(Default, PythonFunctionTest,
                         ::testing::ValuesIn(Fp32Point()), NameOf);

}  // namespace
}  // namespace rocal_test
