# test_revamp/python_api — pytest suite (Phase 2+, slot reserved)

Reserved home for the pytest suite (readers, decoders, iterators, API-contract, pipeline).
**Not part of Phase 0 or Phase 1** — created now only so the layout is stable and the later
phases land in their final place. The revamped counterpart to the legacy `tests/python_api`,
which stays frozen until it is migrated or retired.

Planned contents (see the revamp plan §2.1 / §3.3–§3.6):

```
conftest.py            device param, data root, seeded RNG, pipeline lifecycle
test_readers/          reader/loader conformance matrix (Phase 5)
test_decoders/
test_augmentations/    backend-equivalence (CPU vs GPU) checks
test_api_contract/     signature/arity/enum round-trip (Phase 3)  ← replaces legacy tests/pybind print-loops
test_iterators/        pytorch / tf / jax / generic
test_pipeline/
```
