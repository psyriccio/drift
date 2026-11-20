// Android packaging and permission configuration checks.
//
// These assertions cover the committed Android project source: the identifier,
// SDK levels, manifest permissions, runtime permission plugin and release
// signing inputs. They do not build an APK or need an Android device.
import assert from "node:assert/strict";
import { existsSync, readFileSync } from "node:fs";
import path from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
const root = path.resolve(here, "..", "..");
const read = (...parts) => readFileSync(path.join(root, ...parts), "utf8");

const config = JSON.parse(read("src-tauri", "tauri.conf.json"));
const packageJson = JSON.parse(read("package.json"));
const cargo = read("src-tauri", "Cargo.toml");
const lib = read("src-tauri", "src", "lib.rs");
const main = read("src-tauri", "src", "main.rs");
const gradle = read("src-tauri", "gen", "android", "app", "build.gradle.kts");
const rootGradle = read("src-tauri", "gen", "android", "build.gradle.kts");
const manifest = read(
  "src-tauri", "gen", "android", "app", "src", "main", "AndroidManifest.xml",
);
const kotlin = read(
  "src-tauri", "gen", "android", "app", "src", "main", "java",
  "dev", "drift", "controller", "BlePermissionsPlugin.kt",
);
const gitignore = read(".gitignore");
const androidGitignore = read("src-tauri", "gen", "android", ".gitignore");
const appGitignore = read(
  "src-tauri", "gen", "android", "app", ".gitignore",
);
const readme = read("README.md");

function permissionBlocks() {
  return [...manifest.matchAll(/<uses-permission\b[^>]*\/>/g)]
    .map((match) => match[0].replace(/\s+/g, " "));
}

function permission(name) {
  return permissionBlocks().find((block) => block.includes(`"${name}"`));
}

test("the Android application id is fixed and SDK levels are 26 and 36", () => {
  assert.equal(config.identifier, "dev.drift.controller");
  assert.equal(config.bundle.android.minSdkVersion, 26);
  assert.match(gradle, /applicationId = "dev\.drift\.controller"/);
  assert.match(gradle, /minSdk = 26/);
  assert.match(gradle, /targetSdk = 36/);
  assert.match(gradle, /compileSdk = 36/);
  assert.match(rootGradle, /com\.android\.tools\.build:gradle:/);
});

test("the manifest declares the Bluetooth and scanning permissions by API level",
  () => {
    const scan = permission("android.permission.BLUETOOTH_SCAN");
    const connect = permission("android.permission.BLUETOOTH_CONNECT");
    const bluetooth = permission("android.permission.BLUETOOTH");
    const admin = permission("android.permission.BLUETOOTH_ADMIN");
    const location = permission("android.permission.ACCESS_FINE_LOCATION");

    assert.ok(scan, "BLUETOOTH_SCAN must be declared");
    assert.ok(connect, "BLUETOOTH_CONNECT must be declared");
    assert.match(scan, /usesPermissionFlags="neverForLocation"/);
    assert.ok(bluetooth, "legacy BLUETOOTH must be declared");
    assert.match(bluetooth, /maxSdkVersion="30"/);
    assert.ok(admin, "legacy BLUETOOTH_ADMIN must be declared");
    assert.match(admin, /maxSdkVersion="30"/);
    assert.ok(location, "fine location must be declared for API 30 and older");
    assert.match(location, /maxSdkVersion="30"/);
    assert.match(manifest,
      /<uses-feature\s+android:name="android\.hardware\.bluetooth_le"\s+android:required="true"\s*\/>/);
  });

test("the Android app declares no foreground service and no audio", () => {
  assert.doesNotMatch(manifest, /android\.permission\.FOREGROUND_SERVICE/);
  assert.doesNotMatch(manifest, /android\.permission\.RECORD_AUDIO/);
  assert.doesNotMatch(manifest, /android\.permission\.[A-Z_]*AUDIO/);
  assert.doesNotMatch(manifest, /<service\b/);
  assert.doesNotMatch(gradle, /FOREGROUND_SERVICE|RECORD_AUDIO/);
});

test("the Kotlin plugin exposes the documented permission aliases and extras",
  () => {
    assert.match(kotlin, /@TauriPlugin/);
    assert.match(kotlin, /Manifest\.permission\.BLUETOOTH_SCAN/);
    assert.match(kotlin, /Manifest\.permission\.BLUETOOTH_CONNECT/);
    assert.match(kotlin, /Manifest\.permission\.ACCESS_FINE_LOCATION/);
    assert.match(kotlin, /alias = "bluetooth"/);
    assert.match(kotlin, /alias = "location"/);
    assert.match(kotlin, /fun sdkInt\(invoke: Invoke\)/);
    assert.match(kotlin, /fun openAppSettings\(invoke: Invoke\)/);
    assert.match(kotlin, /ACTION_APPLICATION_DETAILS_SETTINGS/);
  });

