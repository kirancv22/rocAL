# test_revamp/test_scripts — Phase 0 fail-fast runners

Non-invasive driver scripts for Phase 0 ("make CI able to fail"). They invoke the **existing**
legacy test binaries (`unit_tests`, etc.) unmodified and pipe their output through the honest
comparator in `../common/`. They are new siblings of the legacy `testAllScripts.sh` /
`unit_tests.sh`; the legacy scripts are left in place and untouched.

| File | Phase | Role |
|---|---|---|
| `run_cpp_unit_tests.sh` | 0 | `set -e -o pipefail`; runs the legacy `unit_tests` matrix as-is and pipes its output through `../common/image_comparison.py`, which applies the skip list in `../common/skip_list.py`; exits non-zero on any real failure or a zero-verified run. |
| `run_python_unit_tests.sh` | 0 | Same contract for the Python unit tests. |

These scripts are the only Phase 0 piece that *reads* the legacy tree; they never write to it.
