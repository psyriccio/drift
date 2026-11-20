# Diagnostics maintenance workspace

Date: 2026-11-20. Durable decisions from ticket 12 of the DRIFT UI
redesign (spec: [../spec.md](../spec.md)), recorded with the ticket 12
commit "Add Diagnostics maintenance workspace" (see `git log` for the
hash; this page ships in that same commit).
Production remains a dependency-free single HTML document
(`web/index.html`), no build step, English UI, no
firmware/protocol/schema/opcode/parameter-id or range changes; the
literal DriftCore block is untouched.

## Maintenance-first composition

- The Diagnostics workspace opens with a **summary control**
  (`diagSummaryControl`) rendered from the live STATE before any deep
  detail: Health, CPU / render timing (`x.x% · avg N us · max N us`),
  Fault counters (total of underruns, queue overflows, deadline misses,
  dropped events, control drops and control overflows), Audio
  (transport state, master peak, saturated samples) and Memory (heap
  free and largest block via `Core.formatBytes`).
- `renderDiagnosticsSummary` is a DOM-layer function; DriftCore keeps
  exposing the raw state and `diagnosticGroups` unchanged, so the
  literal extraction contract is untouched.
- Health derives as: any fault counter nonzero → **Faults detected**
  (fault); else saturated samples → **Output clipping** (warn); else
  **Healthy** (ok).

## Non-colour severity cues

- Every summary row carries a `data-key` and, when it has a state, a
  `data-state` of `ok` / `warn` / `fault` plus a visible glyph cue that
  is not colour-only: **✓ ok, ▲ warn, ✕ fault** (rendered as an
  `aria-hidden` `.diag-cue` span between label and value, so the value
  stays the last span and the existing `.diag-row` styling holds).
- Zero vs nonzero faults is readable as text first: `0` with ✓ against
  `9 faults` with ✕; the advanced fault rows likewise gain ✕ only when
  nonzero. Colour remains a supplement (`[data-state]` selectors), never
  the only signal.
- Log lines gained the same severity cues: success lines are prefixed
  ✓, failures ✕, warnings ▲ (`data-kind` records the machine-readable
  severity). Message text, the 80-line bound and the scroll-to-bottom
  behaviour are unchanged; the log also declares `role="log"` alongside
  the existing `aria-live="polite"`.

## Advanced disclosure and maintenance home

- The complete value detail (all eleven `diagnosticGroups`: Harmonic,
  Transport, Sequencer, Texture, Percussion, Delay, Reverb, Master,
  Audio clock, Memory and tasks, Fault counters) moved inside
  `<details id="diagAdvanced">` ("Advanced diagnostics"), collapsed by
  default, so the deep detail no longer dominates the workspace and no
  workspace reserves width for it.
- Diagnostic Tone, Refresh State and the log share one **Maintenance
  home**: `diagMaintenance` (tone toggle + Refresh state) and
  `diagLogControl` (Activity log) live between the summary and the
  advanced disclosure. Tone keeps `SET_PARAM TONE_ENABLE` 0/1 semantics
  and stays STATE-authoritative; Refresh state keeps sending plain
  `GET_STATE`. Neither sends anything on workspace entry or exit.
- The shell moves `diagSummaryControl`, `diagMaintenance`,
  `diagLogControl` and `diagAdvanced` in that order; `tone`,
  `requestState`, `log` and `diag` keep their ids, listeners and wire
  behaviour (the ticket-01 "move once" contract), and the Bluetooth
  notification-rate hint stays reachable in the workspace.
- Serial polling (250 ms), the Bluetooth 5-per-second notification
  limit, STATE chunk reassembly and the STATE render path are untouched;
  viewing or leaving Diagnostics never sends transport or maintenance
  commands and never stops playback.

## Tests

- Four new full-page tests at the mock-transport seam cover: summary
  rendering for a representative normal STATE (Healthy/✓/ok, timing,
  0 faults, Playing · peak, heap) and a fault STATE (Faults detected/✕,
  9 faults, 33 saturated with the ▲ warn cue), plus the summary ordering
  ahead of the advanced detail; the advanced disclosure listing every
  complete group with representative values and the ✕ cue appearing
  only on nonzero fault counters; Diagnostic Tone round-trip
  (`TONE_ENABLE` 1/0 and STATE-driven checked state), Refresh state
  (`GET_STATE`), log severity cues and the exact 80-line bound, all
  located in Diagnostics and absent from Perform; and navigation around
  Diagnostics staying protocol silent with playback active and no
  maintenance commands. Core tests and the host suite are unchanged and
  green (112 web tests, 25 host tests).
