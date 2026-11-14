# 19: Versioned Scene snapshot and atomic recall

**What to build:** A user can capture and recall a complete volatile Scene, hearing the instrument return to exactly the stored musical state only after the entire snapshot has passed validation.

**Blocked by:** 13 — Four pattern variations; 18 — Representative benchmark and explicit quality profiles.

**Status:** done

- [x] One volatile Scene captures all engine, harmonic-field, pattern-variation, modulation, macro, FX, quality and random-policy state.
- [x] The binary representation has a schema version, stable parameter IDs, declared length and integrity checking independent of C structure layout.
- [x] Loading validates the complete snapshot and applies it atomically without exposing a partially updated patch to the audio engine.
- [x] Unknown fields and compatible missing fields follow documented ignore/default rules; incompatible major versions fail clearly.
- [x] A browser user can save and recall the volatile Scene through a simple control operation.
- [x] Host tests cover complete round trips, corrupted lengths/checksums, invalid ranges, unknown fields and atomic failure behaviour.
- [x] The schema reserves the agreed seed-policy semantics needed by the later generative ticket without changing unrelated Scene data.

**Evidence:** Firmware 0.19.0 / protocol v17 / schema 16. Scene binary uses stable section ids, schema major/minor, declared payload length and CRC-32, with manual little-endian field serialization independent of C layout. Unknown sections are ignored and missing sections receive engine defaults; incompatible major versions fail with a version error. Host drift_scene_tests covers default and complete round trips, all four pattern banks, Texture/Percussion/Delay/Reverb/Master/modulation/macros/quality/seed policy, unknown and missing sections, corrupted magic/schema/length/CRC/section length, invalid ranges, atomic failed recall and full engine application. Hardware save/recall restored tempo 150, root 3, lane length 12, macro Density 100, Wide Harmony profile with a two-voice limit and pattern metadata after each was changed, with zero deadline misses or underruns; Recall peaked at 2362 us; a playing recall continued the transport at the restored tempo with zero misses, underruns or overflows. Browser Save/Recall use protocol 0x20/0x21. Host suite 19/19, browser 21/21. Volatile only; NVS and JSON remain tickets 20-21.
