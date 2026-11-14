# 20: Scene transfer and browser JSON archive

**What to build:** A browser user can download a complete Scene as JSON, inspect or archive it, and upload it back over BLE or Serial with integrity checks and no risk from interrupted transfers.

**Blocked by:** 19 — Versioned Scene snapshot and atomic recall.

**Status:** done

- [x] BLE transfers versioned binary Scene chunks with offset and length information and an end-to-end integrity check.
- [x] Web Serial transfers equivalent data using base64 chunks without requiring a firmware JSON parser.
- [x] The browser converts losslessly between the binary Scene representation and human-readable versioned JSON.
- [x] JSON import reports incompatible versions and invalid values clearly in the English UI.
- [x] Incomplete, reordered or corrupted transfers leave the current live Scene unchanged.
- [x] A fully validated incoming Scene applies atomically using the same recall behaviour as a volatile snapshot.
- [x] Automated browser/mock-device and host tests cover binary/JSON round trips, chunk boundaries, interrupted transfers and reconnect-safe completion.

**Evidence:** Firmware 0.20.0 / protocol v18. GET_SCENE captures the live Scene; GET_SCENE_CHUNK streams the 22,963-byte versioned binary with total length, CRC-32 and offset in SCENE_DATA; import uses SCENE_BEGIN/SCENE_CHUNK or SCENE_BASE64_CHUNK/SCENE_COMMIT/SCENE_ABORT. The device accepts only contiguous in-order chunks, verifies the end-to-end checksum, decodes and validates the whole Scene, then queues the same atomic recall path as a volatile snapshot; every failure leaves the live Scene untouched. The browser codec converts losslessly between the firmware binary fixture and human-readable versioned JSON, reports schema and field errors before transfer, retries chunk requests while the device captures the scene, and rejects corrupted or reordered download streams. Host drift_scene_transfer_tests covers binary/base64 chunking, reordering, gaps, corruption, version mismatch, abort/restart and unchanged destination; browser tests cover fixture round trips, diagnostics, busy retry, corrupted download, binary/base64 upload and interrupted-upload recovery. Host suite 20/20, browser 29/29. Firmware builds at 58.5% RAM / 49.5% flash on ESP32-S3 and 56.3% RAM / 53.5% flash on ESP32-C3.
