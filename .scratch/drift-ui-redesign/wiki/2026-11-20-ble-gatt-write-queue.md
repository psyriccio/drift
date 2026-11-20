# BLE GATT write queue

Date: 2026-11-20. Diagnosis, root cause, fix and regression coverage for ticket
15 of the DRIFT UI redesign (spec: [../spec.md](../spec.md), issue:
[../issues/15-ble-gatt-write-queue.md](../issues/15-ble-gatt-write-queue.md)),
recorded with the ticket 15 commit "Serialize Web Bluetooth GATT writes"
(this page ships in that same commit). No protocol, firmware, opcode,
parameter-id, parameter-range or runtime-dependency changes; the literal
DriftCore block is untouched.

## Symptom

Physical DRIFT, Web Bluetooth only: immediately after Connect, Chrome showed
~30 repeated `Command failed: GATT operation already in progress.` lines plus
`Scene slot list failed: GATT operation already in progress. Faults detected`,
and the user heard layer/UI step desync during playback. The mock-transport
suite (121 green tests) and Web Serial did not reproduce it — the mock
transport had no GATT rule, so it happily recorded overlapping writes.

## Diagnosis loop (red first)

1. **Build the feedback loop before touching production code.** The fake Web
   Bluetooth characteristic in `tests/web/page.test.mjs` gained an opt-in
   strict mode that models Chrome's real GATT contract: only one
   `writeValueWithResponse` may be in flight; a concurrent second call
   rejects with `GATT operation already in progress`; writes resolve
   asynchronously (a macrotask) so overlap is observable. The fake counts
   accepted writes and collisions.
2. **Drive the real page, not a helper.** The new test connects through the
   real `bleConnect` flow, then plays, drags a macro knob and presses a note,
   and asserts: zero GATT collisions, no GATT errors in the page log, the
   full ordered connect burst on the transport (GET_STATE, 4+4 GET_LANE,
   8 GET_TEXTURE_LANE, 16 GET_PERCUSSION_LANE, SCENE_SLOT_INFO — with lane,
   start and count payloads), slot cells rendered from the completed slot
   request, and STATE-synchronized UI (playing flag, tempo, macro value).
3. **Red before the fix:** the test failed with `32 !== 0` — exactly the
   user's "~30 rejected commands" symptom, reproduced deterministically in
   the harness.

## Root cause

Chrome allows one in-flight GATT operation per connection. `BleTransport.send`
called `writeValueWithResponse` directly, and the page issues bursts without
awaiting:

- `attachTransport` fires `requestLane()`, `requestLane2()`,
  `requestTextureLanes()`, `requestPercussionLanes()` and
  `refreshSceneSlots()` back to back after connect — 33 concurrent commands;
- `renderState` repeats the same 33-command lane-reload burst on every
  A/B/C/D variation change, so the fault also fired mid-performance;
- debounced parameter sends (100 ms timers) and note streams overlap the
  same way during playback.

The first write won; the other 32 were rejected by Chrome. Rejected lane
requests left the UI without lane data while the device kept playing — the
audible desync. `initialize()`/`readValue` and notification setup were
examined and are not implicated: they complete before the burst in the
connect flow.

## Fix

A FIFO write queue inside `BleTransport` (`web/index.html`):

- `send` starts the write **synchronously when the queue is idle**, so the
  common single-command case keeps its immediate dispatch, and chains any
  later write on completion of the previous one — exactly one GATT write in
  flight, order preserved;
- write errors are forwarded to the caller (so `sendAction` and
  `refreshSceneSlots` keep their existing error logging), and the gate is
  released in both settle paths, so the queue always continues after a
  failure;
- `disconnect()` resets the queue with the transport state.

`SerialTransport` was examined and deliberately left unchanged: a Web Serial
`WritableStream` writer serializes writes by contract, and no failing test
asks for more (no speculative changes).

## Regression coverage and the lesson for the harness

The new strict-GATT test is red on the unfixed page and green on the fixed
page. Bringing the suite back to green required a deliberate test-side
correction: the pre-existing full-page tests asserted transport frames
synchronously after back-to-back actions — a timing that only passed because
the page issued overlapping GATT writes, the exact behavior Chrome rejects.
That laxness is how this hardware-only bug shipped behind 121 green tests.
The affected tests now await queue settlement (`settleSends`, a few macrotask
rounds) before asserting on frames; every assertion's intent is unchanged,
and the strict-mode fake remains available to any future test that needs
Chrome's real GATT rule.

## Verification

- `node --test tests/web/*.test.mjs` — **122/122 pass** (121 pre-existing
  plus the new regression test).
- `powershell -NoProfile -ExecutionPolicy Bypass -File tests\host\run.ps1`
  — **25/25 host ctest tests pass**, plus the same 122 web tests in its
  trailing run.
- Physical Web Bluetooth retest on real DRIFT hardware was completed by the
  user after the fix (`6a4dc08`): no `GATT operation already in progress`, no
  `Command failed:` or `Scene slot list failed:` GATT errors, lane and STATE
  data load, and the layer/UI step desync is gone, so ticket 15 is `done`. The
  Web Serial browser smoke remains deferred (ticket 14). See
  [2026-11-20-final-closeout.md](2026-11-20-final-closeout.md).
