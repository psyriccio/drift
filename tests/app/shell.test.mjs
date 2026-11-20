// Desktop shell configuration checks.
//
// These assertions cover the product identity, the built-artifact frontend,
// the Windows installer modes and the deliberately minimal Rust surface. They
// do not require a Tauri runtime or a Windows machine.
import assert from "node:assert/strict";
import { existsSync, readFileSync, statSync } from "node:fs";
import path from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
const root = path.resolve(here, "..", "..");
const configPath = path.join(root, "src-tauri", "tauri.conf.json");
const config = JSON.parse(readFileSync(configPath, "utf8"));
const packageJson = JSON.parse(
  readFileSync(path.join(root, "package.json"), "utf8"),
);
const cargo = readFileSync(path.join(root, "src-tauri", "Cargo.toml"), "utf8");
const mainRs = readFileSync(
  path.join(root, "src-tauri", "src", "main.rs"),
  "utf8",
);
const capability = JSON.parse(
  readFileSync(
    path.join(root, "src-tauri", "capabilities", "default.json"),
    "utf8",
  ),
);
const gitignore = readFileSync(path.join(root, ".gitignore"), "utf8");

test("product identity is final and matches the package version", () => {
  assert.equal(config.productName, "DRIFT Controller");
  assert.equal(config.identifier, "dev.drift.controller");
  assert.equal(config.version, packageJson.version);
});

test("main window opens at the documented size and is resizable", () => {
  assert.equal(config.app.windows.length, 1);
  const window = config.app.windows[0];
  assert.equal(window.label, "main");
  assert.equal(window.title, "DRIFT Controller");
  assert.equal(window.width, 1280);
  assert.equal(window.height, 800);
  assert.equal(window.minWidth, 960);
  assert.equal(window.minHeight, 640);
  assert.equal(window.resizable, true);
});

test("frontend is the built single-file artifact, with no dev server", () => {
  assert.equal(config.build.frontendDist, "../web/dist");
  assert.equal(config.build.devUrl, undefined);
  assert.equal(config.build.beforeDevCommand, undefined);
  const artifact = path.resolve(
    path.dirname(configPath),
    config.build.frontendDist,
    "index.html",
  );
  assert.equal(artifact, path.join(root, "web", "dist", "index.html"));
  assert.ok(existsSync(artifact), "run `npm run build` before this test");
  assert.ok(statSync(artifact).size > 0);
});

test("Windows bundles are NSIS and MSI, per-user, with WebView2 bootstrap", () => {
  assert.equal(config.bundle.active, true);
  assert.deepEqual([...config.bundle.targets].sort(), ["msi", "nsis"]);
  assert.equal(config.bundle.windows.nsis.installMode, "currentUser");
  assert.equal(
    config.bundle.windows.webviewInstallMode.type,
    "downloadBootstrapper",
  );
  const signing = JSON.stringify(config.bundle.windows);
  assert.ok(!/certificate|signCommand|signingIdentity|thumbprint/i.test(signing));
});

test("icon set exists and the Windows icon is a valid ICO container", () => {
  assert.ok(config.bundle.icon.includes("icons/icon.ico"));
  for (const relative of config.bundle.icon) {
    const iconPath = path.resolve(path.dirname(configPath), relative);
    assert.ok(existsSync(iconPath), `missing icon ${relative}`);
    assert.ok(statSync(iconPath).size > 0);
  }
  const ico = readFileSync(
    path.resolve(path.dirname(configPath), "icons", "icon.ico"),
  );
  assert.equal(ico.readUInt16LE(0), 0);
  assert.equal(ico.readUInt16LE(2), 1);
  assert.ok(ico.readUInt16LE(4) >= 6, "ICO should carry several sizes");
});

test("capabilities expose only core window, webview and event defaults", () => {
  assert.deepEqual(capability.windows, ["main"]);
  assert.deepEqual([...capability.permissions].sort(), [
    "core:event:allow-listen",
    "core:event:allow-unlisten",
    "core:webview:default",
    "core:window:default",
  ]);
  for (const permission of capability.permissions) {
    assert.match(permission, /^core:(window|webview|event):/);
  }
});

test("Rust shell has no plugins or network dependencies", () => {
  assert.ok(!/tauri-plugin/i.test(cargo));
  assert.ok(!/\b(reqwest|ureq|hyper|curl)\b/i.test(cargo));
  assert.ok(!/\b(reqwest|ureq|TcpStream|HttpClient|fetch)\b/i.test(mainRs));
  assert.ok(!/TrayIcon|tray_icon|TrayIconBuilder/.test(mainRs));
  assert.equal(config.app.trayIcon, undefined);
  assert.equal(config.plugins, undefined);
  assert.equal(config.app.withGlobalTauri, undefined);
});

test("npm scripts build the frontend for native development and release", () => {
  assert.match(packageJson.scripts["tauri:dev"], /build-web\.mjs/);
  assert.match(packageJson.scripts["tauri:dev"], /tauri dev/);
  assert.match(packageJson.scripts["tauri:build"], /build-web\.mjs/);
  assert.match(packageJson.scripts["tauri:build"], /tauri build/);
  assert.match(packageJson.scripts.icons, /generate-icons\.mjs/);
  assert.match(packageJson.devDependencies["@tauri-apps/cli"], /^\^?2\./);
});

test("Rust and packaging outputs are ignored", () => {
  assert.match(gitignore, /^src-tauri\/target\/$/m);
  assert.match(gitignore, /^src-tauri\/bundle\/$/m);
  assert.doesNotMatch(gitignore, /^src-tauri\/gen\/$/m,
    "the Android project source must be committed, not ignored as a whole");
});
