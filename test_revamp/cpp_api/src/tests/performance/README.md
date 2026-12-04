# performance — throughput (non-correctness)

**Maps legacy:** `performance_tests` and `performance_tests_with_depth`.

These are **not** a correctness gate. They measure throughput (images/sec) and latency across
prefetch queue depths and report the numbers; an optional regression threshold can fail the job
if throughput drops below a recorded baseline.

**CI tier:** separate, non-gating performance job — kept out of the default correctness run so a
noisy perf number never blocks a merge.

## Pending

- Single-pipeline throughput across queue depths 1..N.
- With-depth variant mirroring the legacy `performance_tests_with_depth` matrix.
