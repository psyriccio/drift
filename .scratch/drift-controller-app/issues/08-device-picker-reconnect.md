# 08: Device picker, remembered device and reconnect

**What to build:** A performer with more than one instrument nearby can choose the right DRIFT from a named list, and can reconnect to the last used instrument without restarting the application or losing the current workspace.

**Blocked by:** 07 Native Bluetooth bridge and Windows GATT backend.

**Status:** ready-for-agent

- [x] Scanning shows a list of instruments with readable names and signal strength, and excludes devices that do not expose the DRIFT service.
- [x] The user explicitly selects a device; the application does not silently choose among several.
- [x] The last successfully connected device is remembered locally and offered for a one-click reconnect.
- [x] Reconnection is never automatic.
- [x] Reconnect restores the same workspace and selected lane without restarting the application.
- [x] Connecting, disconnecting or reconnecting never sends Stop and never interrupts audio on the instrument.
- [x] A failed or refused connection produces an actionable English message, not a silent no-op.
- [x] The disconnected state is visually distinct from the connected state.
- [ ] Covered by the fake-bridge suite and by a hardware run.

## Comments

2026-11-20: Device picker, remembered device and reconnect implemented.

- Native Connect Bluetooth now calls the adapter's `scanDevices()`. One
  instrument connects directly; several open an accessible modal list with
  readable names and RSSI in dBm and require an explicit choice. Cancel and
  Escape return to the disconnected state with a clear message and no
  connection attempt. The Rust scan still performs the DRIFT-service filter;
  the frontend does not weaken or duplicate it.
- Scan failure, empty scan, refused connect and denied Android permission all
  report through the existing log/status vocabulary. A denied Android
  scan/connect permission also points to Settings > Apps > DRIFT Controller >
  Permissions.
- After a successful native connect, `{ id, name }` is stored through a guarded
  localStorage helper (missing, blocked or malformed storage is tolerated).
  A fresh launch enables Reconnect and reconnects in one action with
  `ble_connect({ deviceId })`, without scanning or showing the picker.
  Reconnection is never started automatically. Browser behaviour is unchanged.
- Reconnect keeps the current workspace and selected lane. No connect,
  disconnect, reconnect, cancel or link-loss path sends Stop.
- `npm test`: 189/189 passing (was 173/173). Added 1 native transport
  `scanDevices` test, 7 native page tests, 5 remembered-device storage tests and
  3 connection-message tests.
- `npm run build`: `web/dist/index.html`, 414 KiB.
  `npm run check:artifact`: passed.
- `npm run tauri:build`: NSIS installer 2,165,359 bytes (2.07 MiB); MSI
  installer 3,350,528 bytes (3.20 MiB).
- Remaining human step: the hardware run is not possible in this environment.
  It must still verify multi-instrument picker selection and Android
  permission denial/recovery on real instruments and a real phone. The
  combined fake-bridge + hardware criterion stays open because of that.
