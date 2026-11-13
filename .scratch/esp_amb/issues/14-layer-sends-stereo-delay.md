# 14: Layer sends and modulated stereo delay

**What to build:** A spatial sound designer can route each sound layer independently into a clear full-rate ping-pong/multi-tap delay and animate its repeats without clicks or memory allocation during playback.

**Blocked by:** 09 — Stereo Texture engine and sequencer lanes; 11 — Metal and Modal percussion.

**Status:** ready-for-agent

- [ ] Harmonic, Texture and Percussion sends feed the shared delay independently with bounded levels.
- [ ] Delay storage uses approximately 24 KiB and supports full-rate taps up to approximately 279 ms.
- [ ] Ping-pong and multi-tap modes produce verified stereo repeats with filtering in the feedback path.
- [ ] Delay-time and feedback changes use interpolated reads and safe smoothing without abrupt read-offset jumps.
- [ ] Browser controls expose sends, time, taps, feedback, filtering and wet mix.
- [ ] Delay memory is assigned during initialization and never reallocated in the audio path.
- [ ] Offline and hardware tests cover tap timing, stereo routing, modulation continuity and extreme-feedback bounds.
