# 10: Pulse and Noise percussion

**What to build:** A rhythm performer can add Pulse/Kick and Noise/Snare parts to the current pattern through two editable percussion lanes, MIDI channel 10 and browser sound controls.

**Blocked by:** 08 — First editable Harmonic sequencer lane.

**Status:** ready-for-agent

- [ ] Two independent percussion instances provide Pulse/Kick and Noise/Snare models without fixed global voice state.
- [ ] Pulse combines a sine/triangle body, pitch envelope and noise click; Noise combines filtered noise and short tonal components.
- [ ] Tune, decay, tone, dirt, level, pan and FX send are editable and produce smooth, bounded results.
- [ ] Velocity affects both level and brightness/drive, while repeated triggers use click-free retrigger behaviour.
- [ ] Two percussion lanes play patterns through the common sample-based scheduler and browser step editor.
- [ ] MIDI channel 10 triggers both models with documented editable note mappings.
- [ ] Host and listening tests cover pitch/decay ranges, velocity response, dense retriggering and output bounds.
