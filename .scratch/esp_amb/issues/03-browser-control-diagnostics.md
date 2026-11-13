# 03: Browser connection and live diagnostics

**What to build:** A user can open the English single-file DRIFT UI, connect through Web Bluetooth or Web Serial, control the metronome and see live instrument health without installing or building a frontend.

**Blocked by:** 02 — Sample-accurate transport and event scheduler.

**Status:** done

- [x] One dependency-free HTML application provides equivalent transport and diagnostics workflows over Web Bluetooth and Web Serial.
- [x] The realtime control protocol is compact, versioned and uses stable operation and parameter identifiers.
- [x] A user can start, stop and change the tempo of the existing metronome from the browser.
- [x] The diagnostics view shows audio clock, available memory, relevant task/stack health and underrun/overflow counters.
- [x] Notifications are coalesced and rate-limited rather than emitted for every internal change.
- [x] Connecting, disconnecting and reconnecting either control transport does not stop or corrupt audio playback.
- [x] Browser tests using a mock device cover protocol encoding, transport controls, diagnostics rendering and reconnect behaviour.


**Implementation note (2026-11-13):** Complete. BLE and Serial control, rate-limited/chunked state, Web Bluetooth/Web Serial UI and mock-browser tests are in place. BLE reconnect is reliable in code and tests; the local CSR adapter at roughly -96 dBm remains physically flaky.
