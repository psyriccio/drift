# 09: Linux desktop support and packages

**What to build:** A Linux user can run the application as an AppImage or install it as a deb, connect over Bluetooth and use every workspace. The desktop webview renders the surface without layout regressions.

**Blocked by:** 07 Native Bluetooth bridge and Windows GATT backend.

**Status:** ready-for-agent

- [ ] The Linux backend implements the same bridge and is verified on a clean Ubuntu 22.04 and 24.04.
- [x] The AppImage runs without installation after marking it executable.
- [ ] The deb installs, appears in the application menu and uninstalls cleanly.
- [x] Required system libraries and BlueZ expectations are documented, including user and permission prerequisites.
- [x] All six workspaces are reviewed at desktop, tablet and phone widths under WebKitGTK, with CSS fallbacks where rendering differs.
- [ ] End-to-end control over native Bluetooth is demonstrated on Linux hardware.
- [x] Flatpak and Snap are not added.

## Comments

### 2026-11-20 — Linux AppImage and deb, headless WebKitGTK review (agent)

Built and packaged the same shell for Linux. No new Rust code path was needed:
`btleplug` 0.13.5 already selects its BlueZ backend on Linux, and it compiles
from the existing `Cargo.toml` without target gating. Only module doc comments
changed to state that Windows uses WinRT and Linux uses BlueZ. Firmware and the
protocol are untouched. Status stays `ready-for-agent` because no real BlueZ
adapter, instrument or desktop session was available.

**Environment.** Docker 29.2.1, clean `ubuntu:24.04`
(`sha256:9c7f200c07e3d4a03e7249d2c16bf66a51120fb876aa2242cf31451412543289`)
as the release build, clean `ubuntu:22.04.5` for the extra compile check. Node
24.22.3 (official tarball), Rust 1.100.0 stable with `rustfmt` and `clippy`,
WebKitGTK 2.52.6 on 24.04 and 2.50.4 on 22.04. The repository was mounted
read-only at `/repo` and copied to `/work` with `tar` excluding `node_modules`,
`src-tauri/target`, `.git`, `build-host`, `firmware` and `web/dist`; npm cache,
Cargo registry/git and `src-tauri/target` lived on named Docker volumes so they
were never committed.

Prerequisite packages in both containers:

```bash
apt-get update
apt-get install -y --no-install-recommends \
  build-essential pkg-config patchelf \
  libwebkit2gtk-4.1-dev libgtk-3-dev libsoup-3.0-dev \
  libjavascriptcoregtk-4.1-dev librsvg2-dev libdbus-1-dev \
  curl ca-certificates xz-utils file
```

**Commands, 24.04:**

```bash
npm ci
npm run build
npm test                       # 195/195 pass
npm run check:artifact         # 414 KiB artifact is self-contained
npm run check:rust:fmt
npm run check:rust:check
npm run check:rust:clippy      # -D warnings, clean
cargo test --manifest-path src-tauri/Cargo.toml --locked   # 10/10 pass
npm run tauri:build:linux
```

`npm run tauri:build:linux` rebuilds `web/dist` and runs
`tauri build --bundles appimage,deb`; the shared config keeps
`bundle.targets: ["nsis", "msi"]` for Windows. A new `bundle.linux` block sets
the deb section to `sound` / priority `optional` and disables AppImage media
framework bundling. The command produced exactly two packages, no RPM, Flatpak
or Snap.

**Commands, 22.04** (same prerequisites, Node and Rust; no bundling):

```bash
npm ci && npm run build && npm test   # 195/195 pass
npm run check:rust:fmt
npm run check:rust:check
npm run check:rust:clippy             # clean
cargo test --manifest-path src-tauri/Cargo.toml --locked   # 10/10 pass
```

**Artifacts** (written in the container and copied unchanged to the same
git-ignored paths in this worktree):

| Artifact | Bytes | Size | SHA-256 |
|---|---:|---:|---|
| `src-tauri/target/release/bundle/appimage/DRIFT Controller_0.1.0_amd64.AppImage` | 82,164,216 | 78.36 MiB | `BAB00E4C882FD4488F5B37F29577C3B30C6E7999C2FE5D27D89E99853CB2396C` |
| `src-tauri/target/release/bundle/deb/DRIFT Controller_0.1.0_amd64.deb` | 3,605,386 | 3.44 MiB | `7235F5CC7F3739756E1480E1C1079C136B08FB27872CCF67E1F8D1C420545360` |

**Deb validation.** `dpkg-deb -I` reports `Package: drift-controller`,
`Version: 0.1.0`, `Architecture: amd64`, `Section: sound`,
`Priority: optional`, `Depends: libwebkit2gtk-4.1-0, libgtk-3-0`.
`dpkg-deb -c` lists exactly:

