# FX & Modulation workspace

Date: 2026-11-20. Durable decisions from ticket 10 of the DRIFT UI
redesign (spec: [../spec.md](../spec.md)), recorded with the ticket 10
commit "Add FX and modulation workspace" (see `git log` for the
hash; this page ships in that same commit). Production remains a
dependency-free single HTML document (`web/index.html`), no build step,
English UI, no firmware/protocol/schema/opcode/parameter-id or range
changes; the literal DriftCore block is untouched.

## Processor panels

- Delay and Reverb are **distinct processor panels** (`.control.fx-panel`,
  `#fx-delay` / `#fx-reverb`), each keeping its existing
  `<output>` activity semantics verbatim: Delay reports
  `ping|multi, N ms` or `idle`, Reverb reports `N%, M% fb` or `idle`,
  driven by the same flags/sends/feedback STATE fields as before.
- Inside each panel, controls are grouped with the shared `.sound-group`
  pattern: **Sends** (three layer-send faders), the processor's core
  group (Delay "Time & repeats" with Time, Feedback, Damping, Wet mix
  plus the discrete Taps and Mode selects; Reverb "Space" with Size,
  Damping, Wet mix), and a separate **Movement** group (Mod depth +
  Mod rate). Taps (1-4) and Mode (Ping-pong / Multi-tap) stay selects —
  discrete values are not knobified.
- All conversions are the old UI's, moved verbatim into the widget
  specs: layer sends, damping, wet mixes and Reverb size use
  `texturePercentQ15` / direct 0-100; **Delay feedback keeps its own
  percent-to-30000 scale**; Delay Time is direct milliseconds. Displayed
  percents keep the existing `Math.round(q15/32767*100)` (STATE 10000
  renders 31%, not a truncated 30% — one new-test expectation was
  corrected to match preserved behaviour).
- Texture/Percussion send mirroring stays **device-side**: the Sound
  workspace `texFxSend` fader and the Delay "Texture send" fader render
  their own STATE fields (`textureFxSend`, `delayTextureSend`) which the
  device keeps in sync; the UI adds no second write path.

## Modulation matrix and sources

- Eight routes are scannable `.mod-route` rows: Source select (Off plus
  20 sources), Destination select (Off plus 14), signed **Amount as a
  compact bipolar Knob** (−100..+100, neutral mark and reset at 0,
  `+`/`−`/explicit `0%` formatting) and the Bipolar toggle. Amount keeps
  the signed Q15 conversion `round(percent/100*32767)` on
  `MOD_SLOT_AMOUNT`. The amount knob uses `dragSpanPixels: 600` — a
  deliberate precision drag (~10% per 30 px) for dense signed rows,
  where macros use the 150 px default.
- Sources live in four **collapsed-by-default `<details>` groups**
  (LFOs, Random walks, Sample & hold, MIDI CC) holding every existing
  rate, shape, phase, seed and controller number field with unchanged
  ranges and listeners. Live source levels are read-only
  `<output class="mod-live-value">` elements — no `driftControl` API, no
  editing session, click-inert. Route activity is summarized in
  `#modActivity` (`N routes` / `idle`); STATE renders route amounts
  through the amount knobs themselves (the old per-route text output is
  gone — the knob's value text is the display).

## Shared control semantics settled by this ticket

- **An accepted exact-entry commit always sends**, even when the
  entered value equals the current one (`applyValue(..., force)`).
  This matches the established mock-transport seam, where dispatched
  `change` events always fired the old listeners, and makes an explicit
  commit a protocol-visible "assert this value" gesture. Invalid,
  out-of-range or step-misaligned input still sends nothing.
- **Closing exact entry ends the editing session**: Enter or Escape
  refocuses the value *button*, not the knob surface. A committed
  control therefore renders the next polled STATE immediately, while an
  explicitly focused knob surface (or an open entry, or a drag) still
  keeps its session value. Blur-close moves no focus at all, so a real
  browser click elsewhere is never focus-stolen.

## Tests

- Seven new full-page tests at the mock-transport seam cover: distinct
  panels with fader sends, labels, Q15 rendering, Sound-workspace send
  mirroring and percent conversions on the wire; the complete Delay
  processor (knob/select identity, aria ranges, Movement grouping,
  every param's wire value); the complete Reverb processor plus
  size/feedback and mode/time status semantics; the eight-route matrix
  (signed amounts, zero marking, source/dest/bipolar writes, STATE
  rendering, active-route counting); every source setting inside the
  collapsible groups; read-only live values; and FX STATE respecting
  focused, dragging and exact-entry sessions. Core tests and the host
  suite are unchanged and green (101 web tests, 25 host tests).
