# 11: Scene browser and archive workflows

**What to build:** A preset user can find and audition all 54 Factory scenes, manage eight persistent User slots, use volatile Save/Recall and perform JSON/startup operations from clearly separated Scenes areas. Every operation exposes its destination and actual result without weakening existing validation, transfer integrity or atomic recall.

**Blocked by:** 01 — Full-page UI test seam and workspace shell.

**Status:** ready-for-agent

- [ ] The Factory browser contains all 54 read-only scenes grouped as Original, Ambient/Drone, IDM and Dub.
- [ ] Search filters the existing catalog without changing stable Factory IDs, and selecting a result still loads the intended scene.
- [ ] Factory Load is explicit and displays the confirmed selected scene's success/failure status without inventing authoritative current-scene identity.
- [ ] Eight User slots show occupied state from the existing slot mask and provide deliberate Save/Load actions.
- [ ] Volatile Save/Recall are separated visually and conceptually from persistent User slots and read-only Factory content.
- [ ] Copy to Slot always shows the selected Factory scene and explicit destination User slot before the operation.
- [ ] JSON Download and Import are grouped in Archive and retain version, range, integrity, chunk-order and interrupted-transfer error reporting.
- [ ] Resume last scene on power-on is grouped with Startup settings and retains its persistent parameter semantics.
- [ ] Existing atomic validated recall, no-change-on-failure and transfer abort/reconnect behaviour remain unchanged.
- [ ] Long storage/transfer explanations become concise user guidance with technical detail behind help disclosures; actionable errors remain visible.
- [ ] Full-page tests reuse deterministic Scene fixtures and cover Factory grouping/search/load/copy, slot mask/save/load, volatile actions, archive entry points, autostart and success/failure messaging at the mock transport boundary.
