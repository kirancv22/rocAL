#!/usr/bin/env python3
# Copyright (c) 2025 Advanced Micro Devices, Inc.
#
# Deterministic JPEG fixture generator for the rocAL C++ op suites (Phase 1).
#
# The op suites compare a rocAL op against the same rppt_* call on the *decoded* fixture, so
# the fixtures do not need to be visually meaningful - they need to exercise the input space:
#   * saturation extremes (all 0, all 255) so clamping is tested on both ends,
#   * per-channel constants so channel handling / layout is tested,
#   * smooth h/v/diagonal gradients so rounding across a range is tested,
#   * a spread of sizes - a clean multiple-of-8, a tail width (one short of a tile), a
#     sub-vector width (narrower than one SIMD lane group) and an odd non-multiple-of-8 size -
#     so stride / padding / tail handling is tested (these mirror the grid's size presets in
#     src/framework/grid.cpp).
#
# JPEG is lossy, but that is irrelevant: DecodeFixture() returns the buffer rocAL actually
# decoded, and the oracle runs on that exact buffer, so any JPEG artifact is present on both
# sides and cancels. We still write at quality 100 to keep the patterns close to intent.
#
# This replaces the op suites' dependence on ROCAL_DATA_PATH: point ROCAL_TEST_FIXTURES at the
# output directory (default: ./rocal_test_fixtures/images), or pass --out.
import argparse
import os

import numpy as np
from PIL import Image

# Sizes mirroring the grid's size presets (grid.cpp SizeDims): clean, tail, sub-vector, odd.
SIZES = {
    "default_48x48": (48, 48),
    "tail_48x47": (48, 47),
    "subvec_16x5": (16, 5),
    "odd_33x45": (33, 45),
}


def _save(arr, path):
    Image.fromarray(arr, mode="RGB").save(path, format="JPEG", quality=100, subsampling=0)


def _solid(h, w, rgb):
    arr = np.empty((h, w, 3), dtype=np.uint8)
    arr[:, :] = rgb
    return arr


def _h_gradient(h, w):
    row = np.linspace(0, 255, w, dtype=np.float32).astype(np.uint8)
    return np.repeat(row[np.newaxis, :, np.newaxis], h, axis=0).repeat(3, axis=2)


def _v_gradient(h, w):
    col = np.linspace(0, 255, h, dtype=np.float32).astype(np.uint8)
    return np.repeat(col[:, np.newaxis, np.newaxis], w, axis=1).repeat(3, axis=2)


def _diag(h, w):
    yy, xx = np.meshgrid(np.arange(h), np.arange(w), indexing="ij")
    return np.stack([((xx + yy) % 256).astype(np.uint8)] * 3, axis=2)


def _patterns(h, w):
    # Pattern name -> array. Deterministic, no RNG.
    return {
        "black_0": _solid(h, w, (0, 0, 0)),
        "white_255": _solid(h, w, (255, 255, 255)),
        "red_const": _solid(h, w, (200, 0, 0)),
        "green_const": _solid(h, w, (0, 200, 0)),
        "blue_const": _solid(h, w, (0, 0, 200)),
        "gray_mid": _solid(h, w, (128, 128, 128)),
        "h_gradient": _h_gradient(h, w),
        "v_gradient": _v_gradient(h, w),
        "diagonal": _diag(h, w),
    }


def generate(out_dir):
    os.makedirs(out_dir, exist_ok=True)
    count = 0
    for size_name, (h, w) in SIZES.items():
        for pat_name, arr in _patterns(h, w).items():
            _save(arr, os.path.join(out_dir, f"{pat_name}__{size_name}.jpg"))
            count += 1
    return count


def main():
    default_out = os.environ.get("ROCAL_TEST_FIXTURES", "rocal_test_fixtures/images")
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--out", default=default_out,
                    help="output directory for the JPEG fixtures "
                         "(default: $ROCAL_TEST_FIXTURES or ./rocal_test_fixtures/images)")
    args = ap.parse_args()
    n = generate(args.out)
    print(f"wrote {n} fixtures to {os.path.abspath(args.out)}")


if __name__ == "__main__":
    main()
