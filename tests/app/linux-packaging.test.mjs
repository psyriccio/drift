// Linux packaging checks.
//
// These assertions cover the documented Linux build command, the bundle
// formats it produces and the deliberate absence of RPM, Flatpak and Snap.
// They do not build a package or require a Linux machine.
import assert from "node:assert/strict";
import { existsSync, readFileSync } from "node:fs";
import path from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
const root = path.resolve(here, "..", "..");
const config = JSON.parse(
  readFileSync(path.join(root, "src-tauri", "tauri.conf.json"), "utf8"),
);
const packageJson = JSON.parse(
  readFileSync(path.join(root, "package.json"), "utf8"),
);
const cargo = readFileSync(path.join(root, "src-tauri", "Cargo.toml"), "utf8");
const readme = readFileSync(path.join(root, "README.md"), "utf8");

test("the Linux build command produces exactly AppImage and deb", () => {
  const command = packageJson.scripts["tauri:build:linux"];
  assert.equal(typeof command, "string");
  assert.match(command, /build-web\.mjs/, "the embedded artifact must be rebuilt");
  assert.match(
    command,
    /tauri build --bundles appimage,deb\b/,
    "bundle targets are overridden on the Linux command line",
  );
  assert.doesNotMatch(command, /\brpm\b/i);
  assert.doesNotMatch(command, /flatpak|snap/i);
});

test("the shared configuration keeps Windows bundles and adds Linux settings", () => {
  assert.deepEqual([...config.bundle.targets].sort(), ["msi", "nsis"]);
  assert.equal(config.bundle.linux.deb.section, "sound");
  assert.equal(config.bundle.linux.appimage.bundleMediaFramework, false);
});

test("Flatpak and Snap packaging are absent", () => {
  const manifestCandidates = [
    "flatpak",
    "flatpak.json",
    "com.drift.controller.yml",
    "com.drift.controller.yaml",
    "snap",
    "snap/snapcraft.yaml",
    "snapcraft.yaml",
  ];
  for (const relative of manifestCandidates) {
    assert.ok(
      !existsSync(path.join(root, relative)),
      `unexpected packaging manifest ${relative}`,
    );
  }
  assert.doesNotMatch(JSON.stringify(config), /flatpak|snap/i);
  assert.doesNotMatch(JSON.stringify(packageJson.scripts), /flatpak|snap/i);
  assert.doesNotMatch(cargo, /\brpm\b|flatpak|snap/i);
});

test("the Linux backend is the same btleplug BlueZ dependency", () => {
  const common = cargo.split("[dependencies]")[1].split("[target.")[0];
  assert.match(common, /^btleplug\s*=/m,
    "btleplug must be a common dependency so Linux and Android share it");
  assert.doesNotMatch(
    cargo,
    /\[target\.'cfg\(windows\)'\.dependencies\][\s\S]*?^btleplug\s*=/m,
    "btleplug must not be gated to Windows",
  );
});

test("README documents Linux prerequisites, installation and BlueZ", () => {
  assert.match(readme, /tauri:build:linux/);
  assert.match(readme, /libwebkit2gtk-4\.1-dev/);
  assert.match(readme, /libdbus-1-dev/);
  assert.match(readme, /chmod \+x/);
  assert.match(readme, /dpkg -i|apt install \.\//);
  assert.match(readme, /apt remove drift-controller/);
  assert.match(readme, /BlueZ/);
  assert.match(readme, /bluetoothd/);
  assert.match(readme, /only control transport/i);
  assert.match(readme, /Flatpak and Snap are intentionally absent/i);
});
