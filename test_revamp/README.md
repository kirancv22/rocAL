# test_revamp — rocAL revamped test suite

A self-contained, **independent** rewrite of rocAL's test suite that can actually fail. It
lives in its own top-level folder so the legacy `tests/` tree stays completely untouched while
this is developed, and so the eventual cut-over from CTest to the new suite is a single move.

## How the suite decides pass/fail (oracle model)

rocAL is a thin layer over RPP: a rocAL op (`node_*.cpp`) calls MIVisionX `amd_rpp`
(`vxExtRpp*`), which calls an RPP kernel (`rppt_*`). For each op the suite compares two
computations of the **same** operation on the **same** decoded image:

- **A** — rocAL's output, produced through the full rocAL → amd_rpp → RPP path.
- **K** — the kernel alone, a direct in-process `rppt_*` call on the same buffer (the "oracle").

A case passes when `A ≈ K` within the op's tolerance. Because A and K share the same kernel,
any `A ≠ K` is isolated to rocAL's own marshalling (how it hands parameters, layout and buffers
to RPP) — which is exactly the layer this suite exists to test.

> An earlier design had a third arm **R** (an independent host reference, vendored from RPP) to
> attribute a failure to the RPP kernel itself. **R has been removed**: the suite is pure
> **A-vs-K**. Every mismatch is reported as a rocAL-side issue to investigate. If kernel-level
> attribution is ever needed again, it can be reintroduced as an isolated optional arm without
> touching the A-vs-K core.

Tolerances are assigned per op class (`PointwiseInt`, `PointwiseFloat`, `Geometric`); the skip
list records which cases are known-failing and why. Both are shared with the Phase 0 Python
comparator so the two layers never disagree about what "pass" means.

## Layout

Subfolder names mirror the legacy `tests/` names where the meaning is the same (`cpp_api`,
`python_api`), so the final rename to `tests/` is a no-op for anyone reading paths.

```
test_revamp/
  common/            Phase 0   skip_list.py (source of truth), image_comparison.py — shared
                               skip_list.txt is GENERATED at build time (git-ignored)
  test_scripts/      Phase 0   run_cpp_unit_tests.sh, run_python_unit_tests.sh — fail-fast wrappers
  cpp_api/           Phase 1   C++ GTest suite (own independent CMake project)
    CMakeLists.txt             own project(); BUILD_TESTING gate; installs its binary
    cmake/{gtest,grouped_tests}.cmake
    src/main.cpp               entry point + run banner (backend, fixtures, RPP version)
    src/framework/             the harness (see "Implemented" below)
    src/tests/{augmentations,nonrpp,pipeline}/   the op suites
    selftest/                  framework_selftest.cpp — proves the framework itself can fail
  fixtures/          Phase 1   generate_fixtures.py — synthetic data, no stored goldens
  python_api/        Phase 2+  pytest suite (slot reserved)
```

Legacy `tests/{cpp_api,python_api,pybind,testScripts}` is **frozen** and is still the only
tree wired into the top-level CMake (`add_subdirectory(tests/cpp_api)`).

## Samples vs. tests (examples move to a top-level `samples/`, deferred)

This suite counts only things that can fail as *tests*. Several legacy `tests/` directories are
user-facing **examples** — runnable demos with no pass/fail assertion, not wired into CTest
(no `add_test`). They are useful as documentation but must not inflate the test count. The target
is to move them, at cut-over, to a **top-level `samples/`** directory — a *sibling* of `tests/`,
**not** `tests/samples/`, so the path itself reads as "not a test."

**Eventually moved to `samples/`** (unreferenced today — no active `add_test`):

| From (legacy) | Why it is a sample, not a test |
|---|---|
| `tests/cpp_api/audio_tests/` | demo app; never referenced in CTest |
| `tests/cpp_api/external_source/` | demo app; never referenced |
| `tests/cpp_api/image_augmentation/` | demo app; never referenced |
| `tests/cpp_api/multiple_dataloaders_test/` | demo app; never referenced |
| `tests/cpp_api/voxel_augmentations_test/` | demo app; never referenced |
| `tests/cpp_api/dataloader/` | `add_test` commented out ("TBD – non-functional with database") |
| `tests/cpp_api/dataloader_tf/` | `add_test` commented out ("TBD – non-functional with tf dataset") |
| `tests/python_api/*` (reader/demo scripts) | none wired into CTest: `caffe*/cifar10/coco/numpy/web_dataset/external_source` readers, framework loaders (`pytorch_*`, `tf_*`, `jax_*`), `decoder.py`, `pipeline*.py`, `video_pipeline.py`, `*_example.py` |

**Stay as real tests** (registered with `add_test`): `unit_tests`, `basic_test`,
`dataloader_multithread`, `serialization_test`, `checkpoint_test`, `video_tests`, and the
benchmarks `performance_tests` / `performance_tests_with_depth`. (`tests/pybind/` is also a real
registered test suite, but it is intentionally **dropped**, not reclassified — no pybind here.)

**Why defer the move (not now):**
- The legacy tree is deliberately kept **frozen** while the new suite is built, so nothing is
  relocated yet.
- These dirs are referenced *outside* the test tree — packaging/install rules and docs/tutorials
  point at `tests/cpp_api/...` and `tests/python_api/...`. Moving them is a real change (those
  references must be updated), not a rename, so it belongs with the cut-over rather than
  mid-development.
- The cut-over already has a natural moment for it (delete legacy `tests/`, rename
  `test_revamp/ → tests/`); landing `samples/` in that same step keeps the final `tests/` tree
  tests-only.

## What is implemented, covered, and pending

