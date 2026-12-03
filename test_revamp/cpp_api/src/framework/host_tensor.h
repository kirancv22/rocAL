// Copyright (c) 2025 Advanced Micro Devices, Inc.
//
// Pure-CPU tensor representation and comparison used as the common currency between a rocAL
// op output and its RPP oracle. No rocAL or RPP headers here on purpose, so this and its
// unit tests build anywhere.
#ifndef ROCAL_TEST_FRAMEWORK_HOST_TENSOR_H
#define ROCAL_TEST_FRAMEWORK_HOST_TENSOR_H

#include <cstddef>
#include <cstdint>
#include <vector>

namespace rocal_test {

enum class Backend { Host, Hip };
enum class DType { U8, F16, F32 };
enum class Layout { NHWC, NCHW };

// A decoded/augmented batch, always materialised to float on the host for comparison. The
// element values keep the native numeric range of the source dtype (U8 stays 0..255) so a
// per-dtype tolerance is meaningful.
struct HostTensor {
    std::vector<float> data;
    std::size_t n = 0, c = 0, h = 0, w = 0;
    Layout layout = Layout::NHWC;
    DType dtype = DType::U8;

    std::size_t numel() const { return n * c * h * w; }
};

// Result of an element-wise comparison.
struct TensorDiff {
    double max_abs_diff = 0.0;
    std::size_t num_exceeding = 0;   // elements whose abs diff exceeds the tolerance
    std::size_t total = 0;
    bool shape_mismatch = false;     // dims/layout/dtype differed; comparison not meaningful
};

// Compare two tensors element-wise. A shape/layout/dtype mismatch is reported as such rather
// than silently "passing" - it means the two sides are not comparable.
TensorDiff compare_near(const HostTensor& a, const HostTensor& b, double tol);

}  // namespace rocal_test

#endif  // ROCAL_TEST_FRAMEWORK_HOST_TENSOR_H
