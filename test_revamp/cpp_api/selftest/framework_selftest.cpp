// Copyright (c) 2025 Advanced Micro Devices, Inc.
//
// Pure-CPU checks of the test framework itself: the tensor comparator, the parameter grid,
// the case-name formatter and the tolerance table. These need neither rocAL nor RPP nor a
// GPU, so they build and run anywhere and guard the harness the op suites rely on.

#include <gtest/gtest.h>

#include <fstream>
#include <set>
#include <string>
#include <vector>

#include "framework/grid.h"
#include "framework/skip_list.h"
#include "framework/tensor_assert.h"
#include "framework/tolerance.h"

using namespace rocal_test;

namespace {

HostTensor MakeTensor(std::size_t n, std::size_t c, std::size_t h, std::size_t w,
                      float fill, Layout layout = Layout::NHWC, DType dt = DType::U8) {
    HostTensor t;
    t.n = n; t.c = c; t.h = h; t.w = w;
    t.layout = layout; t.dtype = dt;
    t.data.assign(n * c * h * w, fill);
    return t;
}

}  // namespace

TEST(CompareNear, IdenticalTensorsPass) {
    auto a = MakeTensor(1, 3, 4, 5, 10.0f);
    auto b = MakeTensor(1, 3, 4, 5, 10.0f);
    const TensorDiff d = compare_near(a, b, 0.0);
    EXPECT_FALSE(d.shape_mismatch);
    EXPECT_EQ(d.num_exceeding, 0u);
    EXPECT_EQ(d.max_abs_diff, 0.0);
    EXPECT_EQ(d.total, a.data.size());
}

TEST(CompareNear, WithinToleranceHasNoExceedance) {
    auto a = MakeTensor(1, 1, 2, 2, 10.0f);
    auto b = MakeTensor(1, 1, 2, 2, 10.9f);
    const TensorDiff d = compare_near(a, b, 1.0);
    EXPECT_EQ(d.num_exceeding, 0u);
    EXPECT_NEAR(d.max_abs_diff, 0.9, 1e-6);
}

TEST(CompareNear, BeyondToleranceCountsExceedance) {
    auto a = MakeTensor(1, 1, 2, 2, 0.0f);
    auto b = MakeTensor(1, 1, 2, 2, 255.0f);
    const TensorDiff d = compare_near(a, b, 1.0);
    EXPECT_EQ(d.num_exceeding, a.data.size());
    EXPECT_NEAR(d.max_abs_diff, 255.0, 1e-6);
}

TEST(CompareNear, ShapeMismatchIsReportedNotPassed) {
    auto a = MakeTensor(1, 3, 4, 5, 10.0f);
    auto b = MakeTensor(1, 3, 4, 6, 10.0f);
    const TensorDiff d = compare_near(a, b, 100.0);
    EXPECT_TRUE(d.shape_mismatch);
}

TEST(CompareNear, LayoutMismatchIsReported) {
    auto a = MakeTensor(1, 3, 4, 5, 10.0f, Layout::NHWC);
    auto b = MakeTensor(1, 3, 4, 5, 10.0f, Layout::NCHW);
    const TensorDiff d = compare_near(a, b, 100.0);
    EXPECT_TRUE(d.shape_mismatch);
}

TEST(TensorAssertMacro, PassesAndFailsCorrectly) {
    auto a = MakeTensor(1, 1, 2, 2, 5.0f);
    auto b = MakeTensor(1, 1, 2, 2, 5.4f);
    EXPECT_TRUE(TensorsNear(a, b, 0.5));
    EXPECT_FALSE(TensorsNear(a, MakeTensor(1, 1, 2, 2, 50.0f), 0.5));
}

TEST(Grid, DefaultGridEnumeratesDtypeLayoutRoiSize) {
    const auto grid = DefaultGrid();
    // 3 dtypes x 2 layouts x 2 ROIs x 4 size presets = 48 points, single compile-time backend.
    EXPECT_EQ(grid.size(), 48u);
    for (const auto& p : grid) {
        EXPECT_GT(p.h, 0u);
        EXPECT_GT(p.w, 0u);
    }
}

