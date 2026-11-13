# 19: Versioned Scene snapshot and atomic recall

**What to build:** A user can capture and recall a complete volatile Scene, hearing the instrument return to exactly the stored musical state only after the entire snapshot has passed validation.

**Blocked by:** 13 — Four pattern variations; 18 — Representative benchmark and explicit quality profiles.

**Status:** ready-for-agent

- [ ] One volatile Scene captures all engine, harmonic-field, pattern-variation, modulation, macro, FX, quality and random-policy state.
- [ ] The binary representation has a schema version, stable parameter IDs, declared length and integrity checking independent of C structure layout.
- [ ] Loading validates the complete snapshot and applies it atomically without exposing a partially updated patch to the audio engine.
- [ ] Unknown fields and compatible missing fields follow documented ignore/default rules; incompatible major versions fail clearly.
- [ ] A browser user can save and recall the volatile Scene through a simple control operation.
- [ ] Host tests cover complete round trips, corrupted lengths/checksums, invalid ranges, unknown fields and atomic failure behaviour.
- [ ] The schema reserves the agreed seed-policy semantics needed by the later generative ticket without changing unrelated Scene data.
