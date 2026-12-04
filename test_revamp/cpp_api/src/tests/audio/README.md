# audio — audio decode & augmentation

Audio reader + audio augmentations.

**Maps legacy:** `audio_tests`.

**Oracle:** A-vs-K against the `rppt_*` audio kernels where one exists; contract checks (shape,
length, sample rate) for ops without a pixel-style reference.

## Pending

- Audio file reader (count / shape / sample-rate contract).
- PreEmphasisFilter, Spectrogram, MelFilterBank, ToDecibels, Resample,
  NonSilentRegionDetection, Normalize, Slice, Pad (A-vs-K / contract).
