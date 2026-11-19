# 10: FX & Modulation workspace

**What to build:** A spatial and modulation designer can adjust Delay, Reverb and all eight modulation routes in one focused workspace. Faders make sends and mixes readable, knobs make processor and modulation values direct to edit, and collapsible source groups prevent setup controls from overwhelming routing or live feedback.

**Blocked by:** 02 — Perform macro knobs and Master fader.

**Status:** ready-for-agent

- [ ] Delay and Reverb appear as distinct processor panels with their existing activity/status feedback.
- [ ] Harmonic, Texture and Percussion sends for both processors use faders and preserve mirroring with existing Texture/Percussion layer sends.
- [ ] Delay Time, Taps, Mode, Feedback, Damping, Wet Mix and movement controls remain complete with controls suited to continuous or discrete values.
- [ ] Reverb Size, Damping, Wet Mix and movement controls remain complete and preserve existing feedback/size semantics.
- [ ] Delay and Reverb modulation depth/rate are grouped as Movement without altering existing smoothing or ranges.
- [ ] Eight modulation routes are scannable source-to-destination rows with source, destination, signed Amount and unipolar/bipolar controls.
- [ ] Signed route Amount uses a bipolar knob with a clear zero and preserves existing Q15 conversion.
- [ ] Four LFOs, two Random Walks, two S&H sources and four MIDI CC sources retain every rate, shape, phase, seed and controller setting in collapsible source groups.
- [ ] Live source values and active route counts are read-only feedback and cannot imply editing a generated source value.
- [ ] Incoming STATE updates respect active edits and render all destinations, sources and route status correctly.
- [ ] Full-page tests cover every FX/send family and modulation source/route family through visible controls, formatted values and protocol operations at the mock transport boundary.
