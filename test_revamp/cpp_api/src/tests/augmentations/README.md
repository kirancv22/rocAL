# augmentations — RPP-backed operators (A-vs-K)

Point, color, effects and geometric augmentations that route
`rocAL (node_*) → MIVisionX amd_rpp (vxExtRpp*) → RPP (rppt_*)`.

**Oracle:** A-vs-K. `A` = rocAL's output; `K` = the same `rppt_*` kernel called in-process on the
same decoded fixture. The kernel cancels, so any `A ≠ K` is isolated to rocAL/amd_rpp marshalling.

## Showcase (implemented)

- `brightness_test.cpp` — **the single worked example kept in-tree.** Every other op suite is a
  copy of this file with a different `rocalXxxFixed` + `CallRppXxx`:
  `DecodeFixture → RunOp → CallRpp* → EXPECT_TENSOR_NEAR` over `GridU8()`.

## Pending (implemented separately, one `*_test.cpp` + one `CallRpp*` oracle each)

The remaining ~60 RPP ops from the legacy `unit_tests.cpp` switch, grouped roughly as:

- **Intensity / color:** Gamma, Contrast, Exposure, ColorTemperature, Blend, Blur, Hue,
  Saturation, ColorTwist, Brightness-variants.
- **Effects / overlay:** Vignette, Fog, Rain, Snow, Pixelate, Jitter, GridMask, SaltAndPepper.
- **Noise / filter:** GaussianNoise, ShotNoise, SNPNoise, Spatter, GaussianFilter, MedianFilter,
  NonLinearBlend.
- **Geometric:** Flip, Resize, ResizeCropMirror, Rotate, WarpAffine, WarpPerspective, Crop,
  CropMirrorNormalize, Remap, LensCorrection, Slice.
- **Reduction / normalize:** Normalize, TensorReduction, Transpose.
