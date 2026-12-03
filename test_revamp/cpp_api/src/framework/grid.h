// Copyright (c) 2025 Advanced Micro Devices, Inc.
//
// The parameter grid. The old shell driver swept `device x rgb` in nested loops with the
// size hardcoded; here those become axes of a single grid, so adding e.g. F16 adds coverage
// to every op at once. Pure CPU: no gtest/rocAL/RPP so the selftest can check it.
#ifndef ROCAL_TEST_FRAMEWORK_GRID_H
#define ROCAL_TEST_FRAMEWORK_GRID_H

#include <string>
#include <vector>

#include "framework/host_tensor.h"

namespace rocal_test {

// Size presets, mirroring RPP #11802's width classes. RPP kernels vectorise across the width,
// so the width relative to the SIMD/LDS tile is what exercises the tail/stride paths. These
// presets make the marshalling cross those boundaries instead of always hitting a clean tile:
//   Default    - clean, multiple-of-8 width (the fast path)
//   TailWidth  - width one short of a tile, so a partial tail remains after the vector loop
//   SubVector  - width narrower than a single vector, so the vector loop never runs
//   Odd        - odd, non-multiple-of-8 h and w, exercising stride/padding rounding
enum class Size { Default, TailWidth, SubVector, Odd };

// One point in the test grid.
struct TestParam {
    Backend backend = Backend::Host;
    DType dtype = DType::U8;
    Layout layout = Layout::NHWC;
    bool full_roi = true;      // full image ROI vs a reduced (inner) ROI
    Size size = Size::Default;
    std::size_t h = 48;
    std::size_t w = 48;

    // Output layout, to express rocAL's *fused* layout conversions (e.g. PKD3 input decoded,
    // PLN3/PLN1 output). Defaults to `layout` (no conversion). Only the fused-conversion grid
    // sets this differently.
    Layout out_layout = Layout::NHWC;
    bool fused_conversion = false;
};

// (h, w) for a size preset.
void SizeDims(Size s, std::size_t& h, std::size_t& w);

// The default grid. The backend axis is fixed at compile time: a build is either HIP or CPU
// (RPP is built one way), so there is no point enumerating a backend the binary cannot run.
// dtype x layout x roi x size are enumerated.
std::vector<TestParam> DefaultGrid();

// The fused layout-conversion grid: packed<->planar output conversions that a rocAL node can
// perform on the way out (PKD3->PLN3, PKD3->PLN1, PLN3->PKD3). Only ops that advertise a
// fused output layout instantiate over this; see TESTING.md's fused-path section.
std::vector<TestParam> FusedLayoutGrid();

// The backend this binary was built for (fixed at compile time; see DefaultGrid).
Backend CurrentBackend();

// Structured, greppable case name:
//   {Backend}_{DType}_{Layout}_{Roi}_{Size}
// e.g. "HIP_U8_PKD3_FullRoi_36x48". Used both as the GTest parameter-name suffix and by tier
// globs / --gtest_filter. Pure string builder, independent of gtest.
std::string ParamName(const TestParam& p);

const char* ToString(Backend b);
const char* ToString(DType d);
const char* ToString(Layout l);
const char* ToString(Size s);

}  // namespace rocal_test

#endif  // ROCAL_TEST_FRAMEWORK_GRID_H
