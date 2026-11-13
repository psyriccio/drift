# 21: Eight NVS scenes, autosave and Program Change

**What to build:** A performer can keep eight complete Scenes on DRIFT, recall them from the browser or MIDI Program Change, and recover the latest working state after an ordinary restart.

**Blocked by:** 20 — Scene transfer and browser JSON archive.

**Status:** ready-for-agent

- [ ] Eight user slots persist complete validated Scenes in NVS without performing NVS operations in the audio path.
- [ ] A separate debounced autosave preserves the working state while avoiding continuous flash writes during parameter movement.
- [ ] Browser slot controls support saving, loading and identifying user Scenes.
- [ ] MIDI Program Change values 0–7 atomically load the corresponding user Scene.
- [ ] Corrupt, incomplete or incompatible stored data is rejected without damaging the current sound or other slots.
- [ ] Restart tests verify user-scene persistence and working-state recovery, including edits made during the autosave debounce window.
- [ ] Version and integrity tests cover every slot, interrupted save behaviour and preservation of all pattern, modulation, quality and seed-policy fields.
