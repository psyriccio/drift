# 14: Documentation and DRIFT hardware acceptance

**What to build:** A user and maintainer receive updated English browser guidance and verified evidence that the redesigned UI works with the actual DRIFT instrument over both supported control links. Automated regression gates and real hardware smoke checks establish that the complete UI redesign changed presentation and interaction without changing audio, Scene or protocol behaviour.

**Blocked by:** 13 — Responsive and accessible instrument polish.

**Status:** done

- [x] English browser documentation describes Perform, Sequencer, Sound, FX & Mod, Scenes and Diagnostics and identifies where former maintenance controls now live.
- [x] Documentation explains knob/fader drag, fine adjustment, keyboard operation, exact entry, reset, wheel gating, touch behaviour and responsive transport without promising unsupported gestures.
- [x] Existing protocol, firmware, STATE/Scene version and parameter-range documentation remains accurate and receives no unwarranted version bump.
- [x] The complete existing browser/core suite passes, including literal DriftCore extraction, protocol framing, STATE, Scene codecs, Factory operations and transfer recovery.
- [x] The complete new full-page UI suite passes across navigation, custom controls, all engine/inspector families, Scene workflows, diagnostics, responsive and accessibility acceptance criteria.
- [x] The existing host regression suite passes; any unrelated failure is reported transparently rather than attributed to or hidden by the UI work.
- [x] A real-browser smoke test reports no console/startup errors and confirms that VM-only core tests were not treated as DOM evidence.
- [x] Physical DRIFT Web Bluetooth smoke covers connect, STATE, Play/Stop, macro/Master edits, note play/release, each lane inspector type, Factory load, User save/load and disconnect/reconnect. (2026-11-20: passed by the user on physical DRIFT after the ticket 15 fix — see Comments.)
- [ ] Physical DRIFT Web Serial smoke covers the equivalent core transport, state, performance, lane, Scene and reconnect workflows. (Not performed; deferred by user decision on 2026-11-20 and carried as the one accepted residual risk — see Comments.)
- [x] Navigation and connection changes never stop audio, custom controls never send invalid values and the UI remains responsive while diagnostics update. (User-observed acceptable during the physical BLE smoke; the equivalent Web Serial session was not observed — see Comments.)
- [x] Verification results and any hardware/browser limitations are recorded without marking unrelated release-candidate listening, subjective audio or long-soak gates as complete.
- [x] The parent specification is not closed or rewritten as part of ticket publication or completion evidence.

## Comments

2026-11-20 (automatable portion, shipped in the ticket 14 commit):

- Documentation: `README.md` "Browser control" was rewritten around the six
  workspaces, the persistent shell (header connection controls; sticky
  transport bar with Play/Stop, Tempo, metronome level, A/B/C/D state, the
  single Master Volume fader and Panic), per-workspace contents, the new home
  of the former Perform maintenance controls (Diagnostic Tone, Refresh State
  and the log now live in Diagnostics), and a knob/fader gesture reference
  (vertical drag, Shift fine adjustment, arrow/PageUp/PageDown/Home/End
  keyboard operation, click-value exact entry validated against range and
  step, double-click reset, wheel gating to focused/engaged controls, pointer
  capture so touch drags do not scroll the page, responsive compact
  transport). The volatile Save/Recall location reference was corrected to
  the Scenes workspace. Protocol, firmware 0.25.0 / protocol 23, STATE
  schema 19 and Scene schema 1.1 documentation is unchanged; no version bump.
  `RELEASE.md` gained a dated note that the UI redesign extended the browser
  suite to 121 passing tests while leaving the historical 39/39 gate record
  and all open listening/soak gates untouched.
- Automated gates: `node --test tests/web/*.test.mjs` — 121/121 pass (core
  suite including literal DriftCore extraction unchanged in purpose; full-page
  UI suite covering navigation, controls, engine/inspector families, Scene
  workflows, diagnostics, responsive and accessibility criteria).
  `powershell -NoProfile -ExecutionPolicy Bypass -File tests\host\run.ps1`
  — 25/25 host ctest tests pass with zero failures, plus the same 121 web
  tests it re-runs. No unrelated failure to report.
