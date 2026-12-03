// Copyright (c) 2025 Advanced Micro Devices, Inc.
//
// Per-dtype, per-op-class comparison tolerance. The rule (recorded in TESTING.md): pointwise
// integer ops should be near-exact; geometric ops that interpolate will not be bit-exact
// where rocAL's path and a direct rppt_* call round differently. Pure CPU.
#ifndef ROCAL_TEST_FRAMEWORK_TOLERANCE_H
#define ROCAL_TEST_FRAMEWORK_TOLERANCE_H

#include "framework/grid.h"

namespace rocal_test {

enum class OpClass {
    PointwiseInt,   // brightness, contrast, exposure, ... exact-ish on integer paths
    PointwiseFloat, // ops whose math is inherently float
    Geometric,      // resize/rotate/warp - interpolation, looser
};

// Absolute tolerance in the tensor's native value range (U8 is 0..255).
double ToleranceFor(const TestParam& p, OpClass op_class);

}  // namespace rocal_test

#endif  // ROCAL_TEST_FRAMEWORK_TOLERANCE_H
