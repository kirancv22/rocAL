# voxel — 3D / voxel augmentations

Augmentations on 3D (NDHWC / NCDHW) voxel tensors.

**Maps legacy:** `voxel_augmentations_test`.

**Oracle:** A-vs-K against the `rppt_*` 3D/voxel kernels where available; contract checks
otherwise. The fixture is a small synthetic voxel volume (no stored golden).

## Pending

- NumPy 3D reader (shape / dtype contract).
- Slice, Normalize, and the other 3D ops exercised by the legacy voxel test (A-vs-K).
