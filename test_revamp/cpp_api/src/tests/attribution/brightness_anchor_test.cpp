// Copyright (c) 2025 Advanced Micro Devices, Inc.
//
// Anchor attribution suite: the three-way differential that can tell a rocAL fault from an RPP
// fault. For a curated "anchor" set of ops it computes, on the *same* decoded buffer:
//
//   A = rocAL output            (rocal_api.h + librocal)        - what rocAL produced
//   K = direct rppt_* call      (rpp.h + librpp, in-process)    - the kernel on the same input
//   R = independent reference   (vendored RPP #11802 model)     - the definition, no kernel
//
// and turns (A~K, K~R, A~R) into a verdict (see framework/attribution.h and TESTING.md). The
// broad op grid only runs A-vs-K and so always attributes a mismatch to rocAL; this anchor arm
// is the only place a failure can be pinned on RPP (A==K but K!=R).
//
// R reuses RPP's own reference model, included through the ROCAL_RPP_REFERENCE_DIR indirection
// (default: the vendored copy) at the stable prefix "reference/<op>_ref.hpp" - the same prefix
// upstream uses, so migrating rocAL into the monorepo is a one-line CMake repoint.
#include "tests/op_test_base.h"

#include <vector>

#include "framework/attribution.h"
#include "rocal_api.h"

#include "rpp.h"
#include "rppdefs.h"
#include "reference/brightness_ref.hpp"   // vendored independent reference R (rpptest::)

namespace rocal_test {
namespace {

constexpr float kAlpha = 1.90f;
constexpr float kBeta = 20.0f;

// Independent reference R: run RPP #11802's brightness_reference (no rppt_* call) on the decoded
// buffer, laid out exactly as the oracle lays out K so the three outputs are directly comparable.
HostTensor RefBrightness(const HostTensor& decoded, float alpha, float beta) {
    const std::size_t elems = decoded.numel();
    std::vector<Rpp8u> src(elems), dst(elems, 0);
    for (std::size_t i = 0; i < elems; ++i) {
        float v = decoded.data[i];
        v = v < 0.f ? 0.f : (v > 255.f ? 255.f : v);
        src[i] = static_cast<Rpp8u>(v + 0.5f);
    }
    RpptDesc desc(static_cast<Rpp32u>(decoded.n), static_cast<Rpp32u>(decoded.c),
                  static_cast<Rpp32u>(decoded.h), static_cast<Rpp32u>(decoded.w), U8,
                  decoded.layout == Layout::NHWC ? NHWC : NCHW);

    std::vector<RpptROI> roi(decoded.n);
    for (std::size_t i = 0; i < decoded.n; ++i) {
        roi[i].xywhROI.xy.x = 0;
        roi[i].xywhROI.xy.y = 0;
        roi[i].xywhROI.roiWidth = static_cast<int>(decoded.w);
        roi[i].xywhROI.roiHeight = static_cast<int>(decoded.h);
    }

    rpptest::brightness_reference<Rpp8u>(src.data(), desc, dst.data(), desc, rpptest::DType::U8,
                                         roi.data(), XYWH,
                                         static_cast<double>(alpha), static_cast<double>(beta));

    HostTensor ref = decoded;
    for (std::size_t i = 0; i < elems; ++i) ref.data[i] = static_cast<float>(dst[i]);
    return ref;
}

bool Near(const HostTensor& a, const HostTensor& b, double tol) {
    const TensorDiff d = compare_near(a, b, tol);
    return !d.shape_mismatch && d.num_exceeding == 0;
}

// Curated anchor subset: full ROI, the clean and the odd size, both layouts. Small on purpose -
// R is the expensive arm and anchors are meant to be a handful of well-understood cases.
std::vector<TestParam> AnchorGrid() {
    std::vector<TestParam> out;
    for (const auto& p : DefaultGrid()) {
        if (p.dtype == DType::U8 && p.full_roi &&
            (p.size == Size::Default || p.size == Size::Odd)) {
            out.push_back(p);
        }
    }
    return out;
}

class BrightnessAnchorTest : public RocalOpTest {
 protected:
    std::string OpName() const override { return "Brightness"; }
};

TEST_P(BrightnessAnchorTest, ThreeWayDifferentialAttributesTheFault) {
    const TestParam p = GetParam();
    const double tol = ToleranceFor(p, OpClass::PointwiseInt);

    const HostTensor decoded = DecodeFixture(fixture_dir(), p);
    const HostTensor A = RunOp(fixture_dir(), p, [&](RocalContext ctx, RocalTensor in) {
        return rocalBrightnessFixed(ctx, in, kAlpha, kBeta, /*is_output=*/true,
                                    /*conditional_execution=*/1,
                                    ToRocalLayout(p.layout), ToRocalOutputType(p.dtype));
    });
    const HostTensor K = CallRppBrightness(decoded, kAlpha, kBeta);
    const HostTensor R = RefBrightness(decoded, kAlpha, kBeta);

    const Verdict v = Attribute(Near(A, K, tol), Near(K, R, tol), Near(A, R, tol));

    // The verdict is always reported (banner records the RPP version + reference SHA), so a
    // failing anchor case names the guilty layer rather than just "not equal".
    EXPECT_TRUE(IsPass(v))
        << "attribution verdict: " << ToString(v) << " -- " << Explain(v) << "\n"
        << "  A~K=" << Near(A, K, tol) << " K~R=" << Near(K, R, tol)
        << " A~R=" << Near(A, R, tol) << " (tol=" << tol << ")\n"
        << "  maxdiff A-vs-K=" << compare_near(A, K, tol).max_abs_diff
        << " K-vs-R=" << compare_near(K, R, tol).max_abs_diff;
}

INSTANTIATE_TEST_SUITE_P(Anchor, BrightnessAnchorTest, ::testing::ValuesIn(AnchorGrid()), NameOf);

}  // namespace
}  // namespace rocal_test
