// Copyright (c) 2025 Advanced Micro Devices, Inc.
//
// Thin wrappers that drive a rocAL pipeline for the op tests:
//   DecodeFixture - reader -> decode -> rocalCopy, returning the exact decoded buffer the op
//                   will receive (pass 1 of the two-pass oracle scheme).
//   RunOp         - reader -> decode -> <op> -> rocalCopy, returning the op's output.
// Both read a folder of JPEGs (the synthetic fixtures), so neither needs ROCAL_DATA_PATH.
#ifndef ROCAL_TEST_FRAMEWORK_ROCAL_PIPELINE_H
#define ROCAL_TEST_FRAMEWORK_ROCAL_PIPELINE_H

#include <functional>
#include <string>

#include "framework/grid.h"
#include "framework/host_tensor.h"
#include "rocal_api.h"

namespace rocal_test {

// Maps the grid's abstract enums onto rocAL's API enums.
RocalTensorLayout ToRocalLayout(Layout l);
RocalTensorOutputType ToRocalOutputType(DType d);
RocalProcessMode ProcessModeFor(Backend b);

// A built rocAL op: given (context, input tensor) it adds the op and returns the output
// tensor handle. The lambda captures the op's fixed parameters.
using OpBuilder = std::function<RocalTensor(RocalContext, RocalTensor)>;

// Decode the fixture images into a host tensor using the given grid point. This is the op's
// input buffer and the RPP oracle's source.
HostTensor DecodeFixture(const std::string& fixture_dir, const TestParam& p);

// Run a single op on the fixture images and return its output as a host tensor.
HostTensor RunOp(const std::string& fixture_dir, const TestParam& p, const OpBuilder& build_op);

// Resolve the synthetic-fixture directory: ROCAL_TEST_FIXTURES if set, else a default under
// the build tree. Never falls back to ROCAL_DATA_PATH.
std::string FixtureDir();

// One-line version banner for the run header: the installed RPP version (so the kernel under
// the oracle is recorded) and the pinned reference SHA used by the attribution arm. Printed by
// main() so a failing run names exactly what it ran against.
std::string VersionBanner();

}  // namespace rocal_test

#endif  // ROCAL_TEST_FRAMEWORK_ROCAL_PIPELINE_H
