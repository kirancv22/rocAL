#!/usr/bin/env python3
# Copyright (c) 2025 Advanced Micro Devices, Inc.
"""Generate skip_list.txt from skip_list.py.

skip_list.py is the single source of truth for the known-defect skip list; it is consumed
directly by the Phase 0 Python pixel comparator (image_comparison.py). The C++ GTest suite
cannot import a Python module, so it reads a flat text file instead (via ROCAL_TEST_SKIP_LIST,
see cpp_api/src/framework/skip_list.{h,cpp}). This script derives that text file from the
Python list so there is exactly one list to maintain.

Do not hand-edit skip_list.txt -- edit skip_list.py and re-run:

    python3 test_revamp/common/generate_skip_list.py
"""
import argparse
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from skip_list import SKIP_LIST  # noqa: E402

HEADER = """\
# rocAL skip list -- GENERATED FROM skip_list.py, do not edit by hand.
#
# Source of truth : skip_list.py (also consumed by the Phase 0 pixel comparator).
# Regenerate      : python3 test_revamp/common/generate_skip_list.py
#
# One fnmatch-style glob per line; everything after '#' is a comment (the reason + tracking
# ref). Read by the C++ GTest suite via ROCAL_TEST_SKIP_LIST. A matched case is reported
# SKIPPED, never PASSED. Set ROCAL_TEST_NO_SKIP_LIST=1 (or the ROCAL_RUN_SKIPPED alias) to
# ignore the list and run every case for real.
"""


def main() -> int:
    default_out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "skip_list.txt")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--out", default=default_out,
        help="output path for skip_list.txt (default: alongside skip_list.py; the CMake build "
             "passes the build-tree path so the file is never committed)")
    out_path = parser.parse_args().out
    os.makedirs(os.path.dirname(os.path.abspath(out_path)), exist_ok=True)
    with open(out_path, "w") as f:
        f.write(HEADER)
        for entry in SKIP_LIST:
            reason = " ".join(entry.reason.split())  # collapse multi-line reasons to one line
            f.write(f"\n{entry.pattern}  # {reason} ({entry.ref})")
        f.write("\n")
    print(f"wrote {out_path} ({len(SKIP_LIST)} entries)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
