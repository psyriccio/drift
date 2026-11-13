# 12: IDM rhythm vocabulary

**What to build:** A composer can turn all eight lanes into structured but evolving IDM patterns using Euclidean rhythms, probability, ratchets, swing, microtiming and bounded velocity variation.

**Blocked by:** 09 — Stereo Texture engine and sequencer lanes; 11 — Metal and Modal percussion.

**Status:** ready-for-agent

- [ ] Every Harmonic, Texture and Percussion lane supports Euclidean masks, event probability and bounded velocity variation.
- [ ] Ratchets, swing and signed microtiming are available without changing the underlying base-step representation unexpectedly.
- [ ] Independent lengths, divisions and directions combine correctly across all eight lanes.
- [ ] Browser editing makes rhythm parameters discoverable and allows immediate audition of their effects.
- [ ] Internal ratchet and microtiming events retain sample-offset precision over long polyrhythmic runs.
- [ ] Random decisions use explicit seeded streams and remain inside user-selected probability and velocity bounds.
- [ ] Stress tests verify supported dense patterns without unreported queue overflow, timing collapse or audio underruns.
