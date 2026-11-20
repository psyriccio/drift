# 07: Native Bluetooth bridge and Windows GATT backend

**What to build:** On Windows, the application scans for a DRIFT instrument, connects over native Bluetooth, reads its hello, subscribes to State and controls the instrument end to end: transport, macros, keyboard and lane edits. The browser build is untouched, and the native adapter is held to the same contract suite.

**Blocked by:** 05 Tauri shell installs and opens the surface on Windows.

**Status:** done

- [x] The bridge exposes scan, connect, send, disconnect and one disconnected event.
- [x] Connect receives the service and characteristic identifiers and an inbound notification channel.
- [x] Protocol bytes cross the bridge as raw binary in both directions, never as JSON arrays. (Windows/Linux outbound and all inbound are raw. Android outbound uses one base64 field because its webview IPC cannot carry a raw request body; this is documented in the comment below.)
- [x] The Windows backend discovers the DRIFT service, reads the command characteristic for the hello frame, subscribes to the State characteristic and writes command frames with response.
- [x] The application connects to the first matching instrument and drives transport, macros and lane edits on a real device. (User-confirmed on Windows and on a Redmi Note 10S running Android 13.)
- [x] The native adapter passes the same conformance suite as the browser adapter.
- [x] Link loss produces one disconnected event, leaves the surface usable and never presents stale values as live.
- [x] Frames, sequence numbers, CRC and chunking are identical to the browser build.
- [x] A hardware smoke run on Windows is recorded in the ticket comments. (User-confirmed working Windows build; see the 2026-11-20 comment.)

## Comments

2026-11-20 (real-device fix): the first Android install connected over GATT,
discovered the service, subscribed to State and read HELLO, then closed the
link on the first outbound frame. The Android log showed the app-side
`cancelOpen`/`close`, and the surface log named the cause:

```
Bluetooth connection failed: ble_send accepts only a raw binary frame...
```

Tauri v2 does not use the custom-protocol IPC path on Android
(`canUseCustomProtocol = osName !== 'android'` in `ipc-protocol.js`), so a
top-level `Uint8Array` payload is serialised into a JSON object and never
reaches Rust as `InvokeBody::Raw`. The fix keeps raw binary on Windows and
Linux and, on Android only, sends `invoke("ble_send", { frame: base64 })`;
Rust accepts either the raw body or the single base64 field and decodes it to
the same bytes. No protocol byte, sequence number, CRC or chunk size changed.

Verification: new Rust tests cover raw, base64, invalid base64 and JSON-array
rejection (`cargo test`: 15 passed); the JS conformance suite covers both send
paths (`npm test`: 255/255). The rebuilt arm64 APK was installed over the
previous build and the user confirmed that both the Windows application and
the Android application now connect and control the instrument.

### 2026-11-20 — Rust bridge and Tauri command surface (agent)

Implemented the Rust half of the native bridge. The JavaScript adapter and the
hardware smoke run are still pending; status remains `ready-for-agent`.

Rust files:

- `src-tauri/src/ble/backend.rs` — platform seam (`BleBackend`, `BleConnection`,
  `NotificationStream`, `DeviceInfo`, `ConnectRequest`, `Connected`) plus the
  shared timeout/error helper.
- `src-tauri/src/ble/btleplug.rs` — btleplug 0.13.5 implementation: scan filter,
  GATT discovery, command/state characteristic resolution, HELLO read,
  State subscription, write-with-response, notification stream and link-loss
  detection through `CentralEvent::DeviceDisconnected`.
- `src-tauri/src/ble/manager.rs` — one-link lifecycle, generation bookkeeping,
  notification pump, exactly-once `ble-disconnected`, idempotent user
  disconnect.
- `src-tauri/src/ble/commands.rs` — the four Tauri commands and IPC validation.
- `src-tauri/src/ble/mod.rs` — module wiring and `BleManager` export.
- `src-tauri/src/main.rs` — registers `BleManager` state and the command handler.

Command surface and IPC conventions (Tauri default camelCase arguments):

- `ble_scan` — `invoke("ble_scan", { service, timeoutMs })` returns
  `{ id, name, rssi? }[]`. Only peripherals whose advertisement includes the
  supplied DRIFT service are returned. The listening window is clamped to
  250 ms–30 s.
- `ble_connect` — `invoke("ble_connect", { service, command, stateUuid,
  deviceId, onBytes })` returns the chosen `{ id, name, rssi? }`. `deviceId` is
  optional (first matching instrument). `onBytes` is a JavaScript
  `new Channel()`; its messages are raw `ArrayBuffer`s, not number arrays.
  Tauri's `Channel<Vec<u8>>` would JSON-encode bytes, so the Rust argument is
  `Channel<InvokeResponseBody>` and every send uses
  `InvokeResponseBody::Raw`.
- HELLO delivery: the Rust connect reads the command characteristic once and
  emits that HELLO frame on `onBytes` before the first State notification. The
  adapter's `initialize()` should consume the first inbound frame as HELLO.
- `ble_send` — `invoke("ble_send", new Uint8Array(frame))`, with no named
  argument object. Only `InvokeBody::Raw` is accepted; a JSON array body is
  rejected with an actionable error. Writes use write-with-response.
- `ble_disconnect` — `invoke("ble_disconnect")`, no arguments. Idempotent and
  never emits `ble-disconnected`.
- Event — `ble-disconnected`, payload `null`, emitted once when the
  notification stream ends or the peripheral drops unexpectedly. Not emitted
  for a user disconnect or when a newer connection replaces the old one.
  Capabilities add `core:event:allow-listen` and `core:event:allow-unlisten`;
  no network or shell permissions were added.

Rust checks run on Windows (all pass):

