# test_revamp — rocAL revamped test suite

A self-contained, **independent** rewrite of rocAL's test suite that can actually fail. It
lives in its own top-level folder so the legacy `tests/` tree stays completely untouched while
this is developed, and so the eventual cut-over from CTest to the new suite is a single move.

Design, oracle model, skip-list policy, tolerances and CI tiers: [`../TESTING.md`](../TESTING.md).

## Layout

Subfolder names mirror the legacy `tests/` names where the meaning is the same (`cpp_api`,
`python_api`), so the final rename to `tests/` is a no-op for anyone reading paths.

```
test_revamp/
  common/            Phase 0   skip_list.txt (present), image_comparison.py (to add)  — shared
  test_scripts/      Phase 0   run_cpp_unit_tests.sh, run_python_unit_tests.sh (to add) — fail-fast, non-invasive
  cpp_api/           Phase 1   C++ GTest suite (own independent CMake project)
    CMakeLists.txt             own project(); BUILD_TESTING gate; installs its binary
    cmake/{gtest,grouped_tests}.cmake
    src/{main.cpp, framework/, tests/{augmentations,nonrpp,pipeline,...}}
    selftest/                  framework_selftest.cpp — proves the framework can fail
  fixtures/          Phase 1   generate_fixtures.py — synthetic data, no stored goldens
  python_api/        Phase 2+  pytest suite (slot reserved)
  test_categories.yaml  Phase 6  CI tier definitions (reserved)
```

Legacy `tests/{cpp_api,python_api,pybind,testScripts}` is **frozen** and is still the only
tree wired into the top-level CMake (`add_subdirectory(tests/cpp_api)`).

## Where each piece lands, by phase

| Path | Phase | Plan ref | Status |
|---|---|---|---|
| `common/skip_list.py` | 0 | §2.2, §3.1 | present (source of truth; from PR #1) |
| `common/skip_list.txt` | 0 + 1 | §2.2, §3.1 | present (generated from `skip_list.py`) |
| `common/image_comparison.py` | 0 | §1.2, §3.1 | present (honest, de-duplicated; from PR #1) |
| `test_scripts/run_*_unit_tests.sh` | 0 | §3.1 | present (non-invasive wrappers; from PR #1) |
| `cpp_api/` harness (`CMakeLists`, `cmake/`, `main.cpp`, `framework/`) | 1 | §2.1, §2.2, §3.2 | present |
| `cpp_api/src/tests/augmentations/` (vs `rppt_*` oracle) | 1 | §2.4, §3.2 | brightness template present; families porting |
| `cpp_api/src/tests/nonrpp/` (distribution + callback) | 1 | §2.4 | present |
| `fixtures/generate_fixtures.py` (JPEG slice now) | 1 | §2.5, §3.2 | present; container formats in Phase 4 |
| `python_api/` pytest suite | 2+ | §3.3–§3.6 | reserved slot |
| `test_categories.yaml` | 6 | §2.6, §3.7 | reserved slot |
| `samples/` move (out of legacy `tests/`) | 1 | §2.1, §3.2 | deferred (legacy kept untouched for now) |

## Running the C++ suite (Phase 1, standalone)

```bash
cmake -S test_revamp/cpp_api -B build/test-revamp-cpp -DCMAKE_PREFIX_PATH=$ROCM_PATH
cmake --build build/test-revamp-cpp
ctest --test-dir build/test-revamp-cpp --output-on-failure
```

`rocal_framework_selftest` builds and runs with no rocAL/RPP present; the op suites build once
rocAL and RPP are found at `ROCM_PATH`.

## Cut-over plan (CTest → GTest)

Because the suite is one isolated top-level folder, retiring the legacy tree at the end is
mechanical and low-risk:

1. **Parallel (now):** legacy stays wired into CI; `test_revamp/` builds standalone, non-gating.
2. **Stabilize:** reach op-coverage parity, then run `test_revamp/` in CI as a non-gating job,
   then flip it to gating once green.
3. **Flip:** change the top-level `CMakeLists.txt` from `add_subdirectory(tests/cpp_api)` to the
   `test_revamp/cpp_api` project (one line), and point CI at the new runners.
4. **Delete** the legacy `tests/` tree.
5. **Rename** `test_revamp/` → `tests/`. Because `cpp_api`/`python_api` already match the legacy
   names, nothing downstream has to change.
