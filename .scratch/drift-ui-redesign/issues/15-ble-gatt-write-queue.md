# 15: Serialize Web Bluetooth GATT writes

**What happened:** Immediately after pressing Connect over Web Bluetooth on the
physical DRIFT, Chrome's console filled with roughly thirty repeated
`Command failed: GATT operation already in progress.` lines plus
`Scene slot list failed: GATT operation already in progress. Faults detected`,
and the user heard layer/UI step desync during playback. The symptom appeared
only over Web Bluetooth (ticket 14 smoke); the mock-transport suite and the
Web Serial link did not show it.

**Status:** done

**Blocked by:** 14 — Documentation and DRIFT hardware acceptance.

## Bug

Chrome enforces a single in-flight GATT operation per connection: a second
`writeValueWithResponse` call made while a previous one has not settled rejects
with `GATT operation already in progress`. The redesigned page issues a large
command burst immediately after connect — `requestLane()` (4 chunks),
`requestLane2()` (4), `requestTextureLanes()` (8), `requestPercussionLanes()`
(16) and `refreshSceneSlots()` (1), 33 commands fired without awaiting — and
`BleTransport.send` called `writeValueWithResponse` directly. All but the first
write of the burst were rejected by Chrome. Every rejected lane-chunk request
meant missing lane/STATE data in the UI while the device kept playing, which
the user heard as layer/UI step desync. `renderState` repeats the same
33-command lane-reload burst on every A/B/C/D variation change, so the fault
also fired mid-performance, not only at connect.

`initialize()` (a `readValue`) and notification setup were examined and are
not part of the fault: they complete before `requestState()` and the burst in
`attachTransport`, and `requestState()` is awaited first.

## Acceptance criteria

- [x] A deterministic regression test drives the real page through
  connect/play/edit flows against a fake Web Bluetooth characteristic that
  enforces Chrome's real one-GATT-operation rule (second concurrent
  `writeValueWithResponse` rejects with `GATT operation already in progress`;
  writes resolve asynchronously so overlap is observable).
- [x] No command is rejected with `GATT operation already in progress` and
  neither `Command failed:` nor `Scene slot list failed:` GATT errors appear
  in the page log.
- [x] The full expected command burst reaches the transport in order:
  GET_STATE, both Harmonic lanes chunk by chunk, both Texture lanes, all four
  Percussion lanes, then SCENE_SLOT_INFO — with lane, start and count payloads
  preserved.
- [x] STATE, lane and slot requests complete and the UI stays synchronized
  (playing state, tempo readout, macro value, occupied slot cells).
- [x] The test is red before the fix (32 rejected writes, slot list never
  rendered) and green after.
- [x] No protocol, firmware, opcode, parameter-id, parameter-range or
  dependency-free-runtime changes; `SerialTransport` was examined and left
  unchanged (a Web Serial `WritableStream` writer already serializes writes
  by contract and no failing test asks for more).

## Evidence

- Red run (before the fix): `node --test --test-name-pattern "Web Bluetooth
  bursts stay serialized" tests\web/page.test.mjs` failed with
  `no write may be rejected with GATT operation already in progress
  32 !== 0` — reproducing the exact hardware symptom class.
- Green run (after the fix): `node --test tests/web/*.test.mjs` — 122/122
  pass (121 pre-existing tests plus the new regression test); host gate
  `tests\host\run.ps1` — 25/25 ctest tests pass plus the same 122 web tests.
- Remaining human step: physical DRIFT Web Bluetooth smoke (connect, STATE,
  Play/Stop, macro/Master edits, note play/release, lane inspectors, Factory
  load, User save/load, disconnect/reconnect) to confirm the desync is gone
  on real hardware.

## Comments

2026-11-20 (fix shipped in the ticket 15 commit):

- Root cause confirmed by the red test and code reading:
  `BleTransport.send` called `writeValueWithResponse` directly while
  `attachTransport` fired the 33-command connect burst (and `renderState`
  the same lane-reload burst on variation changes) without awaiting, so all
  overlapping GATT writes were rejected by Chrome.
- Fix: a FIFO write queue inside `BleTransport` (`web/index.html`). `send`
  now starts the write immediately when the queue is idle (preserving the
  first-write timing callers and tests rely on) and chains any later write on
  completion of the previous one, so exactly one GATT write is in flight at a
  time, order is preserved, write errors are forwarded to the caller
  (`sendAction` still logs them) and the queue always continues after a
  failure. `disconnect()` resets the queue.
- Test-suite consequence, deliberate: the full-page harness previously
  asserted transport frames synchronously after back-to-back actions, a
  timing that only worked because the page issued overlapping GATT writes —
  the very behavior real Chrome rejects, which is how this bug shipped past
  121 green tests. The affected tests now await queue settlement
  (`settleSends`) before asserting on frames; every existing assertion's
  intent is unchanged.

2026-11-20 (closeout, physical retest after `6a4dc08`):

- The user retested on the real DRIFT over Web Bluetooth after the fix. The
  connect and variation-change command bursts no longer produce
  `GATT operation already in progress`; neither `Command failed:` nor
  `Scene slot list failed:` GATT errors appear in the page log, lane and STATE
  data load, and the layer/UI step desync the user heard before is gone. The
  user reported the behaviour as acceptable, which closes the "remaining human
  step" listed under Evidence.
- Final gates at closeout: `node --test tests/web/*.test.mjs` — 122/122 pass;
  `tests\host\run.ps1` — 25/25 host ctest tests plus the same 122 web tests;
  `git diff --check` clean.
- The Web Serial browser smoke was not part of this retest (the link was not
  changed by the fix); it remains the deferred item recorded in ticket 14.