TEST(Grid, SizePresetsCoverCleanTailSubVectorAndOdd) {
    std::size_t h = 0, w = 0;
    SizeDims(Size::Default, h, w);
    EXPECT_EQ(w % 8u, 0u);                 // clean multiple-of-8 width
    SizeDims(Size::TailWidth, h, w);
    EXPECT_NE(w % 8u, 0u);                 // leaves a tail
    SizeDims(Size::SubVector, h, w);
    EXPECT_LT(w, 8u);                      // narrower than a vector
    SizeDims(Size::Odd, h, w);
    EXPECT_EQ(h % 2u, 1u);                 // odd height
    EXPECT_NE(w % 8u, 0u);
}

TEST(Grid, FusedLayoutGridMarksConversionAndNamesIt) {
    const auto grid = FusedLayoutGrid();
    ASSERT_FALSE(grid.empty());
    for (const auto& p : grid) {
        EXPECT_TRUE(p.fused_conversion);
        EXPECT_NE(p.layout, p.out_layout);
        // The fused conversion is visible in the greppable name (e.g. PKD3toPLN3).
        EXPECT_NE(ParamName(p).find("to"), std::string::npos);
    }
}

TEST(Grid, ParamNameIsStructuredAndUnique) {
    const auto grid = DefaultGrid();
    std::set<std::string> names;
    for (const auto& p : grid) names.insert(ParamName(p));
    // Every grid point must produce a distinct, greppable name.
    EXPECT_EQ(names.size(), grid.size());
    // Spot-check the format of one.
    TestParam p;
    p.backend = Backend::Hip; p.dtype = DType::U8; p.layout = Layout::NHWC;
    p.full_roi = true; p.size = Size::Default; p.h = 2; p.w = 224;
    EXPECT_EQ(ParamName(p), "HIP_U8_PKD3_FullRoi_Default_2x224");
}

TEST(Tolerance, IntegerPointwiseTighterThanGeometric) {
    TestParam p;
    p.dtype = DType::U8;
    EXPECT_LT(ToleranceFor(p, OpClass::PointwiseInt),
              ToleranceFor(p, OpClass::Geometric));
}

TEST(Tolerance, F16LooserThanF32ForSameOpClass) {
    TestParam f16; f16.dtype = DType::F16;
    TestParam f32; f32.dtype = DType::F32;
    EXPECT_GT(ToleranceFor(f16, OpClass::PointwiseInt),
              ToleranceFor(f32, OpClass::PointwiseInt));
}

TEST(SkipList, PrefixMatchSkipsAllGridPointsOfAnOp) {
    const std::vector<std::string> entries = {"ResizeCropMirror", "Phase", "BitwiseAnd"};
    // Equals or starts-with matches; unrelated ops do not.
    // Qualify: GoogleTest also declares a global IsSkipped().
    EXPECT_TRUE(rocal_test::IsSkipped("Phase", entries));
    EXPECT_TRUE(rocal_test::IsSkipped("ResizeCropMirror", entries));
    EXPECT_TRUE(rocal_test::IsSkipped("ResizeCropMirror_rgb_host", entries));
    EXPECT_FALSE(rocal_test::IsSkipped("Brightness", entries));
    // A prefix of an entry must NOT match (don't skip "Bitwise" for a "BitwiseAnd" entry).
    EXPECT_FALSE(rocal_test::IsSkipped("Bitwise", entries));
}

TEST(SkipList, ParsesCommentsAndBlankLines) {
    const std::string path =
        std::string(::testing::TempDir()) + "/rocal_skip_list_selftest.txt";
    {
        std::ofstream out(path);
        out << "# header comment\n\n"
            << "ResizeCropMirror   # inline comment + ticket\n"
            << "   Phase\n";
    }
    const auto entries = rocal_test::LoadSkipList(path);
    ASSERT_EQ(entries.size(), 2u);
    EXPECT_EQ(entries[0], "ResizeCropMirror");
    EXPECT_EQ(entries[1], "Phase");
}
