# 14: Release pipeline and artifacts

**What to build:** One release tag produces a complete, checksummed set of artifacts for the instrument and its controller, with notes that state exactly which versions go together. An application-only fix can ship without a firmware release.

**Blocked by:** 06 CI gate for artifact and shell; 09 Linux desktop support and packages; 11 Android GATT bridge and lifecycle; 13 Apache-2.0 licensing, notices and legal surface.

**Status:** ready-for-agent

- [ ] A firmware release tag builds Windows installers, Linux AppImage and deb, an Android APK, the browser archive, the firmware image and a checksum file.
- [ ] An application-only tag builds the application and browser artifacts only, leaving firmware unchanged.
- [x] Release notes state application, firmware, protocol and Scene-schema versions and their compatibility.
- [ ] The browser artifact is deployed to the project Pages site and attached to the release as an archive.
- [x] Artifact names include product, application version, platform and architecture.
- [x] Binary artifacts exist only as release assets and are absent from version control.
- [x] Android signing material comes from secrets and no keystore is committed.
- [x] The release can be reproduced from the tag with the documented commands.

## Comments

**2026-11-20 — release pipeline implemented and locally verified.**

### What was added

- `.github/workflows/release.yml` — tag gate, browser archive + Pages upload, Windows NSIS/MSI, Linux AppImage/deb, signed Android APK, paired-tag firmware build in `espressif/idf:v6.1` (PlatformIO installs the exact 6.1.0 framework), assemble/checksum/notes, GitHub release, Pages deploy.
- `tools/release/version.mjs` — single tag parser and version reader. Reads `firmware/CMakeLists.txt` `PROJECT_VER`, `drift_protocol.h`, `scene.h`, `web/src/app/version.js`; validates the compiled copies in `package.json`, `tauri.conf.json`, `web/src/core/protocol.js` and `web/src/core/scene.js`; derives and checks the Tauri Android `versionCode`.
- `tools/release/artifacts.mjs` — canonical names, artifact discovery, firmware image merge, browser archive/site, release notes, manifest, SHA-256 checksums.
- `tools/release/{resolve-tag,collect-artifacts,assemble-release}.mjs` — CLIs. `assemble-release` supports `--app-only`, `--dry-run`, `--from-existing`, `--artifacts-dir`, `--allow-debug-apk`.
- `tools/release/{zip,mini-yaml}.mjs` — dependency-free deterministic ZIP writer and workflow YAML reader.
- `tests/app/release.test.mjs` — 19 tests (tag matrix, source matrix, artifact sets, names, checksums, notes, firmware offsets, dry-run, workflow structure, secrets, ignore rules, README).
- `package.json` scripts `release:resolve`, `release:collect`, `release:assemble`; `.gitignore` now ignores `release/` and `dist-release/`.
- README "Release engineering": tag rules, version-source table, workflow/artifact names, local reproduction, Pages secure-context rationale, Android secret names.

### Tag rules implemented

