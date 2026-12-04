# video — video & batched JPEG decode

**Maps legacy:** `video_tests` (rocDecode sequence reader and rocJPEG batch decode).

**Oracle:** decode/structural sanity — frame/sequence count, per-frame dimensions, layout, and
determinism of the decoded sequence; not a per-pixel reference (codec output is not bit-exact
across backends).

## Pending

- rocDecode video sequence reader (sequence length / frame dims / stride contract).
- rocJPEG batch decode (count / dims / layout contract).
- Gated behind the rocDecode/rocJPEG availability checks the legacy CMake already uses.
