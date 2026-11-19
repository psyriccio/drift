# 05: Texture Sound editor

**What to build:** A texture designer can shape the complete stereo Texture engine in a Sound subview organized into Source, Filter/Routing, Dust, Slow AM and Output. Level/send relationships use faders, suitable continuous parameters use knobs, and all gate/burst actions remain available without mixing sound design with lane editing.

**Blocked by:** 02 — Perform macro knobs and Master fader.

**Status:** ready-for-agent

- [ ] Sound provides a dedicated Texture subview with Source, Filter/Routing, Dust, Slow AM and Output groups.
- [ ] White, Pink and Brown colour choices plus filter mode and Serial/Parallel routing remain categorical controls with their existing values.
- [ ] Cutoff, Resonance, Decorrelation, Dust Density, Dust Level, AM Depth, AM Rate and Burst Length use suitable shared controls without changing ranges or conversions.
- [ ] Texture Level, Width and FX Send remain independent and use appropriate faders or knobs according to their musical meaning.
- [ ] Gate, Burst and Texture Off retain their existing immediate behaviour and clear active/gate state presentation.
- [ ] Texture Activity and incoming STATE values render accurately without overwriting active pointer or exact-entry sessions.
- [ ] Texture lanes and step editing are not duplicated in Sound.
- [ ] Full-page tests cover every Texture sound parameter and action, including displayed units, min/max values and correct outgoing parameter operations.
