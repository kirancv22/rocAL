# test_revamp/common — shared, suite-independent artifacts

Artifacts shared by the Phase 0 pixel comparator (`../test_scripts`) and the Phase 1 C++ GTest
suite (`../cpp_api`). Nothing here edits or depends on the legacy `tests/cpp_api`,
`tests/python_api` or `tests/pybind` trees.

## One skip list, two consumers

`skip_list.py` is the **single source of truth**. The C++ suite can't import a Python module,
so `skip_list.txt` is **generated** from it — edit the `.py`, never the `.txt`.

| File | Role |
|---|---|
| `skip_list.py` | **Source of truth.** Structured `SkipEntry(pattern, reason, ref)` entries in 5 evidence-based groups; fnmatch globs; consumed directly by `image_comparison.py` via `is_skipped()`. Override: `ROCAL_TEST_NO_SKIP_LIST=1`. |
| `generate_skip_list.py` | Emits `skip_list.txt` from `skip_list.py`. Takes `--out <path>`; the CMake build runs it automatically into the build tree. Manual run: `python3 test_revamp/common/generate_skip_list.py`. |
| `skip_list.txt` | **Build artifact — generated, git-ignored, never committed.** The C++ CMake generates it into the build tree (`<build>/skip_list.txt`) from `skip_list.py` and points the tests at it via `ROCAL_TEST_SKIP_LIST` (see `../cpp_api/CMakeLists.txt` + `cmake/grouped_tests.cmake`). A one-pattern-plus-`# reason (ref)`-per-line glob list read by `../cpp_api/src/framework/skip_list.{h,cpp}`. Do not hand-edit or commit. |
| `image_comparison.py` | The one honest comparator: real exit codes (non-zero on failure / bad args / zero cases verified), no name-based auto-pass, reads `skip_list.py`. Canonical copy — does not touch the frozen legacy comparator. |

Both consumers honor the same override (`ROCAL_TEST_NO_SKIP_LIST=1`; the C++ side also accepts
the `ROCAL_RUN_SKIPPED=1` alias) and the same fnmatch glob semantics, so the two stay in lock
step. A skip is always reported `SKIPPED`, never `PASSED`, and every entry carries a tracking
reference.
