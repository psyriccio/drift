# Texture Sound editor

Date: 2026-11-20. Durable decisions from ticket 05 of the DRIFT UI
redesign (spec: [../spec.md](../spec.md)). Production remains a
dependency-free single HTML document (`web/index.html`), no build step,
English UI, no firmware/protocol/schema/parameter-id/range changes.

## Ticket 05 — Texture subview in Sound (this commit)

- **Subview structure.** The Sound workspace gained its second subview:
  one container `.control.sound-subview` with id `sound-texture`,
  holding five `.sound-group` sections in source/signal-path order —
  Source, Filter / routing, Dust, Slow AM, Output. The shell move map
  now moves the whole subview by a single anchor (`sound-texture`);
  the old texture sound anchors (`texLevel`, `texCutoff`,
  `texDustDensity`, `texBurstMs`, `textureActivity`, …) are gone from
  the static markup — the knob ids are recreated by `DriftControls`.
  `textureActivity` (idle/active/burst/gate) lives in the subview head.
- **Group membership.** Source = colour select (White/Pink/Brown),
  Decorrelation knob, and the Gate/Burst/Texture off actions, so live
  source manipulation sits with the source editor instead of competing
  with lane editing. Filter / routing = filter mode (LP/BP/HP) and
  Serial/Parallel routing selects plus Cutoff and Resonance knobs. Dust =
  Dust density, Dust level, Burst length. Slow AM = AM depth, AM rate.
  Output = Texture level, Width, FX send.
- **Control choices.** Knobs: Decorrelation, Cutoff (20–18000 Hz, sweep
  fraction `log900(hz/20)`, real-value keyboard/entry, step 10 kept from
  the old field), Resonance, Dust density, Dust level, Burst length
  (10–2000 ms), AM depth, AM rate (10–5000 millihz, `x.xxx Hz` text),
  Width (0–200%, neutral and reset at 100). Faders: Texture level and FX
  send (level/send relationships). Categorical selects kept unchanged:
  colour, filter mode, routing.
- **Wire conversions unchanged.** Percent parameters keep
  `texturePercentQ15`, Width keeps the `* 32767 / 200` mapping, Cutoff
  and AM rate and Burst length send their real units verbatim, and STATE
  rendering keeps every existing default and rounding (level 24576 →
  75%, width 16384 → 100%, cutoff 1200, resonance 12000 → 37%,
  decorrelation 24576 → 75%, AM rate 100). Burst length has no STATE
  field and keeps its authored value, exactly as before. Continuous
  sends moved from immediate `sendAction` to the standard debounced
  `sendParam` (keys `texLevel`, `texCutoff`, …) so knob drags do not
  flood the transport; the emitted operations are identical.
- **Actions preserved verbatim.** Gate keeps press/pointercapture/
  pointerup/pointercancel/pointerleave semantics sending
  `TEXTURE_GATE` 127/0 immediately, Burst click sends `TEXTURE_BURST`
  110, Texture off sends `TEXTURE_GATE` 0, and the gate button's active
  class still tracks `TEXTURE_FLAGS.GATE` from STATE.
- **Session protection.** STATE renders every knobified control
  through `setValueExternal`, so focused, dragging and exact-entry
  sessions are protected on all Texture controls (the old number inputs
  only protected the focused element).
- **Tests.** Seven new full-page tests cover the five groups and their
  members, categorical values/labels, decorrelation and resonance wire
  values, the cutoff log sweep plus step-aligned exact entry and
  rejections, dust/burst/AM units, min/max and step rejections, level
  drag + width neutral/reset wire mapping + FX send, immediate
  Gate/Burst/Texture off operations with all four activity states, and
  STATE protection. No lane or step data appears in Sound.
