# Unified Sequencer shell and Harmonic lanes

Date: 2026-11-20. Durable decisions from ticket 07 of the DRIFT UI
redesign (spec: [../spec.md](../spec.md)). Production remains a
dependency-free single HTML document (`web/index.html`), no build step,
English UI, no firmware/protocol/schema/opcode/parameter-id/range or
step-chunk changes; the literal DriftCore block is untouched.

## One selected-lane state

- The eight lanes are modelled as `LANE_DEFS`, slot-ordered exactly as
  the engine sees them: H1 (harmonic lane 0), T1/T2 (texture lanes 0/1
  = slots 1/2), P1-P4 (percussion lanes 0-3 = slots 3-6), H2 (harmonic
  lane 7). The single `selectedLane` (a slot number 0-7) drives the
  lane selector, the common lane shell, the step grid, the step
  inspector and the Rhythm editor; there is no second lane selection
  anywhere. The previous independent Rhythm `<select id="rhythmLane">`
  was deliberately removed (same UI-state-dedup pattern as the Master
  volume duplicate in ticket 02) — Rhythm wire ops now always address
  `Core.laneParam(selectedLane, field)`.
- `#laneSelector` renders one button per slot with the stable engine
  names (H1, T1, T2, P1, P2, P3, P4, H2) and a per-lane summary
  `"<active|on|off> · <step+1>/<length>"`, where "active" means enabled
  while transport is playing. Selection is local UI state: clicking a
  lane sends no frame, never touches transport or the active A/B/C/D
  variation, and cannot recall anything.
- Hidden editors are `hidden` **and** `inert`, so unselected lanes are
  unreachable by keyboard, focus and pointer (same guarantee the
  workspace shell gives hidden workspaces).
- The selected step is retained independently per lane
  (`laneSelectedSteps[8]`), and the 16-step page view is retained per
  lane too (`lanePages[8]`). Switching lanes rebinding the shell and
  editors from cached STATE without sending commands.

## Common lane shell

- One shell control (Enabled, Length, Division, Direction, position
  output, Clear lane) serves all eight lanes; it dispatches through the
  engine's existing wire operations: `setLaneSetting(slot,…)` for H1/H2
  (slots 0/7), `setTextureLaneSetting(lane,…)` for T1/T2,
  `setPercussionLaneSetting(lane,…)` for P1-P4. The per-lane
  Enabled/Length/Division/Direction/Clear controls of the old H2,
  Texture 1/2 and Percussion lane cards were deliberately removed in
  favour of this single shell.
- Lane lengths are cached per slot from STATE (`laneLengthCache`);
  grid rebuilds compare the selected lane's cached length, preserving
  the old change-detection behaviour without per-lane length inputs.
- **Clear lane is destructive and deliberate.** It sits in its own
  row separated from routine edits, and uses arm-then-confirm: the
  first press turns the button into "Confirm clear lane" (armed
  outline, 4 s timeout), the second press clears. Switching lanes or
  letting the timer expire disarms. Clear dispatches to
  `clearLane(slot)` / `clearTextureLane(lane)` / `clearPercussionLane(lane)`.

## Shared Harmonic grid and inspector

- H1 and H2 share one Harmonic step grid (`#laneSteps`) and one chord
  inspector (step select, octave, velocity, 12 note pads, Clear step,
  Audition step). Which wire lane an edit targets is decided solely by
  the selected slot: `setLaneSteps(LANE_DEFS[slot].lane, index, [step])`
  — H1 sends wire lane 0, H2 wire lane 7 (`LANE_HARMONIC_SECOND`).
  The second full Harmonic editor (the `lane2*` controls) was
  deliberately removed; the underlying `laneSteps`/`lane2Steps` data
  stores, `normalizeStep` sorting/dedup/4-note cap, rest semantics,
  per-step `SET_LANE_STEPS` writes and 16-step `GET_LANE` request
  chunks are unchanged.
- Audition plays the chord at the step velocity and releases it after
  350 ms, exactly as before, now for whichever Harmonic lane is
  selected.

## Rhythm and Euclidean disclosure

- Probability, velocity variation, ratchets, swing, signed
  microtiming, seed and seed randomization stay as plain fields and
  always address the selected lane. Their values rebind from
  `lane*` STATE arrays on every lane switch (forced sync, respecting
  focused sessions otherwise).
- The Euclidean group (enable toggle, steps/pulses/rotate, Apply) moved
  into `<details id="rhythmEuclid">` progressive disclosure. Apply keeps
  its exact op sequence: EUCLID_ENABLED 1, EUCLID_MASK_LO, EUCLID_MASK_HI
  via the selected lane's params, and ticks the enable toggle on.

## Deliberate 16-step paging

- Grids longer than sixteen steps render one 16-step page at a time
  (`PAGE_STEPS = 16`): a pager (Prev/"Page N / M"/Next) appears for the
  Harmonic, Texture and Percussion grids, so a 64-step pattern never
  widens the page. Step selects still list every step, and selecting a
  step (from a grid button or a select) reveals the page containing it.
  A page shows at most sixteen buttons; the pager hides at length <= 16.

## Texture and Percussion during migration

- Texture and Percussion keep their existing engine-specific step
  editors (texStep*, percStep*), presented only for the selected lane.
  Their internal Lane selects (`texStepLane`, `percStepLane`) are
  retained as aliases that drive the same unified selection (and are
  re-synced by it), so no view can disagree; the four Percussion lane
  cards became grid-only cards, one visible at a time. Shared
  Texture/Percussion inspectors are ticket 08/09 work.

## Tests

- Ten new full-page tests at the mock-transport seam cover: all eight
  lane selections with summaries, protocol-silent switching and
  hidden/unfocusable editors; per-engine shell dispatch (H1 slot 0, H2
  slot 7, T1 texture params, P2 percussion params) and per-lane
  position rebinding; H1/H2 wire identity, chord sorting/dedup/cap,
  velocity, octave, audition on/off and rest/Clear step; retained
  steps per lane with untouched transport/variation; Rhythm binding
  with the selector removed; the Euclidean disclosure and mask wire
  values; 16-step paging for 64-step Harmonic/Texture/Percussion
  patterns; arm-then-confirm Clear lane per engine (including disarm
  on lane switch); variation-change reloads with no stale-lane edits;
  and Texture/Percussion editors following the unified selection.
  Existing tests that asserted the removed duplicate editors or the
  Rhythm selector were updated to the unified equivalents; core tests
  and the host suite are unchanged and green.
