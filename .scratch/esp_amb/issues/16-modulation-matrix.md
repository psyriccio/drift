# 16: Modulation sources and eight-slot matrix

**What to build:** A modulation designer can route slow LFOs, smooth random sources, triggered randomness, sequencer modulation and MIDI CC into engine and FX parameters through eight editable routes.

**Blocked by:** 15 — Half-rate FDN reverb and protected master output.

**Status:** ready-for-agent

- [ ] Four LFOs provide shape, phase and rates from very slow movement through approximately 40 Hz.
- [ ] Two smooth random-walk and two triggered sample-and-hold sources operate with explicit independent random streams.
- [ ] MIDI CC and sequencer modulation lanes are available as modulation sources.
- [ ] Eight slots provide source, destination, signed amount and unipolar/bipolar behaviour without consuming built-in envelope routes.
- [ ] The browser matrix allows complete route editing and immediate audition.
- [ ] Control-rate values are interpolated to sample-level targets, while click-sensitive envelopes and VCAs retain appropriate sample-rate behaviour.
- [ ] Tests cover every destination class, bipolar ranges, smoothing, independent seeds and the explicit absence of nested modulation-of-modulation.
