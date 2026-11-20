# Documentation and hardware acceptance

Date: 2026-11-20. Durable decisions and verification evidence from ticket 14
of the DRIFT UI redesign (spec: [../spec.md](../spec.md)), recorded with the
ticket 14 commit "Add documentation and hardware acceptance" (this page ships
in that same commit). Production remains a dependency-free single HTML
document (`web/index.html`), no build step, English UI, no
firmware/protocol/schema/opcode/parameter-id or range changes; the literal
DriftCore block is untouched.

## Documentation

- `README.md` "Browser control" now documents the redesigned application
  rather than the retired single-page layout: the six workspaces (Perform,
  Sequencer, Sound, FX & Mod, Scenes, Diagnostics), the persistent shell
  (header connection controls; sticky transport bar with Play/Stop, Tempo,
  metronome level, A/B/C/D variation state, the single Master Volume fader
  with peak readout and Panic; compact sticky re-flow on narrow screens),
  per-workspace contents, and the relocated maintenance controls —
  Diagnostic Tone, Refresh State and the severity-aware log now live in
  Diagnostics, Master Volume has exactly one editor in the transport bar.
- The gesture reference documents only supported behaviour: vertical drag,
  Shift for fine adjustment, arrow/PageUp/PageDown/Home/End keyboard
  operation (Shift = fine step), click-value exact entry validated against
  the parameter's real range and step before any command, double-click reset
  to the declared per-parameter default/neutral, wheel accepted only while
  focused or engaged, pointer capture so touch drags adjust instead of
  scrolling, disabled controls rejecting all input, and live STATE updates
  never overwriting an in-progress edit.
- Stale layout claims were corrected (volatile Save/Recall is in Scenes, not
  "the Perform panel"). Firmware 0.25.0 / protocol 23, STATE schema 19,
  Scene schema 1.1 and every parameter-range statement are unchanged; no
  version bump anywhere.
- `RELEASE.md` gained a dated note in Automated gates: the UI redesign
  extended the browser suite beyond the historical 39/39 gate record to
  121/121 passing on 2026-11-20, with the open listening/soak gates
  explicitly unchanged. Its Documentation section now names the six-workspace
  browser UI.

## Verification evidence (2026-11-20)

- **Browser/core suite:** `node --test tests/web/*.test.mjs` — **121/121
  pass**, including the unchanged literal DriftCore VM extraction, protocol
  framing, STATE, Scene codecs, Factory operations and transfer recovery, plus
  the full-page UI suite (navigation, custom controls, all engine/inspector
  families, Scene workflows, diagnostics, responsive and accessibility).
- **Host regression:** `powershell -NoProfile -ExecutionPolicy Bypass -File
  tests\host\run.ps1` — **25/25 host tests pass**, zero failures, nothing
  unrelated to report; the script's trailing web run repeats the 121/121
  result.
- **Real-browser console smoke (not VM evidence):** system Chrome headless
  over CDP loaded the served `web/index.html`. Evidence:
  [../console-smoke-result.json](../console-smoke-result.json) (driver:
  [../console-smoke.mjs](../console-smoke.mjs), capture:
  [../screenshots/final/console-smoke-perform-1600.png](../screenshots/final/console-smoke-perform-1600.png)).
  0 console API errors/warnings, 0 runtime exceptions, 0 page-originated
  resource errors. The single browser log entry was a 404 for `favicon.ico`
  requested from the throwaway static server — a server artifact, not a page
  defect. Shell boot confirmed in the real DOM: 6 workspace nav buttons,
  only `workspace-perform` visible, transport bar populated with 6 control
  groups, 6 macro knobs built, horizontal overflow 0 at 1600 px.
- **Physical device, safe smoke only:** a DRIFT was detected on **COM7**
  (USB serial device). A read-only console smoke opened the port at 115200
  baud and sent `status`; the device answered with a complete live report —
  `transport: stopped bpm=72`, `underruns=0`, `deadline_misses=0`, Wide
  Harmony profile, all engine/FX/master sections present — with no audio,
  transport, note or parameter command sent and the live Scene untouched.

## Hardware gap (explicit, not claimed)

- Physical **Web Bluetooth** and **Web Serial browser** smokes (connect,
  STATE, Play/Stop, macro/Master edits, note play/release, each lane
  inspector type, Factory load, User save/load, disconnect/reconnect) remain
  **for the user**. Web Bluetooth pairing and the Web Serial port chooser
  require interactive user gestures, and the audio-continuity and
  responsiveness observations require a human listening to the instrument.
  The automated mock-transport suite covers the protocol-silent navigation
  and range-validation halves of those claims; the physical halves are not
  claimed here.
- Unrelated release-candidate gates in `RELEASE.md` — physical listening,
  subjective stereo/audio review and the long current-catalog soak — remain
  open and were not marked complete by this ticket.

## Closeout (2026-11-20, after `6a4dc08`)

- Superseding the gap above: the user performed the physical **Web Bluetooth**
  browser smoke on the real DRIFT after the GATT write-queue fix. Chrome no
  longer reported `GATT operation already in progress`, lane and STATE data
  loaded, and the user accepted the behaviour. The **Web Serial** browser smoke
  was still not performed; ticket 14 is closed by user decision with that one
  accepted residual risk recorded, not because the Serial smoke passed.
  Release-candidate listening, subjective audio and soak gates remain open.
  See [2026-11-20-final-closeout.md](2026-11-20-final-closeout.md).
