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
HostTensor CallRppBrightness(const HostTensor& decoded, float alpha, float beta);

// Mirrors rocalGammaFixed.
HostTensor CallRppGamma(const HostTensor& decoded, float gamma);

// Mirrors rocalContrastFixed.
HostTensor CallRppContrast(const HostTensor& decoded, float contrast_factor,
                           float contrast_center);

// Mirrors rocalExposureFixed.
HostTensor CallRppExposure(const HostTensor& decoded, float exposure_factor);

// Mirrors rocalColorTempFixed (the node passes the adjustment straight to RPP).
HostTensor CallRppColorTemperature(const HostTensor& decoded, int adjustment);

// Effects op class. Mirrors rocalVignetteFixed (the node passes sdev straight to RPP).
HostTensor CallRppVignette(const HostTensor& decoded, float sdev);

// Geometric (non-color) op class. Mirrors rocalFlipFixed.
HostTensor CallRppFlip(const HostTensor& decoded, int horizontal, int vertical);

}  // namespace rocal_test

#endif  // ROCAL_TEST_FRAMEWORK_RPP_ORACLE_H
