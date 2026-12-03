// Copyright (c) 2025 Advanced Micro Devices, Inc.
#include "framework/tolerance.h"

namespace rocal_test {

double ToleranceFor(const TestParam& p, OpClass op_class) {
    // Base tolerance by dtype, expressed in the U8 (0..255) value range.
    double base;
    switch (p.dtype) {
        case DType::U8:  base = 1.0; break;   // one quantisation step
        case DType::F16: base = 2.0; break;   // half precision rounding
        case DType::F32: base = 0.5; break;
    }

    switch (op_class) {
        case OpClass::PointwiseInt:
            return base;                 // near-exact
        case OpClass::PointwiseFloat:
            return base * 2.0;
        case OpClass::Geometric:
            return base + 4.0;           // interpolation rounding differences
    }
    return base;
}

}  // namespace rocal_test
