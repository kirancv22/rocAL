# pipeline — end-to-end pipeline & decode sanity

Whole-pipeline behaviour rather than a single op: decode correctness, output-tensor shape/layout,
batching, multi-output graphs, ROI propagation.

**Maps legacy:** `basic_test*` and `image_augmentation`.

**Oracle:** decode/structural sanity (fixture decodes to a well-formed tensor of the expected
shape/layout/dtype) and self-consistency, not a per-pixel reference.

## Pending

- `decode_fixture_test.cpp` — fixture decodes to a well-formed tensor (the harness sanity check).
- Multi-output / branched pipeline shape contracts.
- ROI / bbox metadata propagation.
