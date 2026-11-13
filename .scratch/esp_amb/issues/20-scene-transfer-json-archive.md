# 20: Scene transfer and browser JSON archive

**What to build:** A browser user can download a complete Scene as JSON, inspect or archive it, and upload it back over BLE or Serial with integrity checks and no risk from interrupted transfers.

**Blocked by:** 19 — Versioned Scene snapshot and atomic recall.

**Status:** ready-for-agent

- [ ] BLE transfers versioned binary Scene chunks with offset and length information and an end-to-end integrity check.
- [ ] Web Serial transfers equivalent data using base64 chunks without requiring a firmware JSON parser.
- [ ] The browser converts losslessly between the binary Scene representation and human-readable versioned JSON.
- [ ] JSON import reports incompatible versions and invalid values clearly in the English UI.
- [ ] Incomplete, reordered or corrupted transfers leave the current live Scene unchanged.
- [ ] A fully validated incoming Scene applies atomically using the same recall behaviour as a volatile snapshot.
- [ ] Automated browser/mock-device and host tests cover binary/JSON round trips, chunk boundaries, interrupted transfers and reconnect-safe completion.
