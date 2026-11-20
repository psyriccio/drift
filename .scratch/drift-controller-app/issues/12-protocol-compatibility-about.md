# 12: Protocol compatibility and About

**What to build:** When the application and firmware disagree about the protocol, the user sees a clear, non-blocking explanation instead of silent data loss. The About view reports the exact versions needed for support.

**Blocked by:** 07 Native Bluetooth bridge and Windows GATT backend.

**Status:** ready-for-agent

- [x] On connect, the protocol range from the instrument's hello reply is compared with the protocol version compiled into the core.
- [x] A mismatch shows a banner naming both versions without disabling the surface.
- [x] Frames that cannot be decoded are recorded in the existing diagnostics log rather than dropped silently.
- [x] About shows application, firmware, protocol and Scene-schema versions together.
- [x] About is reachable on Windows, Linux and Android.
- [ ] Behaviour is covered by tests that inject mismatched hello replies and by a hardware check where possible.

## Comments

2026-11-20 (implementation and automated verification): Protocol compatibility
now compares `Core.VERSION` with the `protocolMin`–`protocolMax` range parsed
from the existing HELLO reply. A range that excludes the compiled version shows
a persistent `role="status"` banner in the shared shell. The banner names the
application protocol version and the instrument range, stays visible across all
six workspaces, and never disables controls, disconnects the link, sends Stop or
sends a `SET_PARAM` configuration frame. A matching range leaves the banner
hidden; a missing or malformed HELLO leaves compatibility undecided rather than
claiming success.

The streaming `FrameDecoder` now reports the first undecodable frame in each
notification burst through an optional `onError` sink. The client forwards that
message to the existing Diagnostics log (`bad` severity) with the relevant
magic, protocol version, declared length or CRC/opcode detail. Decoder recovery
and delivered frames are unchanged, and a burst produces at most one line while
the log keeps its existing 80-line cap.

About is a modal dialog opened from an About button in the shared header, so it
needs no seventh workspace and no platform-specific navigation. It shows the
application version from `web/src/app/version.js`, firmware `major.minor.patch`
from HELLO (or "not connected"), the instrument protocol range, the compiled
application protocol version, and the Scene schema version from the existing
`SCENE_SCHEMA_MAJOR`/`SCENE_SCHEMA_MINOR` core constants exposed through the core
entry point. It names the DRIFT project, the Apache-2.0 licence and the
LICENSE/NOTICE files, and carries a no-warranty/hearing-safety statement. The
dialog has `role="dialog"`, an accessible label, Escape close, focus return to
its trigger, and `hidden` plus `inert` while closed so it is out of the tab
order.

The application version now has one explicit source,
`web/src/app/version.js`. `tools/build-web.mjs` imports it and fails if
`package.json` or `src-tauri/tauri.conf.json` diverges, and
`tests/web/version.test.mjs` enforces the same equality.

Verification on 2026-11-20:

- `npm test`: 225/225 passing (216 baseline plus 9 new tests). New coverage:
  mismatched HELLO below and above the range with banner text, enabled controls,
  live link, a normal Play command, and no Stop or `SET_PARAM`; matching HELLO
  with no banner; a 64-byte garbage burst logged once in Diagnostics with the
  surface still updating; a 120-event garbage run staying within the 80-line
  log; About rows and reachability from Perform and Diagnostics; About
  Escape/focus/inert behaviour; About in native desktop and Android user-agent
  shells; core decoder failure reporting and Scene schema constants; version
  single-source equality.
- `npm run build`: wrote `web/dist/index.html` (435 KiB).
- `npm run check:artifact`: passed; the artifact is self-contained.
- Rust `cargo fmt --check`, `clippy -D warnings`, `cargo check --all-targets
  --locked` and `cargo test --locked`: all pass (13 Rust tests).
- `npm run tauri:build`: produced the Windows NSIS installer
  (`DRIFT Controller_0.1.0_x64-setup.exe`, 2.07 MiB) and MSI
  (`DRIFT Controller_0.1.0_x64_en-US.msi`, 3.20 MiB).
- Android was not rebuilt: the change is in the shared shell and core, with no
  Android-specific code or permissions touched.

Remaining open criterion: a real-instrument hardware check of the mismatch
banner and an unreadable-frame log on at least one platform. The automated
suite injects HELLO and garbage frames but cannot substitute for a real radio
link. Status stays `ready-for-agent` for that hardware check.
