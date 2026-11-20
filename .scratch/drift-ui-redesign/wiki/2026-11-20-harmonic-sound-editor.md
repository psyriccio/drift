# Harmonic Sound editor

Date: 2026-11-20. Durable decisions from ticket 04 of the DRIFT UI
redesign (spec: [../spec.md](../spec.md)). Production remains a
dependency-free single HTML document (`web/index.html`), no build step,
English UI, no firmware/protocol/schema/parameter-id/range changes.

## Ticket 04 — Harmonic subview in Sound (this commit)

- **Subview structure.** The Sound workspace gained its first subview:
  one container `.control.sound-subview` with id `sound-harmonic`,
  holding six `.sound-group` sections in signal-path order — Voice /
  field, Oscillators, Amp, Filter, Character / drift, Output. The shell
  move map now moves the whole subview by a single anchor
  (`sound-harmonic`); the old per-control sound anchors
  (`harmonicLevel`, `attack`, `osc1Wave`, `filterMode`,
  `filterEnvAmount`, `characterOut`, `driftOut`, `dissonance`) are gone.
  Group membership is user-visible (h4 headings), not just classes.
- **Harmonic field relocated into Sound.** The "Harmonic field" control
  (Quality profile, Voices, Root, Scale, Quantize, register Low/High,
  the twelve user-scale pads) moved from Perform into the subview's
  Voice / field group. This supersedes ticket 03's Perform placement
  and matches the spec's Sound composition ("Harmonic follows
  Voice/Field, Oscillators, Amp, Filter, Character/Drift and Output
  groups"); Perform keeps the keyboard, expressive knobs and octave.
  All field behaviour is untouched: mandatory root pad, Low+11 range
  rule, and the 750 ms user-scale STATE-session guard.
- **Nonlinear knobs live in real units.** `DriftControls.createKnob`
  gained two additive options, `toFraction`/`fromFraction` (both
  required together; default stays linear so every existing control is
  bit-identical). They drive only the dial position and the pointer
  drag; keyboard, wheel, exact entry and `aria-valuenow` operate in the
  control's real value space. Consequences:
  - Amp Attack/Release and the filter ADSR stages are compact knobs in
    milliseconds (1–20000, sweep fraction `ln(ms)/ln(20000)`), so
    contours can be compared side by side and exact entry accepts a
    known millisecond value directly (old position-space sliders hid
    the mapping and offered no entry at all).
  - Cutoff is a knob in hertz (20–18000, sweep fraction
    `log900(hz/20)`), preserving the previous logarithmic curve.
  The old `sliderToMs`/`msToSlider`/`sliderToHz`/`hzToSlider` helpers
  were removed with the sliders that used them; wire conversions are
  unchanged.
- **Control choices.** Knobs: Osc A/B levels, Osc B fine (bipolar,
  signed cents), Pulse width (5–95%), Dissonance (cents), Attack,
  Release, Cutoff, Resonance, Filter env amount (bipolar, signed
  percent), filter ADSR (compact), Drive/Fold amounts, Pitch drift,
  Filter drift (10-cent step preserved), Drift rate (millihertz,
  `x.xxx Hz` text), Pan (bipolar, "Center"/"L n%"/"R n%"). Fader:
  Harmonic level (layer level; Master stays the only other level
  fader). Numeric fields kept: Osc B coarse semitones (exact entry,
  still disabled in ratio interval mode) and register Low/High.
  Selects kept: waves, semitone/ratio interval, filter mode, quality
  profile, voice limit. Toggles kept: Drive/Fold/Sync enables,
  Quantize. Reset (double-click) restores each parameter's declared
  previous default; bipolar controls mark their 0 centre.
- **Send behaviour.** All `sendParam` debounce keys are unchanged
  (`attack`, `filterCutoff`, …). Pitch Drift and Filter Drift now send
  only their own parameter through their own knob instead of the old
  handler sending both together. STATE rendering goes through
  `setValueExternal`, which is stronger than the old `setIfIdle`:
  focused, dragging and exact-entry sessions are all protected on
  every Harmonic control, not just the focused one.
- **Tests.** Eight new full-page tests cover the six groups and their
  members, field/quality completeness (including the Wide Harmony
  three-voice cap and the user-scale session guard), oscillator
  levels/tuning/pulse width/dissonance with wire values, envelope
  nonlinear sweep + exact ms entry + range rejection, filter mode,
  cutoff/resonance/bipolar env amount mappings, character/drift
  semantics and step validation, level fader vs Master independence,
  and STATE protection. No lane or step data appears in Sound.
