# Responsive and accessible instrument polish

Date: 2026-11-20. Durable decisions from ticket 13 of the DRIFT UI
redesign (spec: [../spec.md](../spec.md)), recorded with the ticket 13
commit "Add responsive and accessible instrument polish" (see `git log`
for the hash; this page ships in that same commit).
Production remains a dependency-free single HTML document
(`web/index.html`), no build step, English UI, no
firmware/protocol/schema/opcode/parameter-id or range changes; the
literal DriftCore block is untouched.

## Wide editing range and predictable tracks

- `main` widened from 1180 px to **1520 px**, inside the agreed
  1440–1600 px editing range. At `min-width: 1128px` each `.workspace`
  becomes a two-column CSS Grid (`repeat(2, minmax(0, 1fr))`, `16px`
  row / `24px` column gap, `align-items: start`), so primary content
  fills the wide display instead of one narrow column. Below 1128 px
  (1024, 768, 390) every workspace is a single content column.
- The shell builder stamps `workspace-wide` on the four controls that
  must span both tracks: the Harmonic keyboard (`notePads` control) and
  the three step-grid controls (`harmonicGridControl`,
  `textureLaneControl`, `percussionLanesControl`). Their
  `grid-column: 1 / -1` keeps step grids and the playing surface wide,
  and keeps every Step Inspector below its grid even on desktop.
- Parameter rows (`.inline`) are no longer arbitrary `flex-wrap` rows.
  They are CSS Grid tracks:
  `repeat(auto-fill, minmax(148px, min(280px, max-content)))` (132/240
  caps at ≤768 px). The `min()` cap on `max-content` is the load-bearing
  part: a long factory-scene `<option>` no longer grows a track past the
  viewport, which was the only real page-level overflow found at 390 px
  (18 px from `#performScenePick`). `.inline > * { min-width: 0 }` and
  `select { min-width: 0; max-width: 100% }` make form fields shrinkable
  grid items. `#variationButtons` keeps its own four fixed tracks.
- An 8 px spacing scale (`--space-1: 8px`, `--space-2: 16px`,
  `--space-3: 24px`) drives the main paddings, gaps and control margins;
  body type is 14 px / 1.5 with the existing h1/h2/h3/h4 hierarchy
  unchanged.

## Sticky transport that does not obstruct

- The transport bar keeps hints and `.ctl-name` labels hidden inside
  itself (`.transport-bar .hint`, `.transport-bar .ctl-name`) — its
  gesture help duplicates Perform's macro hint and its controls are
  named by their heads, so the sticky bar carries controls only.
- `max-width: 1127px` re-grids the bar into a compact prioritized
  layout: Play/Stop + Panic on row 1, Tempo full-width on row 2,
  Metronome level (col 1) beside the Master volume column (col 2,
  spanning rows 3–4 while the fader is still vertical), Pattern
  variation full-width on row 4.
- `max-width: 768px` goes further: the Master fader becomes horizontal
  with its value pill beside the track, and the variation control
  places its A/B/C/D buttons (`auto` track) before the disclosure
  summary (`minmax(0, 1fr)`, wrapping to two lines). At
  `max-width: 430px` the second column is pinned to `minmax(204px,
  auto)`; larger values wrap Play/Stop and inflate the bar.
- Measured painted heights (CDP `getBoundingClientRect`): ~204 px at
  1600, ~314 px at 1024, ~300 px at 768/390 (down from ~450 px at 390
  before this ticket). `html { scroll-padding-top: 96px }` keeps focused
  content clear of the sticky bar.

## Horizontal faders without changed semantics

- Fader geometry moved from inline `style.top`/`style.height` writes to
  CSS custom properties: `render()` sets `--ctl-pos` on the root and the
  neutral mark sets `--ctl-neutral`; the stylesheet derives
  `top/height` (vertical) or `left/width` (≤768 px horizontal) from
  them. Knob rotation stays inline.