### Implemented — the harness (`cpp_api/src/framework/`)

The framework is complete enough to write and run op suites today:

| File | Responsibility |
|---|---|
| `host_tensor.{h,cpp}` | pure-CPU `HostTensor`, the `Backend`/`DType`/`Layout` enums, and the tolerance-aware comparator |
| `grid.{h,cpp}` | the parameter grid (Backend × DType × Layout × Size) and greppable case names |
| `tolerance.{h,cpp}` | `OpClass` (PointwiseInt / PointwiseFloat / Geometric) → tolerance |
| `rocal_pipeline.{h,cpp}` | `DecodeFixture` and `RunOp` — drive a one-image rocAL pipeline (produces **A**) |
| `rpp_oracle.{h,cpp}` | in-process `rppt_*` calls on the host backend (produces **K**) |
| `skip_list.{h,cpp}` | reads the generated `skip_list.txt`; honors `ROCAL_TEST_NO_SKIP_LIST` / `ROCAL_RUN_SKIPPED` |
| `tensor_assert.h` | `EXPECT_TENSOR_NEAR` GoogleTest glue |
| `reporter.h` | compact console reporter (`ROCAL_TEST_PLAIN_OUTPUT=1` to disable) |
| `tests/op_test_base.h` | `RocalOpTest` base fixture; per-op `OpName()`, skip-on-SetUp, `GridU8()` |
| `selftest/framework_selftest.cpp` | pure-CPU checks of the framework; builds with no rocAL/RPP present |

### Covered — op suites written so far (worked examples / templates)

These exist as the pattern to copy, **not** as full coverage. Each follows:
`DecodeFixture → RunOp(rocalXxxFixed) → CallRppXxx → EXPECT_TENSOR_NEAR`, over `GridU8()`.

| Suite file | Ops | Oracle |
|---|---|---|
| `augmentations/brightness_test.cpp` | Brightness | `CallRppBrightness` (A-vs-K) |
| `augmentations/color_ops_test.cpp` | Gamma, Contrast, Exposure, ColorTemperature | A-vs-K |
| `augmentations/effects_ops_test.cpp` | Vignette | A-vs-K |
| `augmentations/flip_test.cpp` | Flip | A-vs-K |
| `nonrpp/distribution_test.cpp` | UniformDistribution, NormalDistribution, PythonFunction | property/contract (no pixel oracle) |
| `pipeline/decode_fixture_test.cpp` | — | decode sanity: fixture decodes to a well-formed tensor |

That is **7 RPP-backed ops** (with matching `CallRpp*` oracles) + 3 non-RPP contract tests +
1 pipeline sanity test.

### Pending

- **Op coverage:** the remaining ~68 RPP-backed ops and the full 146-case port from the legacy
  `unit_tests.cpp` switch. Each is a new `*_test.cpp` + a `CallRpp*` oracle, following the
  brightness template.
- **Wider grid:** F16/F32 dtypes (the oracle currently materializes U8 only — `GridU8()`).
- **Readers / decoders / full-pipeline suites.**
- **Phases 2–6:** pytest API suite (`python_api/`), API-contract tests, fixture formats beyond
  JPEG, reader matrix, CI tiering (`test_categories.yaml`).
- **Validation:** nothing here has been built or run against real rocAL + RPP yet (no GPU/ROCm
  in the dev environment). Only `rocal_framework_selftest` (pure CPU) is independently runnable.
  Phase 0 (skip list + comparator + runners) was validated on gfx1201 in the originating PR.

## Running the C++ suite (Phase 1, standalone)

```bash
cmake -S test_revamp/cpp_api -B build/test-revamp-cpp -DCMAKE_PREFIX_PATH=$ROCM_PATH
cmake --build build/test-revamp-cpp
ctest --test-dir build/test-revamp-cpp --output-on-failure
```

`rocal_framework_selftest` builds and runs with no rocAL/RPP present; the op suites build once
rocAL and RPP are found at `ROCM_PATH`.

## Cut-over plan (CTest → GTest)

Because the suite is one isolated top-level folder, retiring the legacy tree is mechanical and
low-risk. Each step is gated on the previous one being **stabilized and its captured defects
validated** (i.e. the new suite's failures are confirmed to be real rocAL issues, not test
artifacts, and are either fixed or recorded in the skip list with evidence):

1. **Parallel (now):** legacy stays wired into CI and remains the gating suite; `test_revamp/`
   builds standalone and is **not** part of the top-level build.
2. **Stabilize:** grow op coverage toward parity with the legacy suite. Run `test_revamp/`
   in CI as a **non-gating** job and triage every failure — fix the rocAL bug, or add a
   skip-list entry with evidence. The suite is "stabilized" when the non-gating job is green
   and every skip has a validated reason.
3. **Validate defects:** confirm the issues this suite surfaces are genuine (reproduced,
   root-caused to rocAL/amd_rpp marshalling) before relying on it as a gate.
4. **Flip to gating:** make the `test_revamp/` CI job gating, with the legacy suite still
   running alongside for one release as a safety net.
5. **Switch the build:** change the top-level `CMakeLists.txt` from
   `add_subdirectory(tests/cpp_api)` to the `test_revamp/cpp_api` project (one line), and point
   CI at the new runners.
6. **Move examples out, delete, rename.** Relocate the example/demo dirs to a new top-level
   `samples/` (see "Samples vs. tests"), updating the install/doc references that point at them;
   **delete** the remaining legacy `tests/` tree; and **rename** `test_revamp/` → `tests/`.
   Because `cpp_api`/`python_api` already match the legacy names, nothing downstream has to
   change, and the final `tests/` tree contains tests only.
