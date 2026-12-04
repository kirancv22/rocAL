// Copyright (c) 2025 Advanced Micro Devices, Inc.
//
// The RPP oracle. For an augmentation that routes rocAL -> MIVisionX amd_rpp -> rppt_*, the
// expected output is produced by calling the same rppt_* symbol in-process on the decoded
// fixture, with the same parameters. The RPP kernel is common to both sides and cancels;
// what is left under test is rocAL + amd_rpp marshalling (layout, ROI, per-sample params).
//
// These wrappers run RPP on the HOST backend regardless of the rocAL backend under test: the
// oracle is a reference value, and a host reference is the stable choice. (Backend-equivalence
// is a separate oracle; see TESTING.md.) All wrappers are U8 for now, matching the dtype the
// current suites instantiate; a wider dtype grid is added alongside the ops that need it.
#ifndef ROCAL_TEST_FRAMEWORK_RPP_ORACLE_H
#define ROCAL_TEST_FRAMEWORK_RPP_ORACLE_H

#include "framework/host_tensor.h"

namespace rocal_test {

// out = alpha*in + beta, clamped. Mirrors rocalBrightnessFixed.
//
// Brightness is the single worked-example oracle kept in-tree (see
// src/tests/augmentations/brightness_test.cpp). The oracles for the remaining ops land
// alongside their suites as each op is implemented, following this same RunRppU8 pattern.
HostTensor CallRppBrightness(const HostTensor& decoded, float alpha, float beta);

}  // namespace rocal_test

#endif  // ROCAL_TEST_FRAMEWORK_RPP_ORACLE_H
