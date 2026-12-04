# nonrpp — operators with no RPP kernel

Operators that do **not** route through `rppt_*`, so there is no A-vs-K pixel oracle. These are
validated by **contract / property** checks (shape, dtype, range, determinism, distribution
moments) rather than by matching a reference buffer.

**Maps legacy:** the random/generator and host-function cases scattered through the legacy
`unit_tests` matrix.

## Pending

- `distribution_test.cpp` — UniformDistribution, NormalDistribution (moment/seed-determinism
  contract).
- PythonFunction / external callbacks (passthrough + shape contract).
- OneHot / label ops.
