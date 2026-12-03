// Copyright (c) 2025 Advanced Micro Devices, Inc.
#include "framework/grid.h"

#include <utility>

namespace rocal_test {

const char* ToString(Backend b) { return b == Backend::Hip ? "HIP" : "HOST"; }

const char* ToString(DType d) {
    switch (d) {
        case DType::U8:  return "U8";
        case DType::F16: return "F16";
        case DType::F32: return "F32";
    }
    return "U8";
}

// PKD3 = packed (NHWC), PLN3 = planar (NCHW) in RPP's vocabulary; the suite names follow it.
const char* ToString(Layout l) { return l == Layout::NHWC ? "PKD3" : "PLN3"; }

const char* ToString(Size s) {
    switch (s) {
        case Size::Default:   return "Default";
        case Size::TailWidth: return "Tail";
        case Size::SubVector: return "SubVec";
        case Size::Odd:       return "Odd";
    }
    return "Default";
}

void SizeDims(Size s, std::size_t& h, std::size_t& w) {
    switch (s) {
        case Size::Default:   h = 48; w = 48; return;  // clean multiple-of-8 width
        case Size::TailWidth: h = 48; w = 47; return;  // one short of a tile -> tail remains
        case Size::SubVector: h = 16; w = 5;  return;  // narrower than one vector
        case Size::Odd:       h = 33; w = 45; return;  // odd, non-multiple-of-8
    }
    h = 48; w = 48;
}

std::string ParamName(const TestParam& p) {
    std::string s = ToString(p.backend);
    s += '_';
    s += ToString(p.dtype);
    s += '_';
    s += ToString(p.layout);
    if (p.fused_conversion) {                 // PKD3to PLN3, etc.
        s += "to";
        s += ToString(p.out_layout);
    }
    s += '_';
    s += (p.full_roi ? "FullRoi" : "RedRoi");
    s += '_';
    s += ToString(p.size);
    s += '_';
    s += std::to_string(p.h);
    s += 'x';
    s += std::to_string(p.w);
    return s;
}

Backend CurrentBackend() {
#if defined(ROCAL_TEST_BACKEND_HIP) && ROCAL_TEST_BACKEND_HIP
    return Backend::Hip;
#else
    return Backend::Host;
#endif
}

std::vector<TestParam> DefaultGrid() {
    const Backend backend = CurrentBackend();
    const DType dtypes[] = {DType::U8, DType::F16, DType::F32};
    const Layout layouts[] = {Layout::NHWC, Layout::NCHW};
    const bool rois[] = {true, false};
    const Size sizes[] = {Size::Default, Size::TailWidth, Size::SubVector, Size::Odd};

    std::vector<TestParam> grid;
    for (DType dt : dtypes) {
        for (Layout ly : layouts) {
            for (bool roi : rois) {
                for (Size sz : sizes) {
                    TestParam p;
                    p.backend = backend;
                    p.dtype = dt;
                    p.layout = ly;
                    p.out_layout = ly;
                    p.full_roi = roi;
                    p.size = sz;
                    SizeDims(sz, p.h, p.w);
                    grid.push_back(p);
                }
            }
        }
    }
    return grid;
}

std::vector<TestParam> FusedLayoutGrid() {
    const Backend backend = CurrentBackend();
    const DType dtypes[] = {DType::U8, DType::F32};
    // (in, out) pairs: packed<->planar output conversions a rocAL node can fuse.
    const std::pair<Layout, Layout> convs[] = {
        {Layout::NHWC, Layout::NCHW},   // PKD3 -> PLN3
        {Layout::NCHW, Layout::NHWC},   // PLN3 -> PKD3
    };

    std::vector<TestParam> grid;
    for (DType dt : dtypes) {
        for (const auto& conv : convs) {
            TestParam p;
            p.backend = backend;
            p.dtype = dt;
            p.layout = conv.first;
            p.out_layout = conv.second;
            p.fused_conversion = true;
            p.full_roi = true;
            p.size = Size::Default;
            SizeDims(p.size, p.h, p.w);
            grid.push_back(p);
        }
    }
    return grid;
}

}  // namespace rocal_test
