# 22: Seeded generative variation and locks

**What to build:** A generative performer can let DRIFT evolve a pattern without losing their authored base, reproduce a favourite performance from an editable seed, or lock selected layers while others continue changing.

**Blocked by:** 21 — Eight NVS scenes, autosave and Program Change.

**Status:** done

- [x] A deterministic variation overlay changes permitted events and parameters without modifying the stored base pattern.
- [x] The browser exposes an editable 32-bit base seed, Randomize Seed, Lock Seed and explicit Regenerate.
- [x] Independent random streams isolate Harmonic, Texture, Percussion, modulation and sequencing decisions.
- [x] Global and per-layer locks prevent autonomous variation in the selected scope.
- [x] Note range, allowed degrees, density and maximum change per cycle bound evolution; fills occur on musical phrase boundaries.
- [x] Locked seeds reproduce identical musical event traces, while unlocked seeds vary events without changing the underlying patch.
- [x] Seed values and policies survive Scene save/load, JSON round trips and restart, and automated tests prove non-destructive deterministic behaviour.

**Evidence:** Firmware 0.21.0 / protocol v19 / state schema 17 adds a non-destructive overlay built from the active A/B/C/D bank. generative_build copies the base, then mutates only unlocked harmonic, texture and percussion lanes using independent seed-derived streams for each domain and lane; the stored base is byte-identical after every build. The overlay bounds note choices to the configured low/high register and 12-bit degree mask, limits each lane to max_change edits per phrase, and can add deterministic fills only at phrase boundaries. Lock Seed selects repeat policy and freezes the overlay; Evolving rebuilds unlocked lanes at phrase boundaries; Regenerate increments the persisted generation counter and rebuilds immediately. Global and eight per-lane lock bits preserve selected scopes. Browser controls add the 32-bit seed, Randomize Seed, Lock Seed, Regenerate, note range, allowed-degree checkboxes, density, maximum change, phrase bars and fill. Host `test_generative` proves deterministic repeatability, a non-destructive base, different seeds and phrases produce different overlays, global/lane locks, note-range and degree constraints, the per-phrase change bound, phrase fills, and independent streams. Scene tests cover the expanded seed-policy section and an old 3-byte section fallback; Scene-store/autosave tests preserve seed, generation, policy and bounds; browser tests cover generative parameters, state fields and JSON round trips. Host suite 22/22, browser 32/32. Builds: ESP32-S3 62.2% RAM / 50.5% flash, ESP32-C3 60.1% RAM / 55.2% flash.
