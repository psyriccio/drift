# 12: IDM rhythm vocabulary

**What to build:** A composer can turn all eight lanes into structured but evolving IDM patterns using Euclidean rhythms, probability, ratchets, swing, microtiming and bounded velocity variation.

**Blocked by:** 09 — Stereo Texture engine and sequencer lanes; 11 — Metal and Modal percussion.

**Status:** done

- [x] Every Harmonic, Texture and Percussion lane supports Euclidean masks, event probability and bounded velocity variation.
- [x] Ratchets, swing and signed microtiming are available without changing the underlying base-step representation unexpectedly.
- [x] Independent lengths, divisions and directions combine correctly across all eight lanes.
- [x] Browser editing makes rhythm parameters discoverable and allows immediate audition of their effects.
- [x] Internal ratchet and microtiming events retain sample-offset precision over long polyrhythmic runs.
- [x] Random decisions use explicit seeded streams and remain inside user-selected probability and velocity bounds.
- [x] Stress tests verify supported dense patterns without unreported queue overflow, timing collapse or audio underruns.

## Implementation note

Implemented in firmware `0.12.0`, control protocol `v10`, state schema `10` (512-byte payload). Lane 7 is the second Harmonic lane; Texture lanes keep slots 1-2, Percussion lanes slots 3-6 and Harmonic lane 1 keeps slot 0.

- `sequencer_pattern_t` stores a 64-bit Euclidean mask, probability 0-100, velocity variation 0-127, ratchets 1-8, swing 0-100, signed microtiming -1000..+1000 samples and a 32-bit seed. The authored base steps remain unchanged; the mask gates them at scheduling time.
- `EVENT_SEQ_RATCHET` carries absolute sample offsets between base ticks. Microtiming and swing shift the base event with sample-accurate timestamps, and planning includes a negative-microtiming lead so signed offsets stay in the future.
- Probability and velocity draws are stateless hashes of the lane seed, lane index and per-lane event counter, giving independent, repeatable streams. Restarting from the same seed reproduces the same decisions.
- Lane parameters extend `0x0300 + lane * 0x10 + field` with fields 4-12. STATE adds eight 24-byte per-lane rhythm blocks at offset 320; protocol and state maximum payload is 512 bytes and BLE chunking remains valid.
- The browser adds a second Harmonic lane editor, a shared eight-lane Rhythm editor and Euclidean steps/pulses/rotate generation for immediate audition.
- Verification: 12 host test executables and 14 browser tests pass on the combined 0.13.0 tree, including Euclidean density, probability/velocity bounds, seeded repeatability, ratchet timestamps, swing, signed microtiming, eight independent lanes, 5,000 long-run ratchet steps and an eight-lane 300 BPM 1/32 ratchet stress run with zero queue drops. The physical C3 ran four Percussion lanes at 300 BPM with ratchet 2, probability 88, swing 20 and +50-sample microtiming at 40.9% CPU, 1187 us average and 2433 us maximum with zero deadline misses and underruns. The full eight-lane ratchet maximum was host-stressed but not hardware-profiled; that combined limit moves to ticket 18.
