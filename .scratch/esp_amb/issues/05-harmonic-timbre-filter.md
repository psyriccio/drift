# 05: Harmonic timbre and resonant filtering

**What to build:** The playable Harmonic drone gains a complete timbre palette: band-limited bright waveforms, resonant filtering, filter modulation, drive and optional aggressive oscillator processing, all controllable from MIDI and the browser.

**Blocked by:** 04 — First playable Harmonic drone.

**Status:** ready-for-agent

- [ ] Band-limited saw and square/PWM are available alongside sine and triangle without uncontrolled aliasing in the supported pitch range.
- [ ] A two-pole resonant filter provides LP, BP and HP modes with bounded resonance and controlled self-oscillation.
- [ ] A built-in filter envelope, cutoff modulation and pitch/filter drift operate without consuming future modulation-matrix slots.
- [ ] Optional hard sync, wavefolding and drive can be disabled to reduce DSP cost.
- [ ] Browser parameters and CC71/CC74 update resonance and cutoff smoothly without zipper noise.
- [ ] Offline tests cover filter stability, extreme parameter combinations, bounded output and representative spectral responses.
- [ ] Listening and profiling on the C3 document the cost and audible behaviour of optional sync and folding.
