# 24: Control, reconnect and panic hardening

**What to build:** A performer can recover cleanly from stuck notes, lost connections, interrupted transfers and control overload without unexpected audio interruption, corrupted Scenes or unsafe FX tails.

**Blocked by:** 23 — Factory scenes and configurable autonomous boot.

**Status:** done

- [x] Repeated BLE and Serial connect/disconnect/reconnect cycles preserve playback and Scene state.
- [x] Interrupted Scene transfers and reconnects never partially apply data or leave the protocol permanently locked.
- [x] Event-queue stress coalesces intermediate controls first, preserves high-priority Note Off/panic behaviour and reports every overflow.
- [x] CC123 releases notes, while CC120 additionally silences voices and clears unsafe FX state with click-free ramps.
- [x] Scene recall, transport changes and panic cannot leave stuck notes, invalid voice allocations or uncontrolled feedback.
- [x] The NimBLE setup either works without a manual framework patch or includes an exact reproducible patch procedure tied to the pinned toolchain.
- [x] Automated stress and on-device tests cover reconnect, panic, transfer interruption, queue pressure and watchdog/underrun health.

**Evidence:** Firmware 0.23.0 / protocol v21 / schema 19. BLE connect and disconnect now reset the BLE-MIDI parser and stale HELLO state; disconnect also aborts an active Scene transfer, and any transfer with no valid chunk for 15 s is aborted. Three BLE disconnect/reconnect cycles while playing preserved transport, Scene state and clock progression (beat 31→42→53→64). A Scene BEGIN plus one chunk followed by disconnect left the live Scene untouched; after reconnect a fresh BEGIN was accepted immediately with result 0. The external control path now uses a bounded 64-entry queue with coalescing, FIFO Note On/Off order, protected panic/All Notes Off/transport and separate dropped/coalesced/overflows counters. On-device `qstress 255` accepted all 255 posts, reported 185 saturated posts and left 0 underruns, 0 I2S overflows and 0 deadline misses. CC123 cleared the Harmonic gate; CC120 (now global on any MIDI channel) left zero gated/active voices. Protocol `0x2e` PANIC is exposed in the browser. Host tests cover queue coalescing, retention and bounds, and prove panic clears delay and reverb storage after a 5 ms fade. NimBLE is the bundled ESP-IDF 6.1.0 component, used through public APIs; no manual framework patch is required. Host suite 25/25, browser 35/35; ESP32-S3 62.5% RAM / 51.8% flash, ESP32-C3 60.3% / 56.5%.
