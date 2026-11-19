# Workspace shell and control primitives

Date: 2026-11-20. Durable decisions from tickets 01–02 of the DRIFT UI
redesign. Production remains a dependency-free single HTML document
(`web/index.html`), no build step, English UI text.

## Ticket 01 — workspace shell and full-page harness (commit 7c59a39)

- Six workspaces — Perform (default), Sequencer, Sound, FX & Mod, Scenes,
  Diagnostics — built by moving existing `.control` blocks once; nodes are
  never cloned or replaced for layout. Inactive workspaces are `hidden`
  and `inert`, so they are unreachable by keyboard and focus.
- A persistent transport bar (Play/Stop, Tempo, Metronome level,
  variations, Master, Panic) and a persistent connection header live
  outside the workspaces. Workspace navigation is protocol silent.
- The primary test seam is the full page in happy-dom with only the Web
  Bluetooth transport mocked (`tests/web/page.test.mjs`): drive visible
  controls, inject STATE frames, assert displays and outgoing frames at
  the transport boundary. The literal DriftCore VM extraction
  (`tests/web/core.test.mjs`) is untouched and remains the protocol and
  Scene regression seam. Test tooling is dev-only.

## Ticket 02 — shared knob/fader control system (this commit)

- `window.DriftControls` (inline `drift-controls` script, DOM-dependent,
  outside the frozen DriftCore block) provides `createKnob`/`createFader`
  with large/medium/compact presentations (`ctl-size-*` classes and CSS
  for both kinds).
- One interaction model for every control: vertical pointer drag as
  primary (Shift = fine, ~0.2x scale), pointer capture with clean
  pointercancel/lostpointercapture handling, arrows/PageUp/PageDown/
  Home/End keyboard (Shift = fine step), wheel only while focused or
  dragging (page scroll is never hijacked), value-button activation for
  exact numeric entry (Enter commits, Escape/blur cancels, range+step
  validated before any device command), double-click reset to the
  parameter's declared reset value, `aria-disabled` gating of all input,
  and `setValueExternal` that never overwrites focused, dragging or
  exact-entry sessions.
- Accessible metadata on every control: `role="slider"` with
  `aria-label`, `aria-valuemin/max/now`, `aria-valuetext` (formatted
  value) and a visible value button; `root.driftControl` is the public
  programmatic API (value, disabled, setDisabled, setValueExternal).
- Perform macros are six large knobs (ids `macroDensity`…
  `macroChaos`, 0–100%, wire mapping `Core.macroToWire`, debounce keys
  `macro0`…`macro5` unchanged). Neutral 50% is a dial tick
  (`.ctl-neutral-mark`); non-neutral state is a class
  (`is-non-neutral`) plus `macroStatus` summary text ("Neutral" /
  "N shaped").
- Master Volume is deduplicated through UI state: the Perform range
  (`performMasterVolume`) is removed and the former Master number editor
  is replaced by the single authoritative fader (`masterVolume`, medium
  size) in the persistent transport bar — same `PARAM.MASTER_VOLUME`,
  same `texturePercentQ15` mapping, debounce key `masterVolume`.
  `masterActivity` keeps the existing peak/saturation text as the
  visible peak indication (no new protocol field).
- Later tickets reuse these primitives; no other control was converted
  in this slice.
