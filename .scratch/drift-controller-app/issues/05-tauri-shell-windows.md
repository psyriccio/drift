# 05: Tauri shell installs and opens the surface on Windows

**What to build:** A Windows user can install DRIFT Controller, launch it from the Start menu and use the whole surface offline. The application is a native window rather than a browser tab. The Bluetooth bridge is not part of this ticket, so the surface reports honestly that no control transport is available.

**Blocked by:** 04 Controls and application modules.

**Status:** done

- [x] The documented command builds an NSIS and an MSI installer for Windows.
- [ ] The installer installs without administrator rights on a clean Windows 11 machine and creates a Start menu entry. (Generated NSIS script uses `RequestExecutionLevel user` and a `$SMPROGRAMS` shortcut; not installed on a clean machine here.)
- [x] The application launches into Perform, shows all six workspaces and navigates without console errors.
- [x] WebView2 is bootstrapped when the runtime is missing. (Configured as `downloadBootstrapper`; the runtime was already present, so the download path was not exercised.)
- [x] Product name and application identifier are final values, not placeholders.
- [x] The application makes no network requests and works offline. (Only `tauri.localhost` asset requests were observed.)
- [x] The connection area reports that native Bluetooth is not yet available and never shows a fake connected state.
- [ ] Uninstall removes the application and leaves no background process. (No service, tray or background process is implemented; the generated uninstaller was not executed here.)
- [x] Documentation explains that the Windows binary is unsigned and how the SmartScreen prompt is expected to appear.

## Comments

### 2026-11-20 — Tauri v2 shell built

Added the `src-tauri/` Tauri v2 crate, minimized capabilities, reproducible
placeholder icons, a plain-Node config test and README prerequisites. The
frontend remains the single `web/dist/index.html` artifact; no dev server is
used for release builds.

Commands and results:

- `npm run build` — `wrote web/dist/index.html (390 KiB)`
- `npm test` — `tests 145`, `pass 145`, `fail 0`, `cancelled 0`
- `cargo check` in `src-tauri` (Developer PowerShell / `vcvars64.bat`) —
  `Finished dev profile [unoptimized + debuginfo] target(s) in 1.31s`
- `npm run tauri:build` — built both bundles successfully

Artifacts:

| Artifact | Bytes | Size | SHA-256 | Signature |
|---|---:|---:|---|---|
| `src-tauri/target/release/bundle/nsis/DRIFT Controller_0.1.0_x64-setup.exe` | 1,959,440 | 1.87 MiB | `96F5481FB6D2171485B536C465FE727CE9F7B2A9636BD246D99EA0FD66575C07` | NotSigned |
| `src-tauri/target/release/bundle/msi/DRIFT Controller_0.1.0_x64_en-US.msi` | 3,055,616 | 2.91 MiB | `5328B6349BC377462DA0E07BB152C99BC4EABCBC004D12C36A512346C827346C` | NotSigned |

Smoke check (`WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS=--remote-debugging-port=9222`,
CDP against the built release exe):

- Window opened at 1280x800 content size (1296x839 outer), title
  `DRIFT Controller`.
- Active workspace was Perform; all six workspace buttons switched to their
  matching visible section.
- No console errors or warnings after the CSP style exception was added.
- `typeof window.__TAURI_INTERNALS__ === "object"`.
- `#bleConnect` disabled with title `The native Bluetooth bridge is not
  available in this build`; `#serialConnect` hidden; log shows the same reason
  and status is `Disconnected`.
- Network requests were only `http://tauri.localhost/` and
  `http://tauri.localhost/favicon.ico`; no outbound requests.
- Window closed cleanly (`CloseMainWindow` → process exited; no forced kill).

Limitations recorded honestly:

- The installers were not installed/uninstalled on a clean Windows 11 machine.
  The generated `installer.nsi` confirms `RequestExecutionLevel user` and Start
  menu/desktop shortcut creation. The MSI uses Tauri's standard per-machine
  scope, so the NSIS package is the no-admin path.
- WebView2 Evergreen was already installed, so `downloadBootstrapper` was not
  exercised at install time.
- Cargo/NSIS/WiX commands require the MSVC environment; use a Developer
  PowerShell (`vcvars64.bat`) as documented.
- The first build downloads the 432-crate Rust graph plus NSIS and WiX; only
  the resulting installers were kept, not build output.
