# Texture Step Inspector

Date: 2026-11-20. Durable decisions from ticket 08 of the DRIFT UI
redesign (spec: [../spec.md](../spec.md)), recorded with the ticket 08
commit "Add shared Texture step inspector" (see `git log` for the hash;
this page ships in that same commit). Production remains a
dependency-free single HTML document (`web/index.html`), no build step,
English UI, no firmware/protocol/schema/opcode/parameter-id/range or
step-chunk changes; the literal DriftCore block is untouched.

## One shared inspector for T1 and T2

- The former independent Texture step editor was **moved, not cloned**:
  the same `#textureStepControl` block became the shared "Texture step
  inspector", following the Harmonic inspector pattern (step select,
  flags, values, Clear step). Its duplicate Lane select
  (`#texStepLane`, the ticket 07 alias) was deliberately removed — the
  same UI-state-dedup pattern as the Rhythm selector and the Master
  volume duplicate. The Step select (`#texStepIndex`) is retained, as
  the Harmonic inspector keeps its own step select; it drives the
  unified per-lane selected step (`laneSelectedSteps`), never a second
  lane selection. The inspector label reads `T1 / step N` / `T2 / step N`
  (unified `LANE_DEFS` names), and switching lanes is protocol silent.
- Which wire lane an edit targets is decided solely by the selected
  slot: `setTextureSteps(LANE_DEFS[slot].lane, index, [step])`. The
  `textureLanes` store, `normalizeTextureStep`, per-step
  `SET_TEXTURE_STEPS` writes, 16-step `GET_TEXTURE_LANE` request
  chunks, `GET/SET` semantics and Clear lane dispatch are unchanged.

## Flags, values and compact controls

- Gate, Burst, Filter and S&H stay binary toggles (existing ids), and
  their `TEXTURE_STEP` wire bits are unchanged. Velocity (1–127),
  Cutoff, Resonance, Burst and Hold (0–127) are now **compact Knob**
  widgets from the shared DriftControls system (drag, fine drag,
  arrows, Home/End, wheel gating, exact numeric entry validated against
  the existing range, double-click reset to the documented default).
- **Flag-dependent values are dimmed, never hidden or disabled.** A
  value knob whose flag is off carries the `ctl-inactive` class
  (opacity only; pointer, wheel, keyboard and exact entry remain
  operable), so the stored step model is untouched and no value is
  destructively hidden. Cutoff/Resonance follow the Filter flag, Burst
  the Burst flag, Hold the S&H flag; Velocity is always active.
- **Value edits are stored immediately and coalesced on the wire.**
  Knob drags mutate `textureLanes` on every input event, but the
  `SET_TEXTURE_STEPS` write is debounced 100 ms per lane:index key
  (same coalescing pattern the param knobs use via `sendParam`), so a
  drag sends one final step write instead of one per pointer tick.
  Flag toggles, step selection and Clear step keep their immediate
  single-write behaviour.
- `DriftControls` gained `setValueRebind`: identical to
  `setValueExternal` except it ignores the focused-session guard while
  still respecting dragging and open exact entry. Rationale: a step or
  lane switch is a deliberate context switch, not a poll — without
  rebind, a focused knob would keep showing the previous step's value.
  Ordinary STATE rendering never touches these knobs; only lane-chunk
  arrivals and selection switches rebind.

## Clear semantics

- Clear step keeps its existing semantics: it zeroes the step's flags
  and keeps the stored values (the wire write shows `flags=0` with the
  previous velocity/cutoff/resonance/burst/hold), resets the inspector
  flags, and touches no other step or the other Texture lane. It stays
  in its own row inside the inspector, separate from routine edits.
- Clear lane remains the common shell's arm-then-confirm action and
  dispatches `clearTextureLane(lane)` for the selected Texture lane
  only (ticket 07 behaviour, unchanged).

## Tests

- Three new full-page tests at the mock-transport seam cover: the
  removed duplicate lane selector, unified selection and retained
  per-lane steps for T1/T2, protocol-silent switching, Rhythm binding,
  step-select page reveal for 64-step patterns; every flag and every
  value through the compact knobs (aria ranges, dim-but-operable,
  exact-entry range rejection, exact six-byte wire encodings including
  all four flags together and the grid's GBFH summary); and Clear step
  clearing only the selected step/lane while keeping stored values. The
  previous combined "Texture and Percussion editors" test was split —
  its Percussion half remains for ticket 09, its Texture half is
  superseded by the new tests. Core tests and the host suite are
  unchanged and green.
