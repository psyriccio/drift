# Percussion Step Inspector

Date: 2026-11-20. Durable decisions from ticket 09 of the DRIFT UI
redesign (spec: [../spec.md](../spec.md)), recorded with the ticket 09
commit "Add shared Percussion step inspector" (see `git log` for the
hash; this page ships in that same commit). Production remains a
dependency-free single HTML document (`web/index.html`), no build step,
English UI, no firmware/protocol/schema/opcode/parameter-id/range or
step-chunk changes; the literal DriftCore block is untouched.

## One shared inspector for P1-P4

- The former independent Percussion step editor was **moved, not
  cloned**: the same `#percussionStepControl` block became the shared
  "Percussion step inspector", following the Harmonic and Texture
  inspector patterns (step select, flags, values, Clear step). Its
  duplicate Lane select (`#percStepLane`, the ticket 07 alias) was
  deliberately removed — the same UI-state-dedup pattern as the Rhythm
  selector (07), the Texture lane selector (08) and the Master volume
  duplicate (02). With it gone, all eight lanes share exactly one
  selection model and no legacy parallel lane selector remains anywhere.
  The Step select (`#percStepIndex`) is retained and drives the unified
  per-lane selected step (`laneSelectedSteps`), never a lane selection.
  The inspector label reads `P1 / step N` ... `P4 / step N` (unified
  `LANE_DEFS` names), replacing the old `Lane N` naming so every
  inspector uses the same lane vocabulary, and switching lanes is
  protocol silent.
- Which wire lane an edit targets is decided solely by the selected
  slot: `setPercussionSteps(LANE_DEFS[slot].lane, index, [step])` —
  slots 3-6 map to percussion wire lanes 0-3. The `percussionLanes`
  store, `normalizePercussionStep`, per-step `SET_PERCUSSION_STEPS`
  writes, 16-step `GET_PERCUSSION_LANE` request chunks, `GET/SET`
  semantics and Clear lane dispatch (ticket 07's arm-then-confirm common
  shell) are unchanged.

## Flags, values and compact controls

- Gate and Accent stay binary toggles with unchanged one-shot semantics:
  they are step flags fired by the scheduler during playback, and
  toggling them never emits a `PERCUSSION_NOTE_ON`. They are **not
  confused with Audition**: the selected-voice Audition action
  (`#percAudition`, ticket 05) stays in the Sound workspace's Percussion
  subview, the inspector carries no audition naming or action, and the
  inspector hint points performers who want to hear the selected voice
  to Audition in Sound.
- Velocity (1-127, default 100) and Tune offset, Decay scale, Tone
  offset and Dirt offset (0-127, default 64 — the existing centre
  values) are now **compact Knob** widgets from the shared DriftControls
  system: drag, fine drag, arrows, Home/End, wheel gating, exact numeric
  entry validated against the existing range, double-click reset to the
  documented default. The outgoing `encodePercussionStep` byte order
  (flags, velocity, tune, decay, tone, dirt) and clamps are unchanged.
- Percussion values are never flag-gated, so unlike the Texture
  inspector no value is dimmed; every knob is always active.
- **Value edits are stored immediately and coalesced on the wire** with
  the same deliberate pattern the Texture inspector (ticket 08)
  established: knob drags mutate `percussionLanes` on every input
  event, but the `SET_PERCUSSION_STEPS` write is debounced 100 ms per
  lane:index key, so a drag sends one final step write. Gate/Accent
  toggles, step selection and Clear step keep their immediate
  single-write behaviour. Rebinding uses `DriftControls.setValueRebind`
  on lane/step switches and lane-chunk arrivals; ordinary STATE
  rendering never touches these knobs.

## Clear semantics

- Clear step keeps its existing semantics: it zeroes the step's flags
  and keeps the stored values (the wire write shows `flags=0` with the
  previous velocity and offsets), resets the inspector flags, and touches
  no other step and no other Percussion lane. It stays in its own row
  inside the inspector, separate from routine edits.
- Clear lane remains the common shell's arm-then-confirm action and
  dispatches `clearPercussionLane(lane)` for the selected Percussion
  lane only (ticket 07 behaviour, unchanged); it lives in the lane
  shell, not in the inspector.

## Tests

- Three new full-page tests at the mock-transport seam cover: the
  removed duplicate lane selector, unified P1-P4 selection with
  protocol-silent switching, retained per-lane steps, Rhythm binding,
  every lane's wire identity, and step-select page reveal for 64-step
  patterns; every flag and value through the compact knobs (aria
  ranges, exact six-byte wire encodings including Gate and Accent
  together and all five values, exact-entry range rejection, grid GA
  summary) plus Gate/Accent never emitting note-ons and Audition
  remaining in Sound; and Clear step clearing only the selected
  step/lane while keeping stored values, with the destructive lane
  clear staying in the common shell. The Sound voice-switching test was
  updated to select its lane through the unified selector instead of the
  removed alias. Core tests and the host suite are unchanged and green.
