# 21: Eight NVS scenes, autosave and Program Change

**What to build:** A performer can keep eight complete Scenes on DRIFT, recall them from the browser or MIDI Program Change, and recover the latest working state after an ordinary restart.

**Blocked by:** 20 — Scene transfer and browser JSON archive.

**Status:** done

- [x] Eight user slots persist complete validated Scenes in NVS without performing NVS operations in the audio path.
- [x] A separate debounced autosave preserves the working state while avoiding continuous flash writes during parameter movement.
- [x] Browser slot controls support saving, loading and identifying user Scenes.
- [x] MIDI Program Change values 0-7 atomically load the corresponding user Scene.
- [x] Corrupt, incomplete or incompatible stored data is rejected without damaging the current sound or other slots.
- [x] Restart tests verify user-scene persistence and working-state recovery, including edits made during the autosave debounce window.
- [x] Version and integrity tests cover every slot, interrupted save behaviour and preservation of all pattern, modulation, quality and seed-policy fields.

**Evidence:** Firmware 0.20.0 / protocol v18 with a 512 KB NVS partition. Eight user slots use keys `s0`-`s7` and a separate `work` autosave key in namespace `drift_scenes`. Each blob is a 16-byte container (magic `DRSC`, container version, kind, slot, declared length, reserved, CRC-32) around the schema-versioned binary Scene, so slot identity, truncation, version and integrity are checked before decoding. Save captures the live Scene in the audio task and encodes it under the Scene lock, but NVS reads and writes happen in the BLE/Serial control task or the dedicated storage task, never on the audio path. Slot load validates the blob, copies it to the live Scene and queues the same atomic recall used by volatile Save/Recall. The storage task debounces working-state autosave by 1.5 s after the last persistent control change, skips NVS while a transfer or export owns the buffers, retries BUSY writes, and restores the autosaved Scene at boot. Program Change 0-7 on any BLE-MIDI channel queues the corresponding slot on the storage task, so the MIDI callback never touches NVS. Browser controls provide slots 1-8, Save slot, Load slot, an occupied-slot mask from SCENE_SLOT_INFO, and English storage/version/checksum diagnostics; `0x29`/`0x2a`/`0x2b` are the slot commands and `0x88` the mask reply. Host `test_scene_store` covers all eight slots, byte-exact round trips for every captured section, autosave restart recovery, latest debounced edit persistence, corrupt/truncated/wrong-slot/version failures, IO failure preserving the previous blob, slot isolation and error details. Host suite 21/21, browser 30/30. Firmware builds at 58.8% RAM / 50.0% flash on ESP32-S3 and 56.6% RAM / 54.1% flash on ESP32-C3. Physical power-cycle and slot endurance checks remain part of the ticket 25 bench pass.
