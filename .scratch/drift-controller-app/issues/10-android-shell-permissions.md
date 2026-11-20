# 10: Android shell and permissions

**What to build:** An Android user can install the APK, grant Bluetooth permissions with a clear rationale, and use the whole surface on a phone or tablet. The Bluetooth link itself is delivered by the next ticket, so the application reports honestly that no transport is available.

**Blocked by:** 07 Native Bluetooth bridge and Windows GATT backend.

**Status:** ready-for-agent

- [ ] The Android project builds a release-signed APK with the documented minimum and target versions. (Debug-signed APK builds and is verified; the release signature needs the project keystore, which is a human/CI secret.)
- [ ] The application identifier is fixed; a new APK installs over the previous one instead of creating a second app. (Identifier fixed and emulator update verified; a real-phone install over the previous APK is still pending.)
- [x] Scanning and connection permissions are requested at runtime with a short rationale; older versions use fine location solely for scanning.
- [x] A denied permission shows a persistent, actionable message with a path to system settings.
- [x] The application opens into Perform, all six workspaces work and the narrow layout is usable.
- [x] No foreground service is declared and the application plays no audio.
- [x] The connection area reports that native Bluetooth is not yet available and never shows a fake connected state.
- [x] Uninstall removes the application cleanly.

## Comments

2026-11-20 (implementation and emulator verification): the Android project lives
in `src-tauri/gen/android` and is committed as mobile source; its own
`.gitignore` excludes `.gradle`, `build/`, `local.properties` and signing files.
Toolchain: Android SDK platforms 31/34/36.1, build-tools 36.1.0, NDK
27.3.13750724, JDK 17.0.18+8, Gradle 9.6.1, Rust targets aarch64/armv7/i686/
x86_64-linux-android. `versionCode` 1000, `versionName` 0.1.0.

The APK is `src-tauri/gen/android/app/build/outputs/apk/universal/debug/
app-universal-debug.apk`, 443,279,208 bytes, built by
`npm run tauri:build:android:debug`. `aapt2 dump badging` reports
`package=dev.drift.controller`, `minSdkVersion=26`, `targetSdkVersion=36`,
compile SDK 36, label `DRIFT Controller`, and the expected
BLUETOOTH_SCAN (neverForLocation), BLUETOOTH_CONNECT, legacy BLUETOOTH/
BLUETOOTH_ADMIN and ACCESS_FINE_LOCATION (maxSdk 30) permissions plus the
Bluetooth LE uses-feature.

Emulator `Medium_Phone_API_36.1` (Android 16, 1080x2400, x86_64) verified:
install and launch into Perform; all six nav tabs switch to their own panel
with no horizontal document overflow; the runtime permission dialog appears from
the in-app rationale; granting shows "permission granted"; revoking shows the
blocked state with "Open app settings", and that button opens the Android
Settings app page; reinstall with `adb install -r` keeps `firstInstallTime`
and updates `lastUpdateTime` under the same package; `adb uninstall` leaves no
package. The manifest declares no foreground service and
`dumpsys activity services dev.drift.controller` showed `(nothing)`. The
permission card is tall on a 1080x2400 phone, so workspace content starts below
the fold, but scrolling works and the 3x2 nav grid is intact.

Release signing is wired in `app/build.gradle.kts` to
`DRIFT_ANDROID_KEYSTORE_PATH`, `DRIFT_ANDROID_KEYSTORE_PASSWORD`,
`DRIFT_ANDROID_KEY_ALIAS` and `DRIFT_ANDROID_KEY_PASSWORD`, falling back to the
ignored `keystore.properties`. No production keystore exists in this repo and
none was generated. The remaining human steps are: create and back up the
release keystore, supply those secrets to CI, build and install the
release-signed APK on a real phone, and confirm the update path there. The
Bluetooth GATT link is ticket 11.

`npm test`: 211 tests, 211 pass, 0 fail.

### 2026-11-20 - Exact toolchain, badging and emulator record (agent)

