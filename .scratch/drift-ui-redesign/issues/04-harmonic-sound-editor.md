# 04: Harmonic Sound editor

**What to build:** A sound designer can edit the complete Harmonic engine in a spacious Sound subview organized by Voice/Field, Oscillators, Amp, Filter, Character/Drift and Output. Musical controls use the shared knobs and faders where suitable, while all harmonic-field, quality and discrete settings remain precise and no sequencer editing is duplicated in Sound.

**Blocked by:** 02 — Perform macro knobs and Master fader.

**Status:** ready-for-agent

- [ ] Sound provides a dedicated Harmonic subview with clear Voice/Field, Oscillators, Amp, Filter, Character/Drift and Output groups.
- [ ] Root, scale, quantization, register low/high and the twelve-degree user scale remain complete and retain mandatory-root and range behaviour.
- [ ] Quality profile and Harmonic voice limit remain explicit, preserve Balanced Space/Wide Harmony limits and do not silently alter DSP or capacity.
- [ ] Oscillator A/B waveforms, levels, coarse/fine tuning, semitone/ratio selection, pulse width and dissonance are all available with controls appropriate to continuous, bipolar or discrete values.
- [ ] Amp Attack/Release and the complete filter ADSR use compact grouped controls while preserving existing nonlinear millisecond mappings.
- [ ] Filter mode, Cutoff, Resonance and bipolar Filter Envelope Amount preserve existing ranges and musical conversion behaviour.
- [ ] Drive, Fold, Sync, their amounts, Pitch/Filter Drift, Drift Rate and Dissonance retain their existing semantics and safe ranges.
- [ ] Harmonic Level and Pan remain independent of the single persistent Master Volume control.
- [ ] Incoming STATE updates and active-edit protection work for every control, including user-scale buttons and focused exact-entry sessions.
- [ ] Harmonic lanes and their step data are not duplicated in Sound.
- [ ] Full-page tests exercise every Harmonic parameter family through the visible editor and assert correct parameter operations, displayed values and state rendering.
