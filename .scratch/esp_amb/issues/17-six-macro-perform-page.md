# 17: Six-macro Perform page

**What to build:** A performer can shape the complete instrument from one English Perform page using Density, Motion, Tension, Space, Dirt, Chaos and Master Volume, with equivalent global MIDI control.

**Blocked by:** 12 — IDM rhythm vocabulary; 16 — Modulation sources and eight-slot matrix.

**Status:** ready-for-agent

- [ ] Density changes event activity without changing the hardware voice limit; Motion changes modulation/spatial movement without changing tempo.
- [ ] Tension changes dissonance, drift, resonance and instability; Space changes sends, size, feedback and width without reallocating buffers.
- [ ] Dirt changes drive, folding and roughness without changing the output ceiling; Chaos changes deviations rather than mean density.
- [ ] Macros offset stored base parameters through musical curves, compose correctly with modulation and remain clamped to safe ranges.
- [ ] Chaos at zero produces deterministic playback, and extreme combinations of every macro remain stable.
- [ ] CC20–26 and the CC1 Motion alias match browser behaviour; the Perform workflow does not require downloading an entire Scene.
- [ ] Browser and host tests verify macro semantics, MIDI parity, smoothing, base-parameter preservation and extreme settings.
