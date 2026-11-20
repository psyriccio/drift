# Scenes workspace

Date: 2026-11-20. Durable decisions from ticket 11 of the DRIFT UI
redesign (spec: [../spec.md](../spec.md)), recorded with the ticket 11
commit "Add Scenes workspace with factory browser and archive" (see
`git log` for the hash; this page ships in that same commit).
Production remains a dependency-free single HTML document
(`web/index.html`), no build step, English UI, no
firmware/protocol/schema/opcode/parameter-id or range changes; the
literal DriftCore block is untouched.

## Five separated areas

- The old single Scene control block became **five distinct `.control`
  areas** in the Scenes workspace, moved by the shell in this order:
  Factory browser (anchored `factoryStatus`), User slots (`slotStatus`),
  Volatile scene (`sceneStatus`), Scene archive (`archiveStatus`),
  Startup (`autostart`). Volatile RAM actions, persistent flash slots
  and read-only Factory content are no longer visually mixed.
- Every existing id from the pre-shell markup survives the move
  (the ticket-01 "move once" contract): `factoryScene`, `sceneSlot`,
  `sceneSave/Recall`, `sceneSlotSave/Load`, `factoryLoad/Copy`,
  `sceneDownload/Import`, `sceneFile`, `autostart` all keep their
  listeners and wire behaviour verbatim.
- The long storage/transfer hint wall was split into one concise hint
  per area plus `<details class="advanced">` disclosures carrying the
  technical detail (RAM vs flash, MIDI Program Change 0-7, chunk order,
  checksums, interrupted transfers). Actionable error messages stay
  visible in the status outputs, never behind a disclosure.

## Factory browser

- All 54 read-only scenes render as **optgroups built from
  `Core.FACTORY_SCENE_GROUPS`** (Original, Ambient / Drone, IDM, Dub);
  option values remain the stable catalog indices, never renumbered.
- **`factorySearch`** filters by case-insensitive name substring on the
  local catalog, hiding non-matching `<option>`/`<optgroup>` elements
  only — no rebuild, no renumbering, and it stays enabled while
  disconnected because the catalog lives in DriftCore.
  `factorySearchOut` reports `N of 54 scenes` (derived from
  `Core.FACTORY_SCENES.length`, not hardcoded).
- Load remains **explicit**: selection is protocol silent; the renamed
  "Load factory scene" button sends `SCENE_FACTORY_LOAD` with the
  selected stable ID. `factoryStatus` shows the confirmed result
  (`<name> loaded` / `Factory load failed: <reason>`) and never claims
  an authoritative current-scene identity.
- **Copy to slot always shows its plan first**: `factoryCopyPlan`
  renders `Copy "<scene>" → user slot N` from the shared slot selection
  and updates on every factory/slot change before any frame is sent.
  The destination stays the single `sceneSlot` selection model — no
  second slot picker to disagree with Save/Load.

## User slots

- `slotGrid` renders **eight `.slot-cell` entries** whose
  `data-occupied` state and `saved`/`empty` wording come from the
  existing `SCENE_SLOT_DATA` slot mask (`renderSlotMask`), so occupancy
  is text + styling, never colour alone. The `N *` markers on the
  slot select remain.
- `slotStatus` is now **pure operation status** (last confirmed
  Save/Load or its actionable failure); `renderSlotMask` no longer
  overwrites it with a mask summary, so confirmed messages persist.
  Occupancy display moved to the slot cells.

## Volatile scene, Archive and Startup

- Volatile Save/Recall keep their fire-and-forget frames and ack-driven
  `sceneStatus` messages (`Scene save requested` / `Scene save
  rejected` / `Scene recall requested` / `No saved scene or recall
  rejected`).
- **Archive owns its status**: Download JSON, Import JSON and the
  hidden file input live in one area with `archiveStatus`, and the
  `GET_SCENE` / `SCENE_COMMIT` / `SCENE_ABORT` ack branches report
  there (`Scene export requested`, `Scene imported and recalled`,
  `Scene import rejected: <reason>`, `Scene transfer cancelled`).
  `downloadScene`/`uploadScene` — the version, length-range, chunk-
  order and checksum logic — are untouched; core tests keep covering
  them.
- **Startup** groups the Resume-last-scene toggle; its semantics are
  unchanged (`SET_PARAM AUTOSTART` 0/1, rendered from `FLAGS.AUTOSTART`).
  `startupStatus` summarizes the reported flag (`Resumes playing on
  power-on` / `Restores without playing`) — STATE-derived feedback,
  not invented identity.

## Tests

- Seven new full-page tests at the mock-transport seam cover: the five
  separated areas and complete factory grouping; search filtering with
  stable IDs (match, restore, no-match); explicit factory load with
  confirmed success and busy-failure status plus search-result loading
  the intended ID; slot-mask occupancy, deliberate Save/Load and their
  actionable ack failures; copy plan + copy wire identity and failure;
  volatile separation and save/recall ack messaging; archive ack
  messaging (aborted transfer, rejected commit) and the Startup
  parameter round-trip. The mock transport now replies to
  `SCENE_SLOT_INFO` with a proper `SCENE_SLOT_DATA` frame (configurable
  `slotMask`) and supports configurable `ackResults`/`ackDetails` for
  slot, factory, save and recall opcodes. Core tests and the host
  suite are unchanged and green (108 web tests, 25 host tests).