- Faders set `aria-orientation` from `matchMedia("(max-width: 768px)")`
  (guarded, listener-attached), so the accessibility tree matches the
  painted orientation. Values, drag deltas, arrows, exact entry and the
  wire mapping are unchanged — verified by a test that drags and
  exact-enters the Master fader on a narrow viewport page.

## Fixed control-class/selector mismatch (pre-existing defect)

- `DriftControls` roots get `ctl-knob` / `ctl-fader` classes, but the
  stylesheet selected `.ctl.knob` / `.ctl.fader`, so **every knob dial
  and fader track rendered at zero height** since the controls landed.
  Screenshot review caught it; selectors are now `.ctl.ctl-knob` /
  `.ctl.ctl-fader` and a regression test asserts the geometry rules
  match the classes. Faders also gained a visible `.ctl-name` label
  (like knobs), so FX sends, layer levels and voice level/pan read
  their names instead of being anonymous pills.

## Accessibility contract

- Hit areas: base buttons `min-height: 40px`, navigation and lane
  buttons 44 px, step buttons 44 px, disclosure summaries 40 px, and
  `.ctl-size-compact .ctl-surface::after { inset: -6px }` extends the
  compact-knob hit area to ~52 px.
- Focus: `:focus-visible` outlines on buttons, selects, inputs,
  summaries and `.ctl-surface`; the nav `aria-current` state also gains
  an inset outline as a non-colour cue. `prefers-reduced-motion:
  reduce` gates all animation/transition durations and scroll
  behaviour.
- Non-colour states: queued variations keep the dashed border, active
  keeps the outline, disabled keeps opacity + `not-allowed`, and the
  shaped-macro state (`.is-non-neutral .ctl-value`) adds a dotted
  underline beside its colour.
- Audits: every workspace exposes exactly one `h2` matching its nav
  button; tab order is header → nav → transport → workspace (DOM order
  equals visual order); hidden workspaces are `inert`; every visible
  interactive element in every workspace has an accessible name
  (implicit/explicit labels or `aria-label`) and every `[role=slider]`
  exposes `aria-label`, `valuemin`, `valuemax`, `valuenow` and
  `valuetext`.

## Responsive and visual verification

- Automated (mock-transport page seam, 9 new tests in
  `tests/web/page.test.mjs`): stylesheet range/scale/track assertions,
  breakpoint coverage (1128/768/430), wide-span DOM classes, fader
  adaptation with value/keyboard/pointer semantics intact on a
  narrow-viewport page, hit-area and focus-visible declarations,
  tab order and unfocusable hidden workspaces, accessible-name and
  slider-metadata audits, non-colour state cues, and a contract audit
  (no `performMasterVolume`/`rhythmLane`/`texStepLane`/`percStepLane`,
  one Master and one Tempo, eight lanes in one selector, full
  capability inventory per workspace).
- Screenshot review (no pixel goldens): 20 reviewed captures under
  [screenshots/final/](../screenshots/final/) cover Perform, all three
  Sequencer inspector types, Sound, FX & Mod, Scenes and Diagnostics at
  1600 px and 390 px, plus 1024/768 px references. Captures were taken
  with `shot.mjs`, a test-only CDP helper (system Chrome headless with
  `Emulation.setDeviceMetricsOverride`, because `--window-size` clamps
  at ~500 CSS px on Windows); it also reports
  `documentElement.scrollWidth - clientWidth` per shot, which measured
  **0 at 1600/1024/768/390 for every workspace** (the only
  intentional overflow is the step grid's own `overflow-x: auto`).
  Note for future probes: `getBoundingClientRect` reports stale boxes
  for closed `<details>` content (`content-visibility` skips paint but
  keeps boxes); use `checkVisibility()` before flagging such elements.

## Known gaps

- The transport bar's variation control still carries its collapsed
  "Advanced variation setup" disclosure (capability must stay
  reachable), which sets the compact bar's ~300 px floor on phones.
- No automated layout engine runs in the happy-DOM seam; responsive
  overflow verification is the CDP screenshot probe plus CSS source
  assertions, not a CI assertion.
