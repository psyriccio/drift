# 11: Scene browser and archive workflows

**What to build:** A preset user can find and audition all 54 Factory scenes, manage eight persistent User slots, use volatile Save/Recall and perform JSON/startup operations from clearly separated Scenes areas. Every operation exposes its destination and actual result without weakening existing validation, transfer integrity or atomic recall.

**Blocked by:** 01 — Full-page UI test seam and workspace shell.

**Status:** done

- [x] The Factory browser contains all 54 read-only scenes grouped as Original, Ambient/Drone, IDM and Dub.
- [x] Search filters the existing catalog without changing stable Factory IDs, and selecting a result still loads the intended scene.
- [x] Factory Load is explicit and displays the confirmed selected scene's success/failure status without inventing authoritative current-scene identity.
- [x] Eight User slots show occupied state from the existing slot mask and provide deliberate Save/Load actions.
- [x] Volatile Save/Recall are separated visually and conceptually from persistent User slots and read-only Factory content.
- [x] Copy to Slot always shows the selected Factory scene and explicit destination User slot before the operation.
- [x] JSON Download and Import are grouped in Archive and retain version, range, integrity, chunk-order and interrupted-transfer error reporting.
- [x] Resume last scene on power-on is grouped with Startup settings and retains its persistent parameter semantics.
- [x] Existing atomic validated recall, no-change-on-failure and transfer abort/reconnect behaviour remain unchanged.
- [x] Long storage/transfer explanations become concise user guidance with technical detail behind help disclosures; actionable errors remain visible.
- [x] Full-page tests reuse deterministic Scene fixtures and cover Factory grouping/search/load/copy, slot mask/save/load, volatile actions, archive entry points, autostart and success/failure messaging at the mock transport boundary.

## Comments

2026-11-20 (closeout): implementation shipped in `b476fdd` ("Add Scenes
workspace with factory browser and archive"). The acceptance criteria above
are covered by the automated suite (`node --test tests/web/*.test.mjs`,
122/122) and by the decisions and evidence recorded in
[../wiki/2026-11-20-scenes-workspace.md](../wiki/2026-11-20-scenes-workspace.md).
Closed during the DRIFT UI redesign tracker closeout; the criteria keep their
original wording.