test("the Android shell uses a mobile entry point and the Rust commands exist",
  () => {
    assert.match(cargo, /crate-type = \["staticlib", "cdylib", "rlib"\]/);
    assert.match(cargo, /name = "drift_controller_lib"/);
    assert.match(lib, /#\[cfg_attr\(mobile, tauri::mobile_entry_point\)\]/);
    assert.match(lib, /android_ble_permission_status/);
    assert.match(lib, /android_ble_request_permissions/);
    assert.match(lib, /android_ble_open_settings/);
    assert.match(main, /drift_controller_lib::run\(\)/);
    assert.match(cargo, /^btleplug\s*=/m,
      "the Android backend must be the same btleplug crate as desktop");
    assert.match(cargo,
      /\[target\.'cfg\(target_os = "android"\)'\.dependencies\][\s\S]*?jni = "0\.22"[\s\S]*?ndk-context = "0\.1"/,
      "droidplug initialisation needs jni 0.22 and ndk-context");
  });

test("release signing reads environment variables then an ignored properties file",
  () => {
    for (const name of [
      "DRIFT_ANDROID_KEYSTORE_PATH",
      "DRIFT_ANDROID_KEYSTORE_PASSWORD",
      "DRIFT_ANDROID_KEY_ALIAS",
      "DRIFT_ANDROID_KEY_PASSWORD",
    ]) {
      assert.match(gradle, new RegExp(name));
    }
    assert.match(gradle, /keystore\.properties/);
    assert.match(gradle, /signingConfigs/);
    assert.match(gradle, /signingConfig = signingConfigs\.findByName\("release"\)/);
    assert.match(gradle, /DRIFT_ANDROID_KEYSTORE_PASSWORD/);
    assert.ok(existsSync(path.join(
      root, "src-tauri", "gen", "android", "keystore.properties.example",
    )), "the ignored signing file needs a committed example");
    assert.doesNotMatch(gradle, /storePassword\s*=\s*"[^"]+"/,
      "no password may be baked into the build file");
  });

test("the Android project source is committed and only build output is ignored",
  () => {
    assert.doesNotMatch(gitignore, /^src-tauri\/gen\/$/m,
      "the whole generated tree must not be ignored");
    assert.match(gitignore, /^\*\.jks$/m);
    assert.match(gitignore, /^\*\.keystore$/m);
    for (const ignored of [".gradle", "build", "local.properties",
      "keystore.properties"]) {
      assert.ok(
        androidGitignore.split(/\r?\n/).includes(ignored) ||
        appGitignore.split(/\r?\n/).includes(ignored),
        `${ignored} must be ignored as build output or credentials`,
      );
    }
    assert.ok(existsSync(path.join(
      root, "src-tauri", "gen", "android", "app", "src", "main",
      "AndroidManifest.xml",
    )), "the manifest is committed source");
    assert.ok(existsSync(path.join(
      root, "src-tauri", "gen", "android", "app", "src", "main", "java",
      "dev", "drift", "controller", "BlePermissionsPlugin.kt",
    )));
  });

test("the Android GATT backend ships its JNI classes and keeps them in release",
  () => {
    const javaRoot = path.join(root, "src-tauri", "gen", "android", "app",
      "src", "main", "java", "com", "nonpolynomial", "btleplug", "android",
      "impl");
    for (const name of ["Adapter.java", "Peripheral.java", "ScanFilter.java"]) {
      assert.ok(existsSync(path.join(javaRoot, name)),
        `${name} must be vendored for btleplug droidplug`);
    }
    const proguard = readFileSync(path.join(root, "src-tauri", "gen",
      "android", "app", "proguard-rules.pro"), "utf8");
    assert.match(proguard, /com\.nonpolynomial\.btleplug\.android\.impl\.\*\*/);
    assert.match(proguard, /native <methods>/);
  });

test("npm exposes reproducible debug and release APK commands", () => {
  assert.match(packageJson.scripts["tauri:build:android"],
    /build-web\.mjs.*tauri android build --apk/);
  assert.match(packageJson.scripts["tauri:build:android:debug"],
    /build-web\.mjs.*tauri android build --apk --debug/);
});

test("README documents Android install, permissions, signing and honest state",
  () => {
    assert.match(readme, /### Android application/);
    assert.match(readme, /Android 8\.0 \(API 26\)/);
    assert.match(readme, /unknown sources/i);
    assert.match(readme, /Nearby devices/);
    assert.match(readme, /location is used only for Bluetooth scanning/i);
    assert.match(readme, /android_ble_permission_status/);
    assert.match(readme, /android_ble_request_permissions/);
    assert.match(readme, /DRIFT_ANDROID_KEYSTORE_PATH/);
    assert.match(readme, /ANDROID_KEYSTORE_BASE64/);
    assert.match(readme, /droidplug/);
    assert.match(readme, /requests one fresh State/);
    assert.match(readme, /never sends Stop/);
    assert.match(readme, /Bluetooth is the only control transport/i);
    assert.match(readme, /no\s+foreground service/i);
    assert.match(readme, /no\s+audio/i);
    assert.match(readme, /emulator/i);
  });
