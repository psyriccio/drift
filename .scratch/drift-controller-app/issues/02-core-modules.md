# 02: Core modules with DOM-free protocol and Scene tests

**What to build:** The protocol and Scene layer becomes a set of core modules that can be reasoned about and tested without a DOM. Frame encoding and decoding, CRC, decoder resynchronisation, State assembly, the Scene binary and JSON codecs and parameter metadata are covered by direct module imports. The surface still behaves exactly as before.

**Blocked by:** 01 Frontend build pipeline and single-file artifact.

**Status:** done

- [x] Core modules contain no DOM access, no control-transport reference and no import from controls or application modules.
- [x] Direct module tests cover frame encoding and decoding, CRC, resynchronisation after garbage bytes, State assembly and State chunking.
- [x] Direct module tests cover the Scene binary and JSON round trip and parameter validation, including rejection of out-of-range values.
- [x] The existing binary Scene fixtures decode and re-encode byte-for-byte.
- [x] The page-level suite still passes unchanged against the artifact.
- [x] The automated suite no longer extracts a script block from the document; the only remaining document-level assertion is that the artifact exposes the core global.
- [x] Protocol version, service and characteristic identifiers live in core and are used by the rest of the build.

## Comments

### 2026-11-20

Split `web/src/core.js` into DOM-free ES modules under `web/src/core/`:

- `protocol.js` — protocol version, frame magic/limits, opcodes, BLE service and
  characteristic identifiers, frame encode/decode and `FrameDecoder`.
- `crc.js` — `crc8` for frames and `crc32` for Scene payloads.
- `parameters.js` — parameter ids, flags/enumerations, lane/percussion/modulation
  layout constants and parameter helper functions.
- `state.js` — State payload layout, `statePayload`, `decodeState`,
  `StateAssembler` and the chunked-snapshot reassembly.
- `steps.js` — lane, texture and percussion step payload codecs.
- `scene.js` — Scene header/section constants, factory catalogue, binary and
  JSON codecs, and Scene parameter validation.
- `scene-transfer.js` — base64 helpers, Scene ACK error mapping and the retry
  delay.
- `format.js` — diagnostic grouping and value formatting.
- `client.js` — `DriftClient`, which drives an injected transport without
  importing any transport module.
- `index.js` — public entry point: re-exports the 120 public names, installs the
  frozen `globalThis.DriftCore` with exactly the previous keys.

`web/src/main.js` now imports `./core/index.js` first, then controls and app.
`tests/web/core.test.mjs` imports the core modules directly; the happy-dom/vm
script-extraction loader is gone. Two tests were added: exact protocol/BLE
identifier values, and a source-boundary check that core modules are DOM-free
and only import sibling core modules. All existing assertions and both golden
Scene fixtures remain unchanged.

`npm test`: **124 tests, 124 pass, 0 fail** (122 baseline plus the two new core
tests). A separate `npm run build` produced one self-contained artifact with one
inline `<script>` and `window.DriftCore` exposing the same 120 keys; the built
frame encoder matches the module encoder byte-for-byte.

Judgement calls: the old `web/src/core.js` was removed rather than left as a
stale duplicate; `STATE_SIZE`/`SAMPLE_RATE`, internal state layout helpers and
module namespaces are exported for direct imports but are not added to the
global. `DriftClient` stays in core because it is protocol logic that only
receives a transport object; it does not import controls, app or a transport
module.
