# 22: Seeded generative variation and locks

**What to build:** A generative performer can let DRIFT evolve a pattern without losing their authored base, reproduce a favourite performance from an editable seed, or lock selected layers while others continue changing.

**Blocked by:** 21 — Eight NVS scenes, autosave and Program Change.

**Status:** ready-for-agent

- [ ] A deterministic variation overlay changes permitted events and parameters without modifying the stored base pattern.
- [ ] The browser exposes an editable 32-bit base seed, Randomize Seed, Lock Seed and explicit Regenerate.
- [ ] Independent random streams isolate Harmonic, Texture, Percussion, modulation and sequencing decisions.
- [ ] Global and per-layer locks prevent autonomous variation in the selected scope.
- [ ] Note range, allowed degrees, density and maximum change per cycle bound evolution; fills occur on musical phrase boundaries.
- [ ] Locked seeds reproduce identical musical event traces, while unlocked seeds vary events without changing the underlying patch.
- [ ] Seed values and policies survive Scene save/load, JSON round trips and restart, and automated tests prove non-destructive deterministic behaviour.
