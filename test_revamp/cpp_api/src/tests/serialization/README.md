# serialization — pipeline serialize / deserialize

**Maps legacy:** `serialization_test`.

**Oracle:** self-consistency. Build a pipeline, serialize it, deserialize into a fresh context,
run both on the same fixture and assert the outputs are identical (`out_before == out_after`).
No external reference is needed — the original pipeline is its own oracle.

## Pending

- Round-trip equality for an augmentation graph.
- Round-trip of reader + metadata (labels / bboxes survive serialization).