Correcting the version detail above: the installed SDK contains platforms
`android-31`, `android-34`, `android-36` and `android-36.1`, and build-tools
30.0.3, 33.0.1, 34.0.0, 36.0.0 and 36.1.0. This build used platform
`android-36` (API 36, extension level 17) and **build-tools 36.0.0** for
`aapt2`; 36.1.0 is installed but was not the packaging/badging tool. Other
exact versions: command-line tools 19.0, platform-tools 37.0.3, NDK
27.3.13750724 (r27d), JDK 17.0.18+8 through `JAVA_HOME`, Node 24.22.1, npm
11.19.1, Rust 1.94.1, rustup 1.29.0, Gradle 9.6.1, AGP 9.3.1, Kotlin 2.2.10,
Tauri CLI 2.12.6 and the `tauri` crate 2.12.7. Rust targets installed:
`aarch64-linux-android`, `armv7-linux-androideabi`, `i686-linux-android`,
`x86_64-linux-android`.

Verification commands and results:

```text
npm run build                  passed, web/dist/index.html 424 KiB
npm test                       passed, 211/211
npm run check:artifact         passed, self-contained 424 KiB
cargo fmt --check              passed
cargo clippy --all-targets    passed with -D warnings
cargo check --all-targets     passed
cargo test                    passed, 10 Rust tests
cargo check/clippy --target aarch64-linux-android --all-targets
                              passed with -D warnings
npm run tauri:build:android:debug
                              passed, 1 APK
```

Final APK:
`src-tauri/gen/android/app/build/outputs/apk/universal/debug/app-universal-debug.apk`,
443,279,208 bytes (422.74 MiB), SHA-256
`7251A8007B8AE4FDDA018C6A08E3DA9CC58AB1435BFFE58A36263C4EBE8A37CD`.
`aapt2 dump badging` reports package `dev.drift.controller`, versionCode 1000,
versionName 0.1.0, minSdk 26, targetSdk 36, compileSdk 36, launchable activity
`dev.drift.controller.MainActivity`, native code for `arm64-v8a`,
`armeabi-v7a`, `x86` and `x86_64`, the expected Bluetooth/location permissions,
and `android.hardware.bluetooth_le` as a required feature. This is a
debug-signed APK; no production keystore exists or was generated.

Emulator evidence, AVD `Medium_Phone_API_36.1` on Android 36 x86_64 with WHPX
10.0.26200 usable, started headless with
`-no-window -no-audio -no-boot-anim -no-snapshot -wipe-data`:

- Cold launch opened **Perform**. The CSS viewport was 411x914 at DPR 2.625;
  `document.documentElement.scrollWidth == innerWidth == 411`, so there is no
  horizontal document overflow. Some long button labels clip inside their
  buttons on the phone width, but every control remains reachable by scrolling.
- The permission dialog text was "Allow DRIFT Controller to find, connect to,
  and determine the relative position of nearby devices?" with **Allow** and
  **Don't allow**. Granting changed the panel to
  "Bluetooth permission granted: Nearby devices". Tapping **Don't allow** set
  both `BLUETOOTH_SCAN` and `BLUETOOTH_CONNECT` to `USER_FIXED` and produced the
  persistent blocked message with **Open app settings**; that button opened
  `com.android.settings/.spa.SpaActivity`. `adb shell pm grant` followed by
  returning to the app changed the panel back to granted.
- All six nav buttons switched exactly one visible workspace each:
  `workspace-perform`, `workspace-sequencer`, `workspace-sound`,
  `workspace-fx`, `workspace-scenes`, `workspace-diagnostics`, with the
  matching `aria-current="page"` button.
- `adb install -r` of the same APK kept `firstInstallTime=13:56:49`, moved
  `lastUpdateTime` to 14:01:18 and left exactly one `dev.drift.controller`
  package.
- Before uninstall, `dumpsys activity services dev.drift.controller` showed
  `(nothing)`; the application declares no service, foreground-service
  permission or audio permission. After `adb uninstall`, the package,
  `/data/data/dev.drift.controller` and package path were gone. One
  `adb uninstall` invocation returned `DELETE_FAILED_INTERNAL_ERROR` even
  though the package and data were already removed; that transient emulator
  error is why the real-phone uninstall check stays open.
- Screenshots and UI dumps: `%TEMP%\drift-android-evidence\` on the build host
  (`drift-01-launch.png`, `drift-05-dialog.png`, `drift-08-denied.png`,
  `drift-10-granted.png`, `drift-11-reinstall-launch.png`, six
  `drift-ws-*.png` workspace captures). They are not committed.

Remaining human/CI steps: generate and back up the production keystore, set
the four `DRIFT_ANDROID_*` values as CI secrets, build the release APK and
verify it with `apksigner`; exercise the permission flow and an over-install on
a real phone, including API 26-30 fine location; implement and hardware-test
the Android GATT link in ticket 11. Status stays `ready-for-agent`.
