// SPDX-License-Identifier: MIT
//
// VENDORED SUPPORT HEADER - minimal extraction, not the full upstream file.
//
// Source : ROCm/rocm-libraries, projects/rpp/utilities/test/src/framework/tensor_setup.hpp
// Pinned : fd08f760565255fe19714004c44c36f2677aab5f  (see ../REFRESH.md)
//
// The upstream tensor_setup.hpp (674 lines) pulls in backend_memory, dtype, nd/voxel configs
// and buffer-builder machinery. The anchor reference models (e.g. reference/brightness_ref.hpp)
// need only the descriptor element-addressing helpers and the ROI traversal. This header
// provides those verbatim (upstream lines ~145-232): plane_base / plane_index / channel_index,
// RoiBounds / roi_bounds, for_each_roi_plane and for_each_roi_io. The bodies are copied exactly
// so the reference addresses elements identically to the installed RPP kernel.
//
// Do not add to this file. If an anchor reference needs more of tensor_setup, re-extract the
// needed helpers from the pinned upstream and record it in ../REFRESH.md.
#ifndef ROCAL_VENDORED_RPP_TEST_TENSOR_SETUP_H
#define ROCAL_VENDORED_RPP_TEST_TENSOR_SETUP_H

#include <rpp/rpp.h>

#include <cstddef>

#include "framework/config_param.hpp"

namespace rpptest {

// ---- element addressing (upstream lines 145-158) ---------------------------
// Every golden reaches an element through the descriptor's strides and never by walking the
// buffer flat, so a dense and a padded descriptor place the same logical coordinate correctly.

// Origin of image n's channel-c plane.
inline std::size_t plane_base(const RpptDesc& d, Rpp32u n, Rpp32u c) {
    return static_cast<std::size_t>(n) * d.strides.nStride +
           static_cast<std::size_t>(c) * d.strides.cStride;
}

// Element (y, x) of the plane whose origin is `base`.
inline std::size_t plane_index(const RpptDesc& d, std::size_t base, std::size_t y, std::size_t x) {
    return base + y * d.strides.hStride + x * d.strides.wStride;
}

// Channel c of the pixel whose channel-0 element sits at `pixel`.
inline std::size_t channel_index(const RpptDesc& d, std::size_t pixel, Rpp32u c) {
    return pixel + static_cast<std::size_t>(c) * d.strides.cStride;
}

// ---- ROI traversal (upstream lines 162-232) --------------------------------

struct RoiBounds {
    Rpp32u x0, y0, w, h;
};

inline RoiBounds roi_bounds(const RpptROI& r, RpptRoiType type) {
    if (type == XYWH)
        return {static_cast<Rpp32u>(r.xywhROI.xy.x), static_cast<Rpp32u>(r.xywhROI.xy.y),
                static_cast<Rpp32u>(r.xywhROI.roiWidth), static_cast<Rpp32u>(r.xywhROI.roiHeight)};
    return {static_cast<Rpp32u>(r.ltrbROI.lt.x), static_cast<Rpp32u>(r.ltrbROI.lt.y),
            static_cast<Rpp32u>(r.ltrbROI.rb.x - r.ltrbROI.lt.x + 1),
            static_cast<Rpp32u>(r.ltrbROI.rb.y - r.ltrbROI.lt.y + 1)};
}

// fn(n, b, c, base) once per image-channel plane.
template <typename Fn>
void for_each_roi_plane(const RpptDesc& d, const RpptROI* roi, RpptRoiType type, Fn fn) {
    for (Rpp32u n = 0; n < d.n; ++n) {
        const RoiBounds b = roi_bounds(roi[n], type);
        for (Rpp32u c = 0; c < d.c; ++c) fn(n, b, c, plane_base(d, n, c));
    }
}

// fn(n, b, c, srcBase, dstBase) once per image-channel plane, two descriptors.
template <typename Fn>
void for_each_roi_plane(const RpptDesc& sd, const RpptDesc& dd, const RpptROI* roi,
                        RpptRoiType type, Fn fn) {
    for (Rpp32u n = 0; n < sd.n; ++n) {
        const RoiBounds b = roi_bounds(roi[n], type);
        for (Rpp32u c = 0; c < sd.c; ++c) fn(n, b, c, plane_base(sd, n, c), plane_base(dd, n, c));
    }
}

// fn(n, c, j, i, srcIdx, dstIdx) for every element of each image's ROI. RPP pointwise ops read
// the source from the ROI offset but write the output packed at the destination origin; this is
// the single definition of that mapping, so the reference and the kernel agree. Two descriptors
// because an op may write a layout other than the one it reads (NHWC <-> NCHW).
template <typename Fn>
void for_each_roi_io(const RpptDesc& sd, const RpptDesc& dd, const RpptROI* roi, RpptRoiType type,
                     Fn fn) {
    for (Rpp32u n = 0; n < sd.n; ++n) {
        const RoiBounds b = roi_bounds(roi[n], type);
        for (Rpp32u c = 0; c < sd.c; ++c) {
            const std::size_t srcBase = plane_base(sd, n, c);
            const std::size_t dstBase = plane_base(dd, n, c);
            for (Rpp32u j = 0; j < b.h; ++j)
                for (Rpp32u i = 0; i < b.w; ++i)
                    fn(n, c, j, i, plane_index(sd, srcBase, b.y0 + j, b.x0 + i),
                       plane_index(dd, dstBase, j, i));
        }
    }
}

// Single-descriptor form: source and destination share a layout.
template <typename Fn>
void for_each_roi_io(const RpptDesc& d, const RpptROI* roi, RpptRoiType type, Fn fn) {
    for_each_roi_io(d, d, roi, type, fn);
}

}  // namespace rpptest

#endif  // ROCAL_VENDORED_RPP_TEST_TENSOR_SETUP_H
