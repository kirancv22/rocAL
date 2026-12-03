// Copyright (c) 2025 Advanced Micro Devices, Inc.
#include "framework/rpp_oracle.h"

#include <functional>
#include <stdexcept>
#include <vector>

#include "rpp.h"
#include "rppdefs.h"
#include "rppt_tensor_color_augmentations.h"
#include "rppt_tensor_effects_augmentations.h"
#include "rppt_tensor_geometric_augmentations.h"

namespace rocal_test {

namespace {

RpptLayout ToRpptLayout(Layout l) { return l == Layout::NHWC ? NHWC : NCHW; }

RpptDesc MakeDesc(const HostTensor& t) {
    if (t.dtype != DType::U8) {
        throw std::runtime_error("RPP oracle currently materialises U8 descriptors only");
    }
    return RpptDesc(static_cast<Rpp32u>(t.n), static_cast<Rpp32u>(t.c),
                    static_cast<Rpp32u>(t.h), static_cast<Rpp32u>(t.w),
                    U8, ToRpptLayout(t.layout));
}

// Shared U8 scaffolding: pack the decoded tensor into a U8 src buffer, set up full-image
// XYWH ROIs and an RPP host handle, invoke the op, and unpack the U8 dst back to float.
using RppInvoke = std::function<RppStatus(Rpp8u* src, RpptDescPtr srcDesc, Rpp8u* dst,
                                          RpptDescPtr dstDesc, RpptROIPtr roi,
                                          rppHandle_t handle)>;

HostTensor RunRppU8(const HostTensor& decoded, const RppInvoke& invoke) {
    const size_t elems = decoded.numel();
    std::vector<Rpp8u> src(elems), dst(elems, 0);
    for (size_t i = 0; i < elems; ++i) {
        float v = decoded.data[i];
        if (v < 0.f) v = 0.f;
        if (v > 255.f) v = 255.f;
        src[i] = static_cast<Rpp8u>(v + 0.5f);
    }

    RpptDesc srcDesc = MakeDesc(decoded);
    RpptDesc dstDesc = MakeDesc(decoded);

    std::vector<RpptROI> roi(decoded.n);
    for (size_t i = 0; i < decoded.n; ++i) {
        roi[i].xywhROI.xy.x = 0;
        roi[i].xywhROI.xy.y = 0;
        roi[i].xywhROI.roiWidth = static_cast<int>(decoded.w);
        roi[i].xywhROI.roiHeight = static_cast<int>(decoded.h);
    }

    rppHandle_t handle;
    if (rppCreate(&handle, decoded.n, /*numThreads=*/0, /*stream=*/nullptr,
                  RPP_HOST_BACKEND) != rppStatusSuccess) {
        throw std::runtime_error("rppCreate failed");
    }
    const RppStatus st = invoke(src.data(), &srcDesc, dst.data(), &dstDesc, roi.data(), handle);
    rppDestroy(handle, RPP_HOST_BACKEND);
    if (st != RPP_SUCCESS) {
        throw std::runtime_error("rppt_* op returned an error");
    }

    HostTensor expected = decoded;  // same shape/layout/dtype
    for (size_t i = 0; i < elems; ++i) expected.data[i] = static_cast<float>(dst[i]);
    return expected;
}

}  // namespace

HostTensor CallRppBrightness(const HostTensor& decoded, float alpha, float beta) {
    std::vector<Rpp32f> alphaT(decoded.n, alpha), betaT(decoded.n, beta);
    return RunRppU8(decoded, [&](Rpp8u* s, RpptDescPtr sd, Rpp8u* d, RpptDescPtr dd,
                                 RpptROIPtr roi, rppHandle_t h) {
        return rppt_brightness(s, sd, d, dd, alphaT.data(), betaT.data(), roi, XYWH, h,
                               RPP_HOST_BACKEND);
    });
}

HostTensor CallRppGamma(const HostTensor& decoded, float gamma) {
    std::vector<Rpp32f> gammaT(decoded.n, gamma);
    return RunRppU8(decoded, [&](Rpp8u* s, RpptDescPtr sd, Rpp8u* d, RpptDescPtr dd,
                                 RpptROIPtr roi, rppHandle_t h) {
        return rppt_gamma_correction(s, sd, d, dd, gammaT.data(), roi, XYWH, h,
                                     RPP_HOST_BACKEND);
    });
}

HostTensor CallRppContrast(const HostTensor& decoded, float contrast_factor,
                           float contrast_center) {
    std::vector<Rpp32f> factorT(decoded.n, contrast_factor), centerT(decoded.n, contrast_center);
    return RunRppU8(decoded, [&](Rpp8u* s, RpptDescPtr sd, Rpp8u* d, RpptDescPtr dd,
                                 RpptROIPtr roi, rppHandle_t h) {
        return rppt_contrast(s, sd, d, dd, factorT.data(), centerT.data(), roi, XYWH, h,
                             RPP_HOST_BACKEND);
    });
}

HostTensor CallRppExposure(const HostTensor& decoded, float exposure_factor) {
    std::vector<Rpp32f> expT(decoded.n, exposure_factor);
    return RunRppU8(decoded, [&](Rpp8u* s, RpptDescPtr sd, Rpp8u* d, RpptDescPtr dd,
                                 RpptROIPtr roi, rppHandle_t h) {
        return rppt_exposure(s, sd, d, dd, expT.data(), roi, XYWH, h, RPP_HOST_BACKEND);
    });
}

HostTensor CallRppColorTemperature(const HostTensor& decoded, int adjustment) {
    std::vector<Rpp32s> adjT(decoded.n, static_cast<Rpp32s>(adjustment));
    return RunRppU8(decoded, [&](Rpp8u* s, RpptDescPtr sd, Rpp8u* d, RpptDescPtr dd,
                                 RpptROIPtr roi, rppHandle_t h) {
        return rppt_color_temperature(s, sd, d, dd, adjT.data(), roi, XYWH, h, RPP_HOST_BACKEND);
    });
}

HostTensor CallRppVignette(const HostTensor& decoded, float sdev) {
    std::vector<Rpp32f> sdevT(decoded.n, sdev);
    return RunRppU8(decoded, [&](Rpp8u* s, RpptDescPtr sd, Rpp8u* d, RpptDescPtr dd,
                                 RpptROIPtr roi, rppHandle_t h) {
        return rppt_vignette(s, sd, d, dd, sdevT.data(), roi, XYWH, h, RPP_HOST_BACKEND);
    });
}

HostTensor CallRppFlip(const HostTensor& decoded, int horizontal, int vertical) {
    std::vector<Rpp32u> hT(decoded.n, static_cast<Rpp32u>(horizontal));
    std::vector<Rpp32u> vT(decoded.n, static_cast<Rpp32u>(vertical));
    return RunRppU8(decoded, [&](Rpp8u* s, RpptDescPtr sd, Rpp8u* d, RpptDescPtr dd,
                                 RpptROIPtr roi, rppHandle_t h) {
        return rppt_flip(s, sd, d, dd, hT.data(), vT.data(), roi, XYWH, h, RPP_HOST_BACKEND);
    });
}

}  // namespace rocal_test
