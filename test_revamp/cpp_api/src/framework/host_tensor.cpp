// Copyright (c) 2025 Advanced Micro Devices, Inc.
#include "framework/host_tensor.h"

#include <cmath>

namespace rocal_test {

TensorDiff compare_near(const HostTensor& a, const HostTensor& b, double tol) {
    TensorDiff d;
    if (a.n != b.n || a.c != b.c || a.h != b.h || a.w != b.w ||
        a.layout != b.layout || a.dtype != b.dtype ||
        a.data.size() != b.data.size()) {
        d.shape_mismatch = true;
        return d;
    }
    d.total = a.data.size();
    for (std::size_t i = 0; i < a.data.size(); ++i) {
        const double diff = std::fabs(static_cast<double>(a.data[i]) -
                                      static_cast<double>(b.data[i]));
        if (diff > d.max_abs_diff) d.max_abs_diff = diff;
        if (diff > tol) ++d.num_exceeding;
    }
    return d;
}

}  // namespace rocal_test
