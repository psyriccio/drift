# 10: FX & Modulation workspace

**What to build:** A spatial and modulation designer can adjust Delay, Reverb and all eight modulation routes in one focused workspace. Faders make sends and mixes readable, knobs make processor and modulation values direct to edit, and collapsible source groups prevent setup controls from overwhelming routing or live feedback.

**Blocked by:** 02 — Perform macro knobs and Master fader.

**Status:** done

- [x] Delay and Reverb appear as distinct processor panels with their existing activity/status feedback.
- [x] Harmonic, Texture and Percussion sends for both processors use faders and preserve mirroring with existing Texture/Percussion layer sends.
- [x] Delay Time, Taps, Mode, Feedback, Damping, Wet Mix and movement controls remain complete with controls suited to continuous or discrete values.
- [x] Reverb Size, Damping, Wet Mix and movement controls remain complete and preserve existing feedback/size semantics.
- [x] Delay and Reverb modulation depth/rate are grouped as Movement without altering existing smoothing or ranges.
- [x] Eight modulation routes are scannable source-to-destination rows with source, destination, signed Amount and unipolar/bipolar controls.
- [x] Signed route Amount uses a bipolar knob with a clear zero and preserves existing Q15 conversion.
- [x] Four LFOs, two Random Walks, two S&H sources and four MIDI CC sources retain every rate, shape, phase, seed and controller setting in collapsible source groups.
- [x] Live source values and active route counts are read-only feedback and cannot imply editing a generated source value.
- [x] Incoming STATE updates respect active edits and render all destinations, sources and route status correctly.
- [x] Full-page tests cover every FX/send family and modulation source/route family through visible controls, formatted values and protocol operations at the mock transport boundary.

## Comments

2026-11-20 (closeout): implementation shipped in `7a40817` ("Add FX and
modulation workspace"). The acceptance criteria above are covered by the
automated suite (`node --test tests/web/*.test.mjs`, 122/122) and by the
decisions and evidence recorded in
[../wiki/2026-11-20-fx-and-modulation-workspace.md](../wiki/2026-11-20-fx-and-modulation-workspace.md).
Closed during the DRIFT UI redesign tracker closeout; the criteria keep their
original wording.
