# 09: Stereo Texture engine and sequencer lanes

**What to build:** A performer can add evolving stereo noise, resonant air, radio-like textures and crackle events to the Harmonic pattern, controlled from two dedicated lanes, MIDI channel 2 and the browser.

**Blocked by:** 08 — First editable Harmonic sequencer lane.

**Status:** ready-for-agent

- [ ] Two independent noise sources provide white and fixed-point pink-ish/brown-ish colours with bounded state and DC protection.
- [ ] Two resonant filter paths provide LP/BP/HP behaviour, serial/parallel mixing and controllable stereo decorrelation.
- [ ] Dust/crackle generation and slow random amplitude movement support sparse impulses, wind and surf textures.
- [ ] Two independent Texture lanes trigger gates, bursts, filter events and sample-and-hold changes through the common scheduler.
- [ ] MIDI channel 2 and browser controls expose equivalent gates and texture parameters, including level, width and FX send.
- [ ] Offline tests cover noise bounds, colour behaviour, stereo decorrelation, gate timing and click-free bursts.
- [ ] The implementation uses synthesis only, with no sample buffers, granular subsystem or audio-input dependency.
