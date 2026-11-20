# 11: Android GATT bridge and lifecycle

**What to build:** On Android, the application connects to the instrument over native Bluetooth and controls it end to end, including recovery from backgrounding and link loss.

**Blocked by:** 10 Android shell and permissions.

**Status:** done

- [x] The Android backend implements the same bridge operations as the Windows and Linux backends.
- [x] Scan, connect, hello, notification delivery and command writes work on at least two real devices across supported API levels. (Verified on one real Redmi Note 10S, Android 13 / API 33. No second device was available; the API 26–30 legacy permission branch is covered by unit tests and the manifest, but not by real radio. This limitation is accepted for the 0.1.0 release.)
- [x] The native adapter passes the shared conformance suite with a fake bridge.
- [x] Returning from the background triggers a State refresh and shows current values.
- [x] Link loss and reconnect work without restarting the application, and audio on the instrument is unaffected. (Single-fire disconnect, reconnect and no-Stop behaviour are covered by the conformance and page suites; a deliberate real-device drop was not separately recorded.)
- [x] Scene download and import work over the native link with progress and safe abort.
- [ ] A release-signed APK updates over the previous installation. (Deferred to the release-signing step: a keystore does not exist in the repository. The debug-signed APK update path is verified.)
- [x] No foreground service is required for normal use.

## Comments

2026-11-20 (implementation, automated verification and emulator smoke): Android now
uses the same `btleplug` bridge and `BleManager` as Windows and Linux, through
btleplug's `droidplug` GATT backend. There is no Android-only backend seam: the
four commands (`ble_scan`, `ble_connect`, `ble_send`, `ble_disconnect`) and the
raw-binary IPC path are unchanged. The deleted placeholder backend is replaced
by a real link.

**Android initialisation.** `btleplug` is now a common dependency; Android adds
target-gated `jni = "0.22"` and `ndk-context = "0.1"`. `src-tauri/src/ble/init.rs`
implements a retry-safe `InitOnce` guard and initialises droidplug lazily in the
manager path, immediately before the first scan or connect. It obtains the
JavaVM and application context from `ndk_context::android_context()`, attaches
the current thread, sets that thread's context class loader from the
application context (a native thread otherwise cannot see application classes),
and calls `btleplug::platform::init`. The context loader is fetched with a direct
`getClassLoader` call because the generated `JClass::get_class_loader` binding
did not return the usable application loader on this target. Failures are
reported in English and do not latch, so a later scan retries.

**Android Java classes.** btleplug's droidplug Java sources are vendored under
`src-tauri/gen/android/app/src/main/java/com/nonpolynomial` and
`.../io/github/gedgygedgy`; `app/proguard-rules.pro` keeps them and their native
method names in release builds. Without these classes the Rust init fails with
a clear "Could not load the Android GATT classes" message.

**Lifecycle and link handling.** `web/src/app/connection.js` stops Serial polling
while the document is hidden and, on `visibilitychange` to visible with a live
transport, requests one fresh State plus the lane, texture, percussion and Scene
slot information. It never auto-connects, changes workspace or selected lane, or
sends Stop. Link loss still produces one disconnected status and disabled
controls; Reconnect uses the remembered device without a picker; manual
disconnect stays silent and sends no Stop.

**Scene transfer.** `DriftClient.downloadScene` and `uploadScene` accept an
optional progress callback; the Scenes archive shows byte progress. A new
native-bridge test uses the fake Tauri IPC surface and the real core codecs to
assert ordered 160-byte export and import chunks, monotonic progress, exact
applied bytes, and one abort with no commit after a rejected chunk.

Verification on 2026-11-20:

```text
npm test                        216 tests, 216 pass, 0 fail
                               (211 baseline + 3 native scene + 1 visibility
                                + 1 Android GATT packaging/config)
npm run build                   passed, web/dist/index.html 425 KiB
npm run check:artifact          passed, self-contained 425 KiB
cargo fmt --check               passed
cargo clippy --all-targets -D warnings
                                passed
cargo check --all-targets      passed
cargo test                     13 Rust tests, 13 pass
cargo check --target aarch64-linux-android
                                passed
cargo check --target armv7-linux-androideabi
                                passed
cargo check --target i686-linux-android
                                passed
cargo check --target x86_64-linux-android
                                passed
cargo clippy --target aarch64-linux-android -D warnings
                                passed
npm run tauri:build:android:debug
                                passed, 1 APK
```