- Paired: `v<firmware>` (semantic version, optional `-pre.release` suffix).
- Application-only: `v<firmware>-app.<application>`; the final `-app.` marker splits the two semantic versions, so `v0.26.0-rc.1-app.0.2.0` is valid.
- `+build` metadata is rejected in tags. A paired firmware pre-release may not start with `app.`.
- The tag must equal the checked-out tree: firmware part = `PROJECT_VER`; application part = `APP_VERSION` (on a paired tag the tree's app version is used).

### Verification run

- `npm test` — **254/254 pass** (235 previous + 19 new). `npm run check:licenses` passes (48 npm packages, 277 Rust crates).
- `npm run build` writes `web/dist/index.html` (465 KiB); `npm run check:artifact` passes.
- Rust: `check:rust:fmt`, `check:rust:check`, `check:rust:clippy -D warnings` all pass; `cargo test` 13/13 pass.
- YAML: both workflows parse with the repository's `parseYaml` test reader and with PyYAML 6.0.3. The release test asserts jobs, triggers, least-privilege permissions, every `npm run` script exists, the release job waits on all builds, and the Pages job deploys the staged site. Actions are pinned to the current majors: `checkout@v7`, `setup-node@v7`, `upload-artifact@v7`, `download-artifact@v8`, `upload-pages-artifact@v5`, `deploy-pages@v5`, `setup-java@v6`, `setup-android@v4`, `rust-toolchain@stable`, `rust-cache@v2`.

### Local sample releases (existing artifacts; no GitHub)

```powershell
npm run release:assemble -- --tag v0.25.0 --from-existing --out release/v0.25.0 --allow-debug-apk
npm run release:assemble -- --tag v0.25.0-app.0.1.0 --from-existing --out release/v0.25.0-app.0.1.0 --allow-debug-apk
npm run release:assemble -- --tag v0.25.0 --from-existing --dry-run --allow-debug-apk
```

`release/v0.25.0` contains the Windows NSIS+MSI, Linux AppImage+deb, Android APK, browser zip, merged + application firmware images, `release-notes.md`, `manifest.json`, `SHA256SUMS`. `release/v0.25.0-app.0.1.0` is the same application set without firmware, and its manifest records `firmware` as skipped. The local APK is the debug universal build, so both samples carry the honest `Sample warnings` line; CI refuses that file and requires the signed release APK.

Paired sample `SHA256SUMS`:

```text
7637ea6a54333be34b0c94e285b666b1e3ab3721735bb272a5e7ffec63b63172  DRIFT-Controller-0.1.0-android-universal.apk
ec37ac3aea1d705b473651362b124f8caa57ed5613da490e2f84a683f0bd8bfd  DRIFT-Controller-0.1.0-browser-any.zip
bab00e4c882fd4488f5b37f29577c3b30c6e7999c2fe5d27d89e99853cb2396c  DRIFT-Controller-0.1.0-linux-x86_64.AppImage
7235f5cc7f3739756e1480e1c1079c136b08fb27872ccf67e1f8d1c420545360  DRIFT-Controller-0.1.0-linux-x86_64.deb
a496547cf09a9c72cc375db8a70554fd88b7786cefa229e7ea0d299e1d636247  DRIFT-Controller-0.1.0-windows-x64-setup.exe
870d91b697e9b8976c4fe0730c13d4e0893bfce1408176d1b860dba77b979cde  DRIFT-Controller-0.1.0-windows-x64.msi
56416603544edd3530d79c6130eeabdbce626693c28b1480fbca14a314f35166  DRIFT-firmware-0.25.0-esp32s3-full.bin
3c17436dd55b99c1cd377b49272fbfefea4271855689df6612503e5e04c1aca6  DRIFT-firmware-0.25.0-esp32s3.bin
f61f375b456ece5a65d3aa1a2529efc8b72e000d3eff6188e5035182b377770a  manifest.json
5890eabd1ac655ef99849c1dd5c12b32a1d4ab72806f383afb2f8d5c9d023119  release-notes.md
```

The merged image is the real PlatformIO output from `firmware/.pio/build/esp32s3` (bootloader at `0x0`, partition table at `0x8000`, application at `0x90000`), not a tag build. The application image preserves NVS; the full image overwrites the NVS range, which the notes state.

### Remaining human/CI steps (why the first, second and fourth criteria stay open)

1. Configure the repository: **Settings > Pages > Build and deployment > GitHub Actions**, and allow tag deployments in the `github-pages` environment.
2. Add the four secrets: `DRIFT_ANDROID_KEYSTORE_BASE64`, `DRIFT_ANDROID_KEYSTORE_PASSWORD`, `DRIFT_ANDROID_KEY_ALIAS`, `DRIFT_ANDROID_KEY_PASSWORD`.
3. Push a real tag (`v0.25.0` for paired, `v0.25.0-app.<next-app>` for app-only) and confirm the first `Release` run. This verifies the actual tag-triggered builds, the signed APK, the GitHub release assets and the Pages deployment. No real release was executed here.
4. The firmware job uses `espressif/idf:v6.1`. Docker Hub currently has no `v6.1.0` tag; `v6.1` is the matching release line, and PlatformIO installs the exact `framework-espidf@4.60100.0` (ESP-IDF 6.1.0) inside the container. Verified from the local framework's `version.txt` and `esp_idf_version.h`; if Docker Hub publishes a `v6.1.0` tag later, update only the image line in `release.yml`.
5. After the run, inspect the release assets and `SHA256SUMS`, and open the Pages URL to confirm the browser surface loads over HTTPS.
