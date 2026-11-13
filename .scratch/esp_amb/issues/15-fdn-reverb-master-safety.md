# 15: Half-rate FDN reverb and protected master output

**What to build:** A performer can place the complete instrument in a long, modulated stereo space while master protection keeps extreme resonance, feedback and Dirt settings bounded and free of runaway audio.

**Blocked by:** 14 — Layer sends and modulated stereo delay.

**Status:** ready-for-agent

- [ ] A four-line FDN reverb runs at 22.05 kHz with appropriate decimation/interpolation and approximately 24 KiB of line storage.
- [ ] A mono send sum produces a spacious stereo reverb with damping and smoothly modulated delay lines.
- [ ] Delay and reverb share the agreed static memory budget without hidden allocations or live repartitioning.
- [ ] Master processing provides summation, soft saturation, Master Volume and a fixed ceiling near −1 dBFS.
- [ ] Feedback, self-oscillation and integrating processes remain stable under every supported parameter combination.
- [ ] Browser controls expose reverb size, damping, modulation, sends and master level.
- [ ] Tests and listening cover long tails, DC/rumble, clipping, transport transitions and worst-case feedback settings.