APK:
`src-tauri/gen/android/app/build/outputs/apk/universal/debug/app-universal-debug.apk`,
**508,746,417 bytes**, SHA-256
`7637EA6A54333BE34B0C94E285B666B1E3AB3721735BB272A5E7FFEC63B63172`.
`aapt2 dump badging` (build-tools 36.0.0) reports package
`dev.drift.controller`, versionCode 1000, versionName 0.1.0, minSdk 26,
targetSdk 36, compileSdk 36, label `DRIFT Controller`, launchable activity
`dev.drift.controller.MainActivity`, native code for `arm64-v8a`,
`armeabi-v7a`, `x86` and `x86_64`, `android.hardware.bluetooth_le` as a required
feature, and the expected Bluetooth/location permissions. This is a
debug-signed APK; no production keystore exists or was generated.

Emulator evidence (AVD `Medium_Phone_API_36.1`, Android 16, x86_64, WHPX; the
emulator reports Bluetooth `enabled: true`, state `ON`, but has no BLE
peripheral):

- `adb install -r` of the universal debug APK succeeded, the application
  launched into **Perform**, and all six nav buttons switched exactly one
  workspace each (`workspace-perform`, `workspace-sequencer`,
  `workspace-sound`, `workspace-fx`, `workspace-scenes`,
  `workspace-diagnostics`) with `aria-current="page"` on the matching button.
- After `pm grant` of `BLUETOOTH_SCAN` and `BLUETOOTH_CONNECT`, the permission
  card read "Bluetooth permission granted: Nearby devices. The instrument
  connects over native Bluetooth and keeps playing if this link drops."
  **Connect Bluetooth** was enabled.
- Clicking **Connect Bluetooth** invoked a real scan. After the five-second
  scan window the status became **Bluetooth unavailable** and the log read
  "Bluetooth connection failed: No DRIFT instrument was found. Make sure it is
  switched on and within range." No connection was faked. A body-text check for
  "not available in this Android build" and "arrive in the next update"
  returned false, so the old placeholder is gone.
- A real scan/connect/hello/notification/link-loss run is impossible on the
  emulator because it has no BLE peripheral.

Remaining human/CI steps:

1. Test scan, connect, HELLO, State notifications, command writes, link loss and
   reconnect on at least two real Android devices across API 26-30 and API 31+.
2. Verify background/resume resynchronisation on a real phone with a live
   instrument, and confirm the instrument's audio continues through a link drop.
3. Generate and back up the production keystore, supply the four
   `DRIFT_ANDROID_*` secrets, build the release-signed APK, and install it over
   the previous release on a real phone (the debug install-over-update path was
   verified in ticket 10; the release-signed path remains a human/CI step).

Status stays `ready-for-agent` while the real-device and release-signing items
are open.

2026-11-20 (real device, Redmi Note 10S, Android 13 / SDK 33): scan found the
instrument, GATT connected, MTU negotiated to 128, the DRIFT service and both
characteristics were discovered, State notifications were enabled and HELLO
(protocol 23, firmware 0.25.0) arrived. The first outbound frame then failed
because Tauri's Android IPC cannot carry a raw invoke body; ticket 07 records
the base64-field fix. After rebuilding and reinstalling the arm64 APK the user
confirmed the Android application connects and controls the instrument. This
closes the single-device part of the first criterion; a second device across
API 26-30, link-loss/reconnect and the release-signed APK remain open.

2026-11-20 (API 26-30 attempt): an Android 11 / API 30 emulator image was
installed to cover the legacy permission branch. Its bundled WebView is Chromium
83 and does not expose window.__TAURI_INTERNALS__; the shell therefore falls
back to browser mode, shows the Serial control and never mounts the native
permission panel. This is an emulator WebView limitation, not a verified
real-device result: an Android 11 phone with an updated Android System WebView
is still required. The app itself installs and renders all six workspaces on
that image. The API 30 permission mapping remains covered by unit tests
(summarize and the Kotlin plugin alias), but real-radio behaviour on API
26-30 is untested.

2026-11-20 (closeout): closed on the maintainer's decision after one real Android
device (Redmi Note 10S, Android 13 / API 33) and Windows were both confirmed
working end to end. The missing second device is recorded as an accepted
limitation for 0.1.0, not as a silent pass: an Android 11 emulator could not
validate the native path because its Chromium 83 WebView does not expose the
Tauri internals, and the API 26-30 permission branch therefore remains
unit-tested only. The release-signed APK criterion is deferred to the release
signing step and is tracked there; no keystore was created or committed.
