# 13: Apache-2.0 licensing, notices and legal surface

**What to build:** The project is legally complete as an Apache-2.0 open-source release: the repository carries the licence and notice files, the installed application exposes them, and CI keeps the notice file honest.

**Blocked by:** 12 Protocol compatibility and About.

**Status:** done

- [x] The repository root carries the Apache-2.0 licence text and a notice file covering firmware, surface and application.
- [x] The Windows installer shows the licence before installation.
- [x] About shows the licence and the third-party notices.
- [x] CI regenerates the dependency licence inventory for Rust and npm and fails when it diverges from the notice file.
- [x] The notice names the actual third-party components, including ESP-IDF, NimBLE, FreeRTOS, Tauri, the bundler and the DOM test harness.
- [x] The README states the hearing-safety and no-warranty position.
- [x] Documentation notes that the project name is not covered by the software licence.
- [x] Contributions are accepted under Apache-2.0 without an additional agreement.

## Comments

### 2026-11-20 — implementation and verification

**Added or changed**

- `LICENSE`: full Apache License 2.0 text with `Copyright 2026 DRIFT` in the
  appendix.
- `NOTICE`: project name, copyright, Apache-2.0 identity, explicit firmware
  components (ESP-IDF 6.1.0, NimBLE, FreeRTOS), runtime/build components
  (Tauri, btleplug, esbuild, happy-dom), and the project-name carve-out.
- `THIRD_PARTY_NOTICES.md`: generated inventory of 48 npm packages and 277
  Rust crates, sorted by ecosystem, name and version.
- `tools/license-inventory.mjs`: regenerates the inventory from
  `package-lock.json` and `cargo metadata --locked --filter-platform` for the
  Windows, Linux and Android target triples. `--check` reports added/removed
  lines and exits 1 on drift. It also checks that NOTICE keeps the required
  firmware/runtime names and that the files exist.
- `package.json`: `licenses` and `check:licenses` scripts, plus
  `"license": "Apache-2.0"`.
- `src-tauri/Cargo.toml`: `license = "Apache-2.0"`.
- `src-tauri/tauri.conf.json`: `bundle.licenseFile = "../LICENSE"`,
  `bundle.license = "Apache-2.0"`, and deb `files` mappings for
  `/usr/share/doc/drift-controller/{copyright,NOTICE,THIRD_PARTY_NOTICES.md}`.
- `tools/build-web.mjs`: injects the root LICENSE, NOTICE and
  THIRD_PARTY_NOTICES text at build time.
- `web/src/app/legal.js`, `web/src/app/about.js`, `web/src/app/session.js`,
  `web/index.html`: scrollable licence and notices blocks inside the existing
  About dialog.
- `README.md`: hearing-safety, no-warranty, licence, contribution and
  project-name sections; installer/deb notes; CI command list.
- `CONTRIBUTING.md`: contributions accepted under Apache-2.0 without an
  additional agreement.
- `.github/workflows/ci.yml`: a `licences` job that installs Rust, caches the
  cargo registry, runs `cargo fetch --locked`, and runs
  `npm run check:licenses`.
- `tests/app/licensing.test.mjs`: new licence/notice/inventory/installer/CI/
  README tests, including a deliberate inventory mismatch. `tests/web/page.test.mjs`
  now also asserts the embedded licence identity, copyright, named components
  and the bounded scrolling legal block.

**Evidence**

- `npm test` → **235/235 pass, 0 fail** (66.6 s). This includes the new
  licensing suite and the extended About suite.
- `npm run build` → wrote `web/dist/index.html` (465 KiB);
  `npm run check:artifact` → self-contained (465 KiB).
- `npm run check:licenses` → `licence inventory check passed:
  THIRD_PARTY_NOTICES.md matches the lockfiles (48 npm packages, 277 Rust
  crates)`.
- `CARGO_NET_OFFLINE=true node tools/license-inventory.mjs --check` → passed,
  proving the check works offline on a warm cargo cache.
- `node --test tests/app/licensing.test.mjs` → 10/10 pass, including the
  deliberate mismatch case, which fails with exit 1 and the diff summary
  `lines only in the committed file: 1` / `lines only in the generated
  inventory: 1`.
- `npm run check:rust:fmt`, `check:rust:check`, `check:rust:clippy` → passed;
  `cargo test --manifest-path src-tauri/Cargo.toml --locked` → 13/13 pass.
- `npm run tauri:build` → NSIS
  `DRIFT Controller_0.1.0_x64-setup.exe` (2.08 MiB) and MSI
  `DRIFT Controller_0.1.0_x64_en-US.msi` (3.22 MiB).
- Generated `src-tauri/target/release/nsis/x64/installer.nsi` contains
  `!define LICENSE "...\nsis\x64\license_file"` (line 41),
  `; 2. License Page (if defined)` (line 167) and
  `!insertmacro MUI_PAGE_LICENSE "${LICENSE}"` (line 170). The copied
  `license_file` begins with the Apache License text and contains
  `Copyright 2026 DRIFT`.
- The MSI build generated `wix/x64/main.wxs` with
  `WixVariable Id="WixUILicenseRtf" Value="...\wix\LICENSE.rtf"`, and
  `LICENSE.rtf` contains the same licence text.

**Open / human steps**

- Legal review of the notice wording, third-party licence obligations and
  brand policy is out of scope; the repository records engineering choices,
  not legal advice.
- The Linux deb was configured and schema/test-checked but not built on this
  Windows machine. Tauri's deb bundler does not consume `bundle.licenseFile`
  itself, so the licence and notices are added through
  `bundle.linux.deb.files`; the CI `linux-bundles` job builds that package.
- No firmware behaviour, protocol, Scene schema or parameter identifiers were
  changed by this ticket.

