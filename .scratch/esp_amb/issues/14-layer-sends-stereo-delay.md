# 14: Layer sends and modulated stereo delay

**What to build:** A spatial sound designer can route each sound layer independently into a clear full-rate ping-pong/multi-tap delay and animate its repeats without clicks or memory allocation during playback.

**Blocked by:** 09 — Stereo Texture engine and sequencer lanes; 11 — Metal and Modal percussion.

**Status:** done

- [x] Harmonic, Texture and Percussion sends feed the shared delay independently with bounded levels.
- [x] Delay storage uses approximately 24 KiB and supports full-rate taps up to approximately 279 ms.
- [x] Ping-pong and multi-tap modes produce verified stereo repeats with filtering in the feedback path.
- [x] Delay-time and feedback changes use interpolated reads and safe smoothing without abrupt read-offset jumps.
- [x] Browser controls expose sends, time, taps, feedback, filtering and wet mix.
- [x] Delay memory is assigned during initialization and never reallocated in the audio path.
- [x] Offline and hardware tests cover tap timing, stereo routing, modulation continuity and extreme-feedback bounds.

## Implementation note

Introduced in firmware `0.13.0`, control protocol `v11`, state schema `11` (576-byte payload); the current `0.14.0` tree adds ticket 13 at protocol `v12`, schema `12` without changing the delay block layout. The pre-existing ticket-12 rhythm features and lane indexing are unchanged.

- `firmware/src/audio/delay.*` holds one statically allocated 12,304-sample signed 16-bit line (24,608 bytes). At 44.1 kHz the maximum tap is 279 ms. No allocation occurs in the audio path; the engine lives in static storage inside the audio task.
- Harmonic, Texture and Percussion each have an independent Q15 send. The Harmonic send is a new parameter, while the existing Texture FX send and Percussion voice FX sends feed the same delay so their UI controls remain authoritative. Percussion renders a dedicated FX bus with each voice scaled relative to the highest active voice send; the layer send remains the final shared scale, so per-voice sends stay authoritative without double-scaling.
- Ping-pong mode alternates repeats with one-pole smoothed stereo panning. Multi-tap mode spreads 1-4 interpolated taps across the delay time with alternating left/right placement. Mode changes crossfade.
- Feedback uses a damping one-pole filter, a DC blocker and bounded soft saturation before the line write. Feedback is capped at 30,000 Q15; feedback, send, damping and wet changes are smoothed.
- Delay time is stored in Q16.16 samples and approached with one-pole smoothing. A triangle LFO adds a bounded fractional read offset, so time changes and modulation stay click-free through linear interpolation.
- Parameter ids are `0x0600..0x060a`: Harmonic, Texture and Percussion sends, time ms, taps, mode, feedback, damping, wet mix, modulation depth ms and modulation rate millihz. STATE adds a delay block at offset 512, reserving 40 bytes before the ticket-13 variation block at 552; protocol and state maximum payload is 576 bytes and BLE chunking remains valid.
- The browser adds a Delay panel with all three sends, time, taps, ping-pong/multi-tap mode, feedback, damping, wet mix, modulation depth/rate and a delay diagnostics group.
- Verification: 13 host test executables and 15 browser tests pass on the current 0.14.0 tree, including single-tap timing, ping-pong and multi-tap stereo energy routing, feedback filtering, modulated-time continuity under an abrupt time change, independent sends, extreme-feedback decay and state range checks. On the physical C3, an active 279 ms, 30,000-Q15 feedback, four-tap delay ran at 8.8% CPU alone with zero misses and underruns, and a live percussion hit test kept zero misses. A combined four-lane ratchet plus maximum-feedback delay run produced 1-2 deadline misses, so the full mixed-scene quality limit remains ticket 18 work. Subjective stereo listening remains a user step.
