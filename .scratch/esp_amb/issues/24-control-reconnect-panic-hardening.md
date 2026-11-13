# 24: Control, reconnect and panic hardening

**What to build:** A performer can recover cleanly from stuck notes, lost connections, interrupted transfers and control overload without unexpected audio interruption, corrupted Scenes or unsafe FX tails.

**Blocked by:** 23 — Factory scenes and configurable autonomous boot.

**Status:** ready-for-agent

- [ ] Repeated BLE and Serial connect/disconnect/reconnect cycles preserve playback and Scene state.
- [ ] Interrupted Scene transfers and reconnects never partially apply data or leave the protocol permanently locked.
- [ ] Event-queue stress coalesces intermediate controls first, preserves high-priority Note Off/panic behaviour and reports every overflow.
- [ ] CC123 releases notes, while CC120 additionally silences voices and clears unsafe FX state with click-free ramps.
- [ ] Scene recall, transport changes and panic cannot leave stuck notes, invalid voice allocations or uncontrolled feedback.
- [ ] The NimBLE setup either works without a manual framework patch or includes an exact reproducible patch procedure tied to the pinned toolchain.
- [ ] Automated stress and on-device tests cover reconnect, panic, transfer interruption, queue pressure and watchdog/underrun health.
