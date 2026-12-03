# rocAL Tests

rocAL test suite to verify installation and functionality

* [C++ API functionality tests](cpp_api)
* [Python API functionality tests](python_api)

---

## A new test suite is being built (and will replace this one)

This `tests/` folder is the **current, original** test suite — it is what CTest and CI run
today. It is being **left exactly as-is** (frozen) while a **replacement** is developed.

**Why a replacement:** the current suite cannot reliably report failures — its image
comparator returns success even when images differ, skips some operations based on their file
name, and checks results against reference images rocAL generated itself. A broken rocAL can
still pass here.

**Where the new suite lives:** a separate top-level folder, [`../test_revamp/`](../test_revamp).
It is fully independent — its own CMake, nothing shared with this folder — so work on it cannot
affect the tests running today. It adds real pass/fail results, checks each operation against
the library underneath rocAL (no stored reference images, no internal datasets), and is built
with GoogleTest (C++) and pytest (Python).

**What happens to this folder:** nothing changes here until the new suite is proven on
hardware and wired into CI. At that point CI switches over, this `tests/` folder is removed,
and `test_revamp/` is renamed to `tests/`.

See [`../test_revamp/README.md`](../test_revamp/README.md) for the new layout and the step-by-step
switch-over plan, and [`../TESTING.md`](../TESTING.md) for the testing strategy and policy.