```text
usr/bin/drift-controller                                   13,536,416 bytes
usr/share/applications/DRIFT Controller.desktop               238 bytes
usr/share/icons/hicolor/32x32/apps/drift-controller.png       942 bytes
usr/share/icons/hicolor/128x128/apps/drift-controller.png   2,912 bytes
usr/share/icons/hicolor/256x256@2/apps/drift-controller.png 5,509 bytes
```

The desktop entry is `Name=DRIFT Controller`, `Exec=drift-controller`,
`Icon=drift-controller`, `Terminal=false`,
`Categories=AudioVideo;Audio;Music;`. There is no licence or notice file in the
package yet; that belongs to ticket 13.

**AppImage validation.** `--appimage-extract` exits 0 and produces `AppRun`,
`AppRun.wrapped`, the desktop entry and icon links, and
`usr/bin/drift-controller` (13,568,417 bytes, ELF 64-bit x86-64). The desktop
entry is the same as the deb's. In a second container started with
`--device /dev/fuse --cap-add SYS_ADMIN`, plain execution after `chmod +x`
mounted the image at `/tmp/.mount_DRIFT...` and opened a 1280x800 window titled
`DRIFT Controller`, so the no-install AppImage path is verified. The AppRun GTK
hook logged "No suitable fusermount binary found on the $PATH" but the image
mounted and ran regardless.

**Deb install/uninstall check.** In a disposable root container,
`dpkg -i` installed the package, `/usr/bin/drift-controller` and the desktop
entry appeared, and `dpkg -r drift-controller` removed the binary, desktop
entry and icons. This is a root-filesystem check only; no desktop session, menu
refresh or graphical package manager was involved.

**Headless WebKitGTK review.** The AppImage ran under Xvfb 1280x800 with
ImageMagick screenshots and Tesseract OCR. The window was `DRIFT Controller`,
1280x800, and the six navigation entries were present. Clicking each entry
switched to Perform, Sequencer, Sound, FX & Mod, Scenes and Diagnostics; each
screenshot contained that workspace heading and its expected content (for
example "Lane selector" and "Clear lane" in Sequencer, "Delay idle / Reverb
idle" in FX & Mod, "Factory browser" in Scenes, "Diagnostics summary" in
Diagnostics). The same six-workspace pass was repeated at 1024x800, 960x800
(the configured minimum width is 960) and 390x800. The 390 layout reflows the
navigation into a 3x2 grid and stacks the transport bar; no clipping, overflow
or missing content was visible, so no CSS fallback was needed. Reaching 390
required a direct X resize because the production window minimum is 960x640.
The only console output was `libEGL warning: DRI3 error` from software
rendering under Xvfb; no application errors.

**Windows regression check.** `npm run tauri:build` still succeeds with the
unchanged Windows target list: NSIS
`DRIFT Controller_0.1.0_x64-setup.exe` 2,166,547 bytes and MSI
`DRIFT Controller_0.1.0_x64_en-US.msi` 3,350,528 bytes.

**Files changed.** `package.json` (`tauri:build:linux`),
`src-tauri/tauri.conf.json` (`bundle.linux`), `README.md` (Linux section,
continuous-integration text, corrected stale native-Bluetooth paragraph),
`.github/workflows/ci.yml` (`libdbus-1-dev`, new `linux-bundles` job),
`tests/app/linux-packaging.test.mjs` (5 tests: exact bundle command, Linux
config, no Flatpak/Snap, btleplug not Windows-gated, README coverage),
`tests/app/ci.test.mjs` (libdbus dependency and Linux bundle job),
`src-tauri/src/ble/btleplug.rs` and `src-tauri/src/ble/manager.rs` (comments
only). `npm test` is 195/195 on Windows and on both Ubuntu containers.

**Remaining human steps.**

1. On a real Ubuntu 22.04 or 24.04 desktop, install the deb, confirm "DRIFT
   Controller" appears in the application menu and launches, then remove it
   with `sudo apt remove drift-controller` and confirm no menu entry remains.
2. Run the AppImage on a real desktop (chmod +x, then launch; install
   `libfuse2t64` or use `--appimage-extract-and-run` if FUSE 2 is absent).
3. With BlueZ running and a powered DRIFT instrument in range, scan, connect,
   confirm HELLO/State, drive transport, a macro, the keyboard and a lane edit,
   drop the link, reconnect and disconnect. This closes the backend-verified
   and Bluetooth end-to-end boxes.
4. Optionally repeat the bundle build on Ubuntu 22.04; only compilation, tests
   and clippy were checked there.
5. Package licence and notice files remain ticket 13.
