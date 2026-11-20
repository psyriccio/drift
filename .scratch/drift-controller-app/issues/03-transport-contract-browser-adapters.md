# 03: Control-transport contract, browser adapters and host seam

**What to build:** The link to the instrument becomes an explicit contract with one browser Bluetooth implementation and one browser Serial implementation. The application obtains its control transport from a single host selector and never talks to browser APIs directly. A reusable conformance suite describes the contract and runs against the browser Bluetooth adapter, so the later native bridge can be held to the same behaviour.

**Blocked by:** 02 Core modules with DOM-free protocol and Scene tests.

**Status:** done

- [x] A documented control-transport contract covers kind, maximum Scene chunk, device selection, connect, hello initialisation, send, receiver registration, disconnect and disconnect notification.
- [x] The browser Bluetooth adapter preserves the system device chooser, write-with-response serialisation, notification subscription and its current Scene chunk size.
- [x] The browser Serial adapter preserves its current behaviour and its larger Scene chunk size.
- [x] Application code obtains a transport only from the host selector and contains no direct browser Bluetooth or Serial API reference.
- [x] The host selector offers Bluetooth and Serial in a browser environment and no Serial in an application environment.
- [x] The conformance suite runs against the browser Bluetooth adapter and covers device selection, connect, hello, send ordering, inbound delivery, error propagation and disconnect notification.
- [x] Browser connect, disconnect, link-loss and reconnect flows are unchanged in the page suite.

## Comments

### 2026-11-20

Completed.

New modules:

- `web/src/transport/contract.js` — `ControlTransport` and `DeviceInfo` JSDoc,
  `TRANSPORT_KIND`, `MAX_SCENE_CHUNK` and `HOST_ENVIRONMENT`; no imports.
- `web/src/transport/browser-bluetooth.js` — Web Bluetooth adapter with the
  system chooser, 160-byte Scene chunk, serialised write-with-response sends,
  notification subscription and a single `onDisconnect`.
- `web/src/transport/browser-serial.js` — Web Serial adapter with the 115200-baud
  port, read loop and 384-byte Scene chunk.
- `web/src/transport/host.js` — environment detection and the transport host
  selector (`browser` offers Bluetooth + Serial; Tauri/`__DRIFT_BRIDGE__`
  exposes Bluetooth only and reports the missing native bridge).
- `tests/web/support/fake-bluetooth.mjs` — shared fake Web Bluetooth API,
  extracted from the page suite with its existing assertions intact.
- `tests/web/transport.test.mjs` — parameterised conformance suite, currently
  run against the browser Bluetooth adapter.
- `tests/web/host.test.mjs` — browser and simulated-native host selection.

`web/src/app.js` now imports the host selector and the transport-kind constants,
contains no `navigator.bluetooth` or `navigator.serial` reference, and renders
the existing "Bluetooth disconnected" / "Bluetooth link dropped" messages and
disabled controls from the adapter's `onDisconnect`. Link-loss handling no
longer lives in the adapter.

Judgement calls:

- Browser reconnect reuses the last `DeviceInfo` returned by `pickDevice()`.
  The adapter keeps a session-scoped `WeakMap` from that info object to the real
  `BluetoothDevice` (with an id lookup fallback), so a fresh adapter instance can
  reconnect to the last device without a second chooser gesture. Nothing is
  persisted across restarts and there is no automatic reconnection.
- The Serial adapter implements `initialize()` as a no-op because Serial has no
  HELLO characteristic; the application keeps requesting HELLO through
  `DriftClient.hello()` exactly as before. Bluetooth uses `initialize()` to read
  the HELLO frame.
- A cancelled chooser resolves `pickDevice()` to `null`; the application reports
  the existing "unavailable" status and does not treat cancellation as a fault.
- In a native shell the Serial control is hidden as well as disabled, and
  Bluetooth is disabled with the missing-bridge reason.
- A manual disconnect suppresses `onDisconnect`; a GATT drop fires it exactly
  once and removes its listeners. Neither path sends Stop or touches audio.

Tests: `npm test` reports 136 tests, 136 pass, 0 fail (124 baseline plus 8
transport conformance tests and 4 host-selector tests).