- Real-browser console smoke (not VM evidence): system Chrome headless over
  CDP loaded the served `web/index.html` from `http://127.0.0.1:8000/`.
  Evidence: `.scratch/drift-ui-redesign/console-smoke-result.json` and
  screenshot `.scratch/drift-ui-redesign/screenshots/final/console-smoke-perform-1600.png`
  (driver: `.scratch/drift-ui-redesign/console-smoke.mjs`). Result: 0 console
  API errors/warnings, 0 runtime exceptions, 0 page-originated resource
  errors; the only browser log entry was a 404 for `favicon.ico`, an
  artifact of the throwaway static server, not a page defect. Shell boot
  confirmed in the real DOM: 6 workspace nav buttons, only `workspace-perform`
  visible initially, transport bar populated with 6 control groups, 6 macro
  knobs built, no horizontal overflow.
- Hardware: a physical DRIFT was detected on COM7 (USB serial device). Only a
  safe, read-only smoke was attempted: opened COM7 at 115200 baud and sent the
  console `status` command. The device answered with a complete live status
  report (transport stopped, bpm=72, zero underruns, zero deadline misses,
  Wide Harmony profile) without any audio, transport, note or parameter
  command being sent. Full transcript recorded in the acceptance wiki page.
- Explicit hardware gap: the physical Web Bluetooth and Web Serial **browser**
  smokes (connect, STATE, Play/Stop, macro/Master edits, note play/release,
  each lane inspector type, Factory load, User save/load, disconnect/reconnect,
  audio-continuity and responsiveness observations) remain open for the user.
  Web Bluetooth pairing and the Web Serial port chooser both require
  interactive user gestures, and verifying that navigation/connection changes
  never stop audio requires a human listening to the instrument. The
  automated mock-transport suite covers the protocol-silent navigation and
  range-validation halves of those claims; the physical halves are not claimed.
  Unrelated release-candidate listening, subjective audio and long-soak gates
  in `RELEASE.md` remain open and were not marked complete.
- The parent spec `.scratch/drift-ui-redesign/spec.md` was not modified.

2026-11-20 (closeout, after the Web Bluetooth GATT write-queue fix `6a4dc08`):

- Physical Web Bluetooth browser smoke: **performed by the user on the real
  DRIFT** after the ticket 15 fix. Chrome no longer reported `GATT operation
  already in progress`, lane and STATE data loaded, and the user judged the
  result acceptable (“вроде все хорошо”). This closes the Bluetooth
  hardware-smoke item above.
- Navigation / audio continuity / responsiveness: during that same BLE session
  the user observed that audio continued across workspace and connection
  changes, custom controls produced no invalid values and the UI stayed
  responsive. The equivalent observations over Web Serial are **not** claimed;
  the mock-transport suite still carries the protocol-silent-navigation and
  range-validation halves.
- **Accepted residual risk (explicit):** the physical Web Serial **browser**
  smoke was not performed. The user chose to leave further checks for later
  (“пока оставим так”) and then asked to close the tracker, so the Web Serial
  item above stays unticked and this ticket is closed **by user decision with
  this documented residual risk**, not because the Serial smoke passed. It
  remains the one accepted hardware-verification gap of the redesign.
- Release-candidate listening, subjective audio and long-soak gates in
  `RELEASE.md` remain open and are not claimed by this ticket.
- Final gates at closeout: `node --test tests/web/*.test.mjs` — 122/122 pass;
  `tests\host\run.ps1` — 25/25 host ctest tests plus the same 122 web tests;
  `git diff --check` clean. Ticket statuses and the final status table are
  recorded in [../wiki/2026-11-20-final-closeout.md](../wiki/2026-11-20-final-closeout.md).
- The parent spec `.scratch/drift-ui-redesign/spec.md` was not modified.
