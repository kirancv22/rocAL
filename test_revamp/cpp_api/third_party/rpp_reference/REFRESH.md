# Vendored RPP reference models (attribution arm)

The attribution arm of the rocAL C++ suite needs an **independent** reference `R` for a small
*anchor* set of ops - a value computed from the op's definition with **no** `rppt_*` call - so a
failure can be pinned on RPP's kernel rather than on rocAL's marshalling (see
`../../../../TESTING.md`, "Attribution: rocAL issue vs RPP issue"). Those reference models
already exist in RPP's #11802 GoogleTest suite, so we reuse them rather than re-derive the math.

## Why these files are vendored (and not consumed from an install)

RPP ships only the `rpp_tests` binary; it does **not** install `src/reference/**` or
`src/framework/**`. The reference models also live in the `ROCm/rocm-libraries` monorepo, not in
`ROCm/rpp`. So there is nothing to link or `find_package` against - the headers must be copied in.

## Source and pin

- Repo   : `ROCm/rocm-libraries`
- Path   : `projects/rpp/utilities/test/src`
- Commit : `fd08f760565255fe19714004c44c36f2677aab5f`

The pinned commit is also compiled into the test binary's version banner (`ROCAL_RPP_REFERENCE_SHA`),
so a failing run prints exactly which reference it ran against.

## Layout (mirrors upstream `src/`)

```
rpp_reference/
  reference/   <op>_ref.hpp   - the op reference models (anchor subset)
  framework/   *.hpp          - the support helpers the references include
```

The suite includes them as `reference/<op>_ref.hpp`, which is the **same** include prefix the
upstream suite uses. That is deliberate: see "Migration" below.

## What is verbatim vs extracted

- `reference/brightness_ref.hpp` - **verbatim** copy. This is the op math that must match RPP;
  it is never edited here.
- `framework/intensity.hpp` - **verbatim** copy (`to_double`/`from_double`/`clampd`/...).
- `framework/config_param.hpp` - **minimal extraction**: only the `DType` enum, because the
  upstream file drags in GoogleTest and the whole config/backend/status tree. Member order is
  preserved so the reference selects the same branch.
- `framework/tensor_setup.hpp` - **minimal extraction**: only the element-addressing and ROI
  traversal helpers (`plane_base`, `plane_index`, `channel_index`, `roi_bounds`,
  `for_each_roi_*`), copied verbatim from upstream lines ~145-232.

The extracted headers carry a header comment naming the upstream file, the pin, and the lines
taken. Do not add unrelated symbols to them; re-extract from the pin and update this file.

## How to refresh (or add an anchor op)

1. Check out `ROCm/rocm-libraries` at the pin above (or the new pin).
2. Copy the op's `src/reference/<op>_ref.hpp` into `reference/` verbatim.
3. Open it and note which `framework/*.hpp` it includes and which symbols it uses. If a needed
   symbol is not already in the extracted `framework/` headers, extract it verbatim from the
   pinned upstream and append it, keeping the header comment's line references accurate.
4. Update the `Commit` above and `ROCAL_RPP_REFERENCE_SHA` in `tests/cpp/cmake/rpp_reference.cmake`.
5. Add the op to the anchor set in `src/tests/attribution/`.

## Offline / networked sourcing

The default source is this vendored directory (fully offline). To build the attribution arm
against a checkout or a fresh fetch instead, point the single cache variable at it:

```bash
# in-tree sibling (after rocAL migrates into the monorepo) or any checkout of src/:
cmake -DROCAL_RPP_REFERENCE_DIR=/path/to/rocm-libraries/projects/rpp/utilities/test/src ...
```

`cmake/rpp_reference.cmake` also supports a networked sparse-checkout (FetchContent) of just
`src/reference` + `src/framework` at the pin when `ROCAL_RPP_REFERENCE_FETCH=ON`.

## Migration (rocAL into rocm-libraries)

When rocAL lands in `ROCm/rocm-libraries`, the reference models are an in-tree sibling. Because
this vendored tree mirrors upstream's `src/` layout and uses the same `reference/<op>_ref.hpp`
include prefix, migration is a **one-line repoint** - set `ROCAL_RPP_REFERENCE_DIR` to the
sibling `projects/rpp/utilities/test/src` (or an exported `rpp::test_reference` target) and
delete this `third_party/rpp_reference/` directory. No test source changes.
