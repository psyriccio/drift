# 15: Half-rate FDN reverb and protected master output

**What to build:** A performer can place the complete instrument in a long, modulated stereo space while master protection keeps extreme resonance, feedback and Dirt settings bounded and free of runaway audio.

**Blocked by:** 14 — Layer sends and modulated stereo delay.

**Status:** done

- [x] A four-line FDN reverb runs at 22.05 kHz with appropriate decimation/interpolation and approximately 24 KiB of line storage.
- [x] A mono send sum produces a spacious stereo reverb with damping and smoothly modulated delay lines.
- [x] Delay and reverb share the agreed static memory budget without hidden allocations or live repartitioning.
- [x] Master processing provides summation, soft saturation, Master Volume and a fixed ceiling near −1 dBFS.
- [x] Feedback, self-oscillation and integrating processes remain stable under every supported parameter combination.
- [x] Browser controls expose reverb size, damping, modulation, sends and master level.
- [x] Tests and listening cover long tails, DC/rumble, clipping, transport transitions and worst-case feedback settings.

## Implementation note

Introduced in firmware `0.15.0`, control protocol `v13`, state schema `13` (640-byte payload). Ticket 16 (modulation matrix and macros) is next; tickets 13 and 14 keep their original protocol history, with current-tree version references updated to `0.15.0` / `v13` / schema `13`.

- `firmware/src/audio/reverb.*` holds one static four-line FDN. Line storage is exactly 12,288 signed 16-bit samples (24,576 bytes) across lines of 2,381, 2,767, 3,121 and 4,019 samples, with a 256-sample read margin for modulation. The engine lives in static storage inside the audio task; no allocation occurs in the audio path.
- Full-rate stereo Harmonic, Texture and Percussion sends form a mono send sum. Two cascaded one-pole filters low-pass and decimate the send to 22.05 kHz; the FDN has a normalized Hadamard 4x4 matrix (0.5 coefficients), per-line damping one-poles, Q16 DC blockers, bounded soft saturation and interpolated modulated reads. Stereo wet output is linearly upsampled back to 44.1 kHz.
- Size maps to feedback `10000..31000` Q15. Sends, size feedback, damping, wet mix, modulation depth (`0..10 ms`) and rate (`0..1000 mHz`) are smoothed. A silence floor, a quiet-line counter and an idle counter terminate inaudible tails and report idle state.
- `firmware/src/audio/master.*` accepts an int32 interleaved stereo summation and produces int16. Master Volume is Q15 with smoothing. The stage is linear to a knee at 28000 and uses monotonic rational compression toward a ceiling of 29203 (about -1 dBFS), which is never exceeded. State reports volume, last-block peak, last-block saturated sample count (saturating uint16) and activity.
- Main audio integration sums dry Harmonic/Texture/Percussion, the metronome click, delay wet and reverb wet into a static int32 block before `master_engine_process`, so every source, including the metronome, is master-protected.
- Parameter ids are `0x0800..0x0807` for reverb Harmonic/Texture/Percussion send, size, damping, modulation depth, modulation rate and wet mix, plus `0x0900` for Master Volume. STATE keeps the existing layout through offset 575, adds a 40-byte reverb block at 576 (sends, size, damping, mod depth/rate, wet, effective feedback, total line samples, active flag, reserved) and a 24-byte master block at 616 (volume, peak, saturated count, active flag, reserved).
- The browser raises `MAX_PAYLOAD`/`STATE_SIZE` to 640 and schema/version to 13, adds Reverb and Master panels next to Delay, maps the new parameter ids with the existing debounced `sendParam` path, decodes both state blocks and renders Reverb/Master diagnostics cards.
- Verification on this tree: `cmake --build build-host` is clean with `-Wall -Wextra -Werror`; 15 host test executables pass under ctest, including the new reverb and master suites; 16 browser tests pass; firmware builds at 31.5% RAM and 49.7% flash. `git diff --check` is clean.
- Hardware acceptance: HELLO reports `(13, 13, 0, 15, 0, 640)`. Default reverb state reports size 60, feedback 22600, damping 14000, modulation 3 ms/80 mHz, wet 12000 and 12,288 line samples; default Master Volume is 32767. Maximum reverb feedback plus a maximum-feedback 279 ms multi-tap delay and a sustained Harmonic note ran at 37.4-39.8% CPU with 2101 us maximum, zero deadline misses and zero underruns. Master peak stayed below 29203, the reverb tail remained active after note-off, and setting the sends/wet to zero returned both reverb and master flags to idle. Master Volume 0 reported volume zero and silent master state, then restored cleanly. The board was reset to defaults afterwards.
- The host tests cover a long decaying stereo impulse tail, damping energy change, modulation continuity, maximum-feedback/DC bounds over long runs, DC decay, idle silence, master ceiling under extreme sums, monotonic compression, volume scaling/zero and smoothed volume changes. Subjective listening remains a user step.
