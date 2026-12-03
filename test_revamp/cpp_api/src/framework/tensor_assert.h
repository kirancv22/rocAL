// Copyright (c) 2025 Advanced Micro Devices, Inc.
//
// GTest glue over the pure comparator. Separated from host_tensor.h so the comparison logic
// itself stays free of gtest.
#ifndef ROCAL_TEST_FRAMEWORK_TENSOR_ASSERT_H
#define ROCAL_TEST_FRAMEWORK_TENSOR_ASSERT_H

#include <gtest/gtest.h>

#include "framework/host_tensor.h"

namespace rocal_test {

inline ::testing::AssertionResult TensorsNear(const HostTensor& actual,
                                              const HostTensor& expected,
                                              double tol) {
    const TensorDiff d = compare_near(actual, expected, tol);
    if (d.shape_mismatch) {
        return ::testing::AssertionFailure()
               << "tensor shape/layout/dtype mismatch: actual "
               << actual.n << "x" << actual.c << "x" << actual.h << "x" << actual.w
               << " vs expected "
               << expected.n << "x" << expected.c << "x" << expected.h << "x" << expected.w;
    }
    if (d.num_exceeding > 0) {
        return ::testing::AssertionFailure()
               << d.num_exceeding << " / " << d.total
               << " elements exceed tolerance " << tol
               << " (max abs diff " << d.max_abs_diff << ")";
    }
    return ::testing::AssertionSuccess();
}

}  // namespace rocal_test

// actual, expected are rocal_test::HostTensor; tol is a double.
#define EXPECT_TENSOR_NEAR(actual, expected, tol) \
    EXPECT_TRUE(::rocal_test::TensorsNear((actual), (expected), (tol)))

#endif  // ROCAL_TEST_FRAMEWORK_TENSOR_ASSERT_H
