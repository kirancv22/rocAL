// Copyright (c) 2025 Advanced Micro Devices, Inc.
#include "framework/rocal_pipeline.h"

#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <vector>

#if __has_include(<rpp_version.h>)
#include <rpp_version.h>
#endif

namespace rocal_test {

std::string VersionBanner() {
    std::string rpp = "RPP: unknown";
#if defined(RPP_VERSION_MAJOR) && defined(RPP_VERSION_MINOR) && defined(RPP_VERSION_PATCH)
    rpp = "RPP: " + std::to_string(RPP_VERSION_MAJOR) + "." +
          std::to_string(RPP_VERSION_MINOR) + "." + std::to_string(RPP_VERSION_PATCH);
#endif
    std::string ref = "reference SHA: ";
#ifdef ROCAL_RPP_REFERENCE_SHA
    ref += ROCAL_RPP_REFERENCE_SHA;
#else
    ref += "unpinned (attribution arm not linked)";
#endif
    return rpp + "  |  " + ref;
}

RocalTensorLayout ToRocalLayout(Layout l) {
    return l == Layout::NHWC ? ROCAL_NHWC : ROCAL_NCHW;
}

RocalTensorOutputType ToRocalOutputType(DType d) {
    switch (d) {
        case DType::U8:  return ROCAL_UINT8;
        case DType::F16: return ROCAL_FP16;
        case DType::F32: return ROCAL_FP32;
    }
    return ROCAL_UINT8;
}

RocalProcessMode ProcessModeFor(Backend b) {
    return b == Backend::Hip ? ROCAL_PROCESS_GPU : ROCAL_PROCESS_CPU;
}

std::string FixtureDir() {
    if (const char* env = std::getenv("ROCAL_TEST_FIXTURES")) {
        if (env[0] != '\0') return env;
    }
    // Default location produced by the fixture generator at build/test time.
    return "rocal_test_fixtures/images";
}

namespace {

// Pull the single (batch) output tensor of a verified+run pipeline into a float HostTensor.
HostTensor CopyOutput(RocalContext ctx, const TestParam& p) {
    RocalTensorList out = rocalGetOutputTensors(ctx);
    if (out == nullptr || out->size() == 0) {
        throw std::runtime_error("pipeline produced no output tensors");
    }
    rocalTensor* t = out->at(0);

    const std::vector<size_t> d = t->dims();   // [N,H,W,C] (NHWC) or [N,C,H,W] (NCHW)
    HostTensor host;
    host.layout = p.layout;
    host.dtype = p.dtype;
    if (p.layout == Layout::NHWC) {
        host.n = d[0]; host.h = d[1]; host.w = d[2]; host.c = d[3];
    } else {
        host.n = d[0]; host.c = d[1]; host.h = d[2]; host.w = d[3];
    }

    const size_t elems = host.numel();
    const size_t elem_bytes = t->data_type_size();
    std::vector<unsigned char> raw(elems * elem_bytes);
    t->copy_data(raw.data(), ROCAL_MEMCPY_HOST);

    host.data.resize(elems);
    switch (t->data_type()) {
        case ROCAL_UINT8: {
            const unsigned char* src = raw.data();
            for (size_t i = 0; i < elems; ++i) host.data[i] = static_cast<float>(src[i]);
            break;
        }
        case ROCAL_FP32: {
            const float* src = reinterpret_cast<const float*>(raw.data());
            for (size_t i = 0; i < elems; ++i) host.data[i] = src[i];
            break;
        }
        default:
            // FP16 and the rest: reinterpret via the raw bytes is not portable here; the op
            // suites that need it provide their own narrow conversion. Treat as unsupported
            // so a silent wrong-read cannot masquerade as a pass.
            throw std::runtime_error("unsupported output dtype in CopyOutput");
    }
    return host;
}

RocalContext MakeContext(const TestParam& p) {
    // Batch size 1 keeps the oracle comparison one-to-one with the fixture image.
    RocalContext ctx = rocalCreate(/*batch_size=*/1, ProcessModeFor(p.backend), /*gpu_id=*/0,
                                   /*cpu_thread_count=*/1, /*prefetch_queue_depth=*/1,
                                   ToRocalOutputType(p.dtype));
    if (ctx == nullptr) throw std::runtime_error("rocalCreate failed");
    return ctx;
}

RocalTensor MakeReader(RocalContext ctx, const std::string& fixture_dir, bool is_output) {
    // Deterministic: no shuffle, fixed seed, user-given decode size.
    return rocalJpegFileSource(ctx, fixture_dir.c_str(), ROCAL_COLOR_RGB24,
                               /*internal_shard_count=*/1, /*is_output=*/is_output,
                               /*shuffle=*/false, /*loop=*/false,
                               ROCAL_USE_USER_GIVEN_SIZE, /*max_width=*/0, /*max_height=*/0);
}

}  // namespace

HostTensor DecodeFixture(const std::string& fixture_dir, const TestParam& p) {
    RocalContext ctx = MakeContext(p);
    MakeReader(ctx, fixture_dir, /*is_output=*/true);
    if (rocalVerify(ctx) != ROCAL_OK) {
        rocalRelease(ctx);
        throw std::runtime_error("rocalVerify failed in DecodeFixture");
    }
    rocalRun(ctx);
    HostTensor host = CopyOutput(ctx, p);
    rocalRelease(ctx);
    return host;
}

HostTensor RunOp(const std::string& fixture_dir, const TestParam& p,
                 const OpBuilder& build_op) {
    RocalContext ctx = MakeContext(p);
    RocalTensor input = MakeReader(ctx, fixture_dir, /*is_output=*/false);
    build_op(ctx, input);
    if (rocalVerify(ctx) != ROCAL_OK) {
        rocalRelease(ctx);
        throw std::runtime_error("rocalVerify failed in RunOp");
    }
    rocalRun(ctx);
    HostTensor host = CopyOutput(ctx, p);
    rocalRelease(ctx);
    return host;
}

}  // namespace rocal_test
