# 05: Texture Sound editor

**What to build:** A texture designer can shape the complete stereo Texture engine in a Sound subview organized into Source, Filter/Routing, Dust, Slow AM and Output. Level/send relationships use faders, suitable continuous parameters use knobs, and all gate/burst actions remain available without mixing sound design with lane editing.

**Blocked by:** 02 — Perform macro knobs and Master fader.

**Status:** done

- [x] Sound provides a dedicated Texture subview with Source, Filter/Routing, Dust, Slow AM and Output groups.
- [x] White, Pink and Brown colour choices plus filter mode and Serial/Parallel routing remain categorical controls with their existing values.
- [x] Cutoff, Resonance, Decorrelation, Dust Density, Dust Level, AM Depth, AM Rate and Burst Length use suitable shared controls without changing ranges or conversions.
- [x] Texture Level, Width and FX Send remain independent and use appropriate faders or knobs according to their musical meaning.
- [x] Gate, Burst and Texture Off retain their existing immediate behaviour and clear active/gate state presentation.
- [x] Texture Activity and incoming STATE values render accurately without overwriting active pointer or exact-entry sessions.
- [x] Texture lanes and step editing are not duplicated in Sound.
- [x] Full-page tests cover every Texture sound parameter and action, including displayed units, min/max values and correct outgoing parameter operations.

## Comments

2026-11-20 (closeout): implementation shipped in `17db626` ("Add Texture Sound
editor subview with grouped controls"). The acceptance criteria above are
covered by the automated suite (`node --test tests/web/*.test.mjs`, 122/122)
and by the decisions and evidence recorded in
[../wiki/2026-11-20-texture-sound-editor.md](../wiki/2026-11-20-texture-sound-editor.md).
Closed during the DRIFT UI redesign tracker closeout; the criteria keep their
original wording.
