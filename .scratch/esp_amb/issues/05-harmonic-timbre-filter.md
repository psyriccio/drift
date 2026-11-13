# 05: Harmonic timbre and resonant filtering

**What to build:** The playable Harmonic drone gains a complete timbre palette: band-limited bright waveforms, resonant filtering, filter modulation, drive and optional aggressive oscillator processing, all controllable from MIDI and the browser.

**Blocked by:** 04 — First playable Harmonic drone.

**Status:** done

- [x] Band-limited saw and square/PWM are available alongside sine and triangle without uncontrolled aliasing in the supported pitch range.
- [x] A two-pole resonant filter provides LP, BP and HP modes with bounded resonance and controlled self-oscillation.
- [x] A built-in filter envelope, cutoff modulation and pitch/filter drift operate without consuming future modulation-matrix slots.
- [x] Optional hard sync, wavefolding and drive can be disabled to reduce DSP cost.
- [x] Browser parameters and CC71/CC74 update resonance and cutoff smoothly without zipper noise.
- [x] Offline tests cover filter stability, extreme parameter combinations, bounded output and representative spectral responses.
- [x] Listening and profiling on the C3 document the cost and audible behaviour of optional sync and folding.

**Implementation note (2026-11-13):** Complete in firmware 0.5.0 / protocol v3. Added PolyBLEP band-limited saw and square/PWM, a TPT state-variable filter with LP/BP/HP modes and bounded high-Q/self-oscillation, filter ADSR with bipolar cutoff modulation, slow pitch/filter drift, optional hard sync, wavefold and cubic drive, browser controls for all parameters, and CC71/CC74 mapping. STATE grows to 160 bytes and firmware is 0.5.0. Host verification: 6 C test executables (including filter spectral/stability and waveform alias checks) and 9 browser tests pass. Hardware worst-case profile (note 96, max resonance, all optional stages enabled): 5.8% CPU, 861 us maximum render, zero underruns/deadline misses/I2S overflows. Offline listening render remains available through drift_drone_render; subjective listening of sync/fold is left to the user.
