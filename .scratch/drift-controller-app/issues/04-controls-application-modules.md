# 04: Controls and application modules

**What to build:** The remaining monolith is gone: controls and the application live in modules, the document contains no inline scripts, and the entry point wires core, controls, transports and workspaces together. Behaviour is unchanged.

**Blocked by:** 03 Control-transport contract, browser adapters and host seam.

**Status:** done

- [x] The document source contains no inline script blocks; the artifact is produced from modules only.
- [x] The controls module owns knob and fader pointer, keyboard, wheel gating, exact entry and reset behaviour.
- [x] The application module owns the shell, transport bar, polling and all six workspaces, and imports core, controls and the host selector.
- [x] All existing workspace, navigation, focus-exclusion and protocol-silence tests pass against the artifact.
- [x] Connect, disconnect, reconnect, editing and Scene operations behave as before.
- [x] The artifact remains a single self-contained file and still exposes the core global.
- [x] No workspace capability is dropped or duplicated during the move.

## Comments

**2026-11-20** — The monolith is gone. `web/src/app.js` was removed and replaced by `web/src/app/`; `web/src/main.js` now imports only `./app/index.js`, and the application entry imports core and controls. `web/src/controls.js` is unchanged: no knob/fader pointer, keyboard, wheel, entry or reset logic remained in the application code.

Module tree and responsibilities:

- `web/src/app/index.js` — boot and wiring. Imports core, controls and every application module; builds the shell and workspaces in dependency order, registers the cross-workspace final control refresh, composes `renderState` from the workspace renderers and starts the connection seam.
- `web/src/app/session.js` — shared store: the `ui` element map, workspace metadata, sounding/pressed note sets, and the live-bound `client`, `transport`, `lastKind` and `clientState` values with their setters.
- `web/src/app/helpers.js` — pure constants, formatting, page/step normalisation and vocabulary helpers. No DOM and no session state.
- `web/src/app/shell.js` — workspace navigation, focus exclusion, status, log, workspace shell construction and the shared control enable/disable switch.
- `web/src/app/commands.js` — `sendParam` debouncing and `sendAction` error handling; the only place a control change becomes a protocol command.
- `web/src/app/connection.js` — host selector use, connect/disconnect/reconnect, polling timer, link-loss rendering, acknowledge/hello handling and lane-chunk routing.
- `web/src/app/transport-bar.js` — Play, Stop, Tempo, metronome level, variation, Master Volume and Panic.
- `web/src/app/perform.js` — macros, generative controls and the note keyboard.
- `web/src/app/sequencer.js` — lane selection, harmonic/texture/percussion grids and inspectors, rhythm controls and lane requests.
- `web/src/app/sound.js` — Harmonic, Texture and Percussion voice editors.
- `web/src/app/fx.js` — delay, reverb and the modulation matrix.
- `web/src/app/scenes.js` — factory browser, user slots, volatile save/recall, archive transfer and the Perform scene picker.
- `web/src/app/diagnostics.js` — summary rows, advanced diagnostic groups and maintenance controls.

Verification:

- `npm test`: 136 tests, 136 pass, 0 fail (unchanged suite, no test edits).
- `npm run build`: one self-contained `web/dist/index.html` (390 KiB), one inline script, no external references.
- happy-dom smoke on the artifact: `window.DriftCore` and `window.DriftControls` present, six workspace nav buttons, status text `Disconnected`, no console errors.

Judgement calls:

- Session state is exported as live ES-module bindings with explicit setters rather than threading a context argument through every function. This keeps the move mechanical, makes dependencies explicit and leaves no module cycles; an import-cycle check covers the application tree.
- `commands.js` was added so workspaces can send commands without importing the connection module, which keeps the connection module free to import every workspace for state rendering and lane routing.
- The Perform scene picker lives in `scenes.js` because it is a Scene operation; this avoids a `scenes` ↔ `perform` import cycle while keeping the picker in the Perform workspace.
- `setControls` stays in the shell; each workspace registers its own controls with `registerControlPart`, and the entry point registers the final `updateOsc2CoarseState` + `rebuildSelectedEditors` pass. The resulting enabled/disabled state is unchanged.
- `renderState` is now composed in the entry point from per-workspace renderers. The only order-sensitive part, the lane refresh after a variation change, keeps its original position.
- No knob/fader behaviour was found in the old application code to consolidate.
