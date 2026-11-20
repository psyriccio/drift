# 15: Hardware smoke, soak and release acceptance

**What to build:** The release candidate is accepted only after the parts automation cannot cover are verified on real hardware on every supported platform.

**Blocked by:** 14 Release pipeline and artifacts.

**Status:** ready-for-human

- [ ] A per-platform checklist is executed and recorded: install, launch, scan, device selection, connect, hello, 5 Hz telemetry, transport, macros, keyboard, lane edit, factory Scene, user slot, volatile save and recall, JSON export and import, reconnect and link loss.
- [ ] A thirty-minute soak per platform shows no memory growth, no UI stall and no effect on instrument audio.
- [ ] Screenshots of all six workspaces at desktop, tablet and phone widths are reviewed against the browser build and show no regressions. (Linux WebKitGTK sweep at 1280/1024/960/390 and the Android phone sweep exist; a Windows WebView2 width sweep is still missing.)
- [x] Release notes match the actual artifacts, versions and checksums.
- [x] Checksums are verified after download.
- [x] Known limitations are documented: unsigned Windows build, Bluetooth-only control transport in the application, no automatic updates, no macOS or iOS.

## Comments

2026-11-20 (automated evidence): the local paired sample release under the
git-ignored `release/v0.25.0/` contains the NSIS and MSI installers, the Linux
AppImage and deb, the universal Android APK, the browser archive, the
application and merged ESP32-S3 firmware images, `release-notes.md`,
`manifest.json` and `SHA256SUMS`. Recomputing SHA-256 over all ten listed files
produced **zero mismatches**, and `manifest.json` lists the same names, byte
sizes and hashes as `release-notes.md`. The notes state application 0.1.0,
firmware 0.25.0, protocol 23, STATE schema 19 and Scene schema 1.1 with an
explicit compatibility statement. The APK in this sample is debug-signed and
is labelled as a sample warning; the release workflow refuses that state.

README now has a "Known limitations" section covering the unsigned Windows
build, Bluetooth-only application transport, no automatic updates, no macOS or
iOS, APK-only Android distribution, and no telemetry.

The remaining work is hardware acceptance: every item needs a powered DRIFT
instrument, a working Bluetooth adapter, and for Android at least two phones
across API 26-30 and API 31+. It is not possible to execute or fake it in this
environment.

### Per-platform checklist to record

For Windows, Linux and Android, in the release build:

1. Install from the release artifact and launch; confirm version and workspace.
2. Scan, select the instrument explicitly when several are present, connect,
   and confirm HELLO plus live telemetry at roughly 5 Hz.
3. Exercise Play/Stop, tempo, metronome, variation, Master Volume, Panic, the
   six macros, the note keyboard and one lane edit.
4. Load a factory Scene, save and recall a user slot, save and recall a
   volatile Scene, then export and import the JSON archive with progress and a
   deliberate abort.
5. Drop the link; record the single disconnected message, that values stop
   looking live and that instrument audio continues. Reconnect and confirm
   State and lanes refresh. Disconnect manually and confirm no warning and no
   Stop frame.
6. Run for thirty minutes while playing and editing; record heap/RSS, UI
   responsiveness and instrument audio.
7. Capture all six workspaces at desktop, tablet and phone widths and compare
   with the browser build.

Record platform version, adapter, firmware/protocol versions and observed
results in this ticket.

2026-11-20 (partial hardware evidence): the user confirmed that both the
Windows application and the Android application connect and control the
instrument after the Android outbound-IPC fix. The Android device was a Redmi
Note 10S (M2101K7BL, Android 13 / SDK 33, MIUI 14); the Android log showed
GATT connect, MTU 128, service discovery, State notification subscription and
HELLO (protocol 23, firmware 0.25.0). This covers install, launch, scan,
connection, HELLO and basic control on one Windows machine and one Android
phone. The remaining checklist items (Scene save/recall/archive, link loss and
reconnect, a second Android device across API 26-30, the 30-minute soak and
the release-signed APK) still need to be executed and recorded.
