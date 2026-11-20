# Perform completion

Date: 2026-11-20. Durable decisions from ticket 03 of the DRIFT UI
redesign (spec: [../spec.md](../spec.md)). Production remains a
dependency-free single HTML document (`web/index.html`), no build step,
English UI, no firmware/protocol/schema/parameter-id/range changes.

## Ticket 03 — complete Perform experience (this commit)

- **Variations.** The A/B/C/D buttons stay in the persistent transport
  bar (always reachable from Perform). Active and queued states are now
  programmatic, not just classes: `data-state="active|queued|idle"` and
  `aria-pressed` on each button, plus a `queued` class with a dashed
  border so the next-bar request is distinguishable without colour
  alone. Manual-vs-playing and next-bar semantics are unchanged
  (`VARIATION_SELECT` on click; `variationRequested` renders "at bar").
- **Progressive disclosure.** Mode/Switch chance/Seed/Randomize for
  probability variation moved into `<details id="variationAdvanced">`
  inside the variation control — same fields, same parameters, same
  bar-aligned switching. The long macro, variation, generative and
  scene explanations became one-line summaries with the full text
  preserved inside native `<details class="advanced">` disclosures;
  statuses (`variationStatus`, `generativeStatus`, master peak, scene
  operation status) stay visible outside disclosures.
- **Generative.** The compact control keeps an explicit `Regenerate`
  button (always outside the disclosure — regeneration is only ever
  user-initiated) and a summary output
  `"<Seed locked|Evolving> · seed N · generation N"`. Base seed,
  Randomize seed, Lock seed, note bounds, density, max change, phrase
  bars, fill, the global + per-lane lock checkboxes and the 12-degree
  mask all live in `<details id="generativeAdvanced">`, unchanged
  parameters. Fixed a latent UI bug while moving them: the global lock
  checkbox used `1 << GENERATIVE_LOCK_GLOBAL` (0x8000), which JavaScript
  masks to bit 0 and therefore aliased the H1 lane lock; the mask is now
  applied directly for bits >= 32, so the global lock really sends
  0x8000.
- **Harmonic playing area.** The old combined "Harmonic" control is
  split: a "Harmonic keyboard" control (Mode, Octave, All notes off,
  the 12 note pads as `.note-pads.keyboard` — a 12-column wide grid —
  plus Velocity/Glide/Pitch Bend knobs) and a "Harmonic field" control
  (Quality, Voices, Root, Scale, Quantize, note range, user scale
  pads). Both live in Perform; a `root` anchor was added to the shell
  move map and `bend` was removed from the Sound list.
- **Expressive controls are knobs.** Velocity (1–127, local note-on
  velocity), Glide (0–5000 ms → `HARMONIC_GLIDE_MS`, debounce key
  `glide`) and Pitch Bend (-100..100, centre-marked bipolar knob,
  ±8192 wire mapping, 60 ms debounce) reuse `DriftControls.createKnob`
  with ids `velocity`/`glide`/`bend`. The old range inputs, their
  outputs (`velocityOut`, `glideOut`, `bendOut`) and the standalone
  Sound "Pitch bend" control were removed deliberately — no parallel
  control code. Bend has no automatic return; reset (double-click)
  restores the declared 0 centre.
- **All Notes Off vs Panic.** `allNotes` stays in the keyboard playing
  area; `panic` stays in the transport bar. Opcodes (`ALL_NOTES_OFF`,
  `PANIC`) and local held-note clearing are unchanged.
- **Scene audition.** Perform gained a compact "Scene audition" control
  (`performSceneSource` Factory/User, `performScenePick`,
  `performSceneLoad`, `performSceneStatus`). Selecting sends nothing;
  Load dispatches to the existing `loadFactoryScene`/`loadSceneSlot`
  (same ack-checked atomic paths, plus `requestState`/slot refresh) and
  reports only the last confirmed operation ("Slot 2 loaded",
  "<name> loaded", "… failed: …"). The UI never claims an authoritative
  device-side current-scene name; the picker's user-slot occupied marks
  come from the existing slot-mask protocol.
- **Tests.** Seven new full-page tests cover variation commands and
  active/queued status, the advanced variation disclosure, every
  advanced Generative field (including the corrected 0x8000 global
  lock), keyboard/note semantics (poly release, drone latch/retrigger,
  All Notes Off vs Panic), the three expressive knobs (ranges, wire
  mappings, no bend auto-return), scene audition (no recall on
  selection, factory + user loads, confirmed status) and transport /
  metronome operation from the persistent bar. The mock transport now
  auto-acks `SCENE_FACTORY_LOAD`/`SCENE_SLOT_LOAD` so load flows are
  exercisable at the seam.
