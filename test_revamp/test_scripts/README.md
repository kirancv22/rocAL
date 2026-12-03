# test_revamp/test_scripts — Phase 0 fail-fast runners

Non-invasive driver scripts for Phase 0 ("make CI able to fail"). They invoke the **existing**
legacy test binaries (`unit_tests`, etc.) unmodified and pipe their output through the honest
comparator in `../common/`. They are new siblings of the legacy `testAllScripts.sh` /
`unit_tests.sh`; the legacy scripts are left in place and untouched.

| File | Phase | Role |
|---|---|---|
| `run_cpp_unit_tests.sh` *(to add)* | 0 | `set -e -o pipefail`; builds the legacy `unit_tests` target as-is, runs the matrix, compares with `../common/image_comparison.py`, forwards `ROCAL_TEST_SKIP_LIST=../common/skip_list.txt`, and exits non-zero on any real failure or a zero-verified run. |
| `run_python_unit_tests.sh` *(to add)* | 0 | Same contract for the Python unit tests. |

These scripts are the only Phase 0 piece that *reads* the legacy tree; they never write to it.
