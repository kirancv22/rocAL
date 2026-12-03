// SPDX-License-Identifier: MIT
//
// VENDORED SUPPORT HEADER - minimal extraction, not the full upstream file.
//
// Source : ROCm/rocm-libraries, projects/rpp/utilities/test/src/framework/config_param.hpp
// Pinned : fd08f760565255fe19714004c44c36f2677aab5f  (see ../REFRESH.md)
//
// The upstream config_param.hpp (277 lines) pulls in GoogleTest and the whole RPP test
// config/backend/status tree. The anchor reference models (e.g. reference/brightness_ref.hpp)
// need only the DType enum from it. To keep the attribution arm self-contained and free of
// the RPP test framework, this header provides *exactly* that enum, with the upstream member
// order preserved (U8, F16, F32, I8, I16) so the reference math selects the same branch.
//
// Do not add to this file. If an anchor reference needs more of config_param, re-extract the
// needed symbols from the pinned upstream and record it in ../REFRESH.md.
#ifndef ROCAL_VENDORED_RPP_TEST_CONFIG_PARAM_H
#define ROCAL_VENDORED_RPP_TEST_CONFIG_PARAM_H

namespace rpptest {

// Upstream: config_param.hpp line 51. Member order is load-bearing: the reference models
// switch on it, and several also index tables by its ordinal.
enum class DType { U8, F16, F32, I8, I16 };

}  // namespace rpptest

#endif  // ROCAL_VENDORED_RPP_TEST_CONFIG_PARAM_H