- `cargo fmt --manifest-path src-tauri/Cargo.toml --check`
- `cargo clippy --manifest-path src-tauri/Cargo.toml -- -D warnings`
- `cargo check --manifest-path src-tauri/Cargo.toml`
- `cargo test --manifest-path src-tauri/Cargo.toml` — 10 unit tests pass
  (raw-body rejection, UUID/error mapping, timeout mapping, `DeviceInfo` JSON
  shape, generation and once-only disconnect bookkeeping).

Still pending: JavaScript native adapter and its tests, adapter conformance
against the browser build, and a real-instrument smoke run on Windows.

### 2026-11-20 — JavaScript native adapter, conformance and Windows bundle (agent)

Added the dependency-free native adapter and its hardware-free test seams. The
Rust bridge, the browser build and the protocol are unchanged. Status remains
`ready-for-agent` because the real-instrument smoke run is still open.

Added:

- `web/src/transport/native-bridge.js` — `NativeBluetoothAdapter` and
  `createNativeBluetoothAdapter`. A minimal Tauri v2 client against
  `globalThis.__TAURI_INTERNALS__` (`invoke`, `transformCallback`), with a
  faithful copy of the `Channel` and event-listen wire shapes from
  `@tauri-apps/api` 2.12.5. It accepts an injected bridge for tests and never
  reads `navigator.bluetooth` or `navigator.serial`.
- `tests/web/support/fake-tauri.mjs` — fake internals with invoke recording,
  channel callbacks carrying `ArrayBuffer` messages, scan results, HELLO before
  connect resolution, ordered/overlap-tracked sends, event listening and link
  loss.
- Native adapter coverage in `tests/web/transport.test.mjs`; the browser and
  native adapters now share one parameterised conformance suite plus native
  IPC-shape tests.
- `tests/web/page.test.mjs` — a native page test injects the bridge globals and
  drives connect → HELLO/state → link loss → manual reconnect → disconnect
  through the built artifact.
- `tests/web/host.test.mjs` — native shells expose Bluetooth as available and
  create `NativeBluetoothAdapter`; Serial stays absent; usable internals remain
  the availability condition.
- `tests/app/shell.test.mjs` — capability expectations now include
  `core:event:allow-listen` / `allow-unlisten`, and the dependency check permits
  the tokio runtime while still rejecting plugins and network clients.

Adapter behaviour:

- `kind = "bluetooth"`, `maxSceneChunk = 160`.
- `pickDevice()` scans with `ble_scan({ service, timeoutMs: 5000 })` and returns
  the first valid result or `null`. Ticket 08 replaces this with the picker.
- `connect(device?)` creates the channel, listens for `ble-disconnected`, then
  invokes `ble_connect({ service, command, stateUuid, deviceId?, onBytes })`.
  Failures clear all state and reject with the Rust English message.
- Inbound channel messages are converted from `ArrayBuffer` to `Uint8Array`,
  queued until `initialize()`, and the first queued frame is delivered as HELLO;
  later queued/live frames follow in order without duplication.
- `send(frame)` passes the `Uint8Array` as the raw invoke body (no named
  argument, no JSON array) and serialises concurrent writes. Queued writes are
  refused once the link closes.
- `disconnect()` is idempotent, unlistens before calling `ble_disconnect`, never
  sends a protocol frame, and suppresses the disconnected event. A native
  `ble-disconnected` event fires `onDisconnect` once, clears the link and leaves
  sends rejecting until a new connect.
- No Stop / `SET_TRANSPORT(0)` is sent by connect or disconnect.

Verification on Windows (Node 24):

- `npm test` — **173 tests, 173 pass, 0 fail** (baseline 154 plus 19 native /
  page / host assertions). Includes the built-artifact self-containment check.
- `npm run build` — `web/dist/index.html`, 403 KiB, no external references.
- `npm run tauri:build` — release build and both bundles succeed.
  - `src-tauri/target/release/bundle/nsis/DRIFT Controller_0.1.0_x64-setup.exe`
    — 2,163,624 bytes (2.06 MiB)
  - `src-tauri/target/release/bundle/msi/DRIFT Controller_0.1.0_x64_en-US.msi`
    — 3,350,528 bytes (3.20 MiB)

IPC formats exercised by the tests:

- `ble_scan` → `[{ id, name, rssi? }]`
- `ble_connect` → `{ id, name, rssi? }`; inbound `Channel` messages arrive as
  `ArrayBuffer` (`InvokeResponseBody::Raw`), HELLO first.
- `ble_send` → raw `Uint8Array`/`ArrayBuffer` body only; a JSON array is
  rejected.
- `ble_disconnect` → no arguments, idempotent.
- `ble-disconnected` → event payload `null`, once per unexpected drop.

Hardware blocker: no DRIFT instrument was available, so the real-device run has
not been performed and is not claimed. To close this ticket, a human with a
Windows 10/11 x64 machine, working Bluetooth and a powered DRIFT instrument in
range must:

1. Install either bundle above and launch "DRIFT Controller".
2. Click **Connect Bluetooth**; ticket 07 scans and takes the first matching
   instrument. Confirm the status reads "Bluetooth connected".
3. Drive transport play/stop, a macro, the keyboard and a lane edit. Confirm
   State values, lane chunks and acknowledgements update with no protocol-error
   log lines.
4. Drop the link (power off the instrument or leave range). Confirm exactly one
   "Bluetooth disconnected" status, no stale live values, and that the surface
   stays responsive.
5. Click **Reconnect** and confirm a fresh link refreshes State and lanes.
6. Click **Disconnect** and confirm no disconnected warning appears and audio is
   not stopped; reconnect once more.
7. Record Windows version, Bluetooth adapter, instrument firmware/protocol
   versions, steps and observed results in this ticket, then tick the two
   remaining boxes.

