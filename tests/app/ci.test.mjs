// Continuous-integration gate checks.
//
// These assertions keep the workflow, the npm scripts and README in step with
// one another, and prove that the reusable artifact check rejects every form of
// external reference without new dependencies.
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import path from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";
import { findExternalReferences } from "../../tools/check-artifact.mjs";

const here = path.dirname(fileURLToPath(import.meta.url));
const root = path.resolve(here, "..", "..");
const workflow = readFileSync(
  path.join(root, ".github", "workflows", "ci.yml"),
  "utf8",
);
const readme = readFileSync(path.join(root, "README.md"), "utf8");
const packageJson = JSON.parse(
  readFileSync(path.join(root, "package.json"), "utf8"),
);
const gitignore = readFileSync(path.join(root, ".gitignore"), "utf8");

test("CI runs on pull requests and pushes to the main branch", () => {
  assert.match(workflow, /^on:\s*$/m);
  assert.match(workflow, /^\s+pull_request:\s*$/m);
  assert.match(workflow, /^\s+push:\s*$/m);
  assert.match(workflow, /^\s+branches:\s*\[main\]\s*$/m);
});

test("CI builds and tests the frontend on Linux and Windows", () => {
  assert.match(workflow, /^\s+frontend:\s*$/m);
  assert.match(workflow, /os:\s*\[ubuntu-latest, windows-latest\]/);
  assert.match(workflow, /run:\s*npm run build\b/);
  assert.match(workflow, /run:\s*npm run check:artifact\b/);
  assert.match(workflow, /run:\s*npm test\b/);
});

test("CI formats, compiles and lints the Rust shell on Linux and Windows", () => {
  assert.match(workflow, /^\s+rust:\s*$/m);
  assert.match(workflow, /run:\s*npm run check:rust:fmt\b/);
  assert.match(workflow, /run:\s*npm run check:rust:check\b/);
  assert.match(workflow, /run:\s*npm run check:rust:clippy\b/);

  for (const dependency of [
    "build-essential",
    "pkg-config",
    "patchelf",
    "libwebkit2gtk-4.1-dev",
    "libgtk-3-dev",
    "libsoup-3.0-dev",
    "libjavascriptcoregtk-4.1-dev",
    "librsvg2-dev",
    "libdbus-1-dev",
  ]) {
    assert.ok(workflow.includes(dependency), `workflow misses ${dependency}`);
  }
});

test("CI builds the Linux AppImage and deb with the documented command", () => {
  assert.match(workflow, /^\s+linux-bundles:\s*$/m);
  assert.match(workflow, /run:\s*npm run tauri:build:linux\b/);
  assert.match(workflow, /bundle\/appimage\/\*\.AppImage/);
  assert.match(workflow, /bundle\/deb\/\*\.deb/);
  assert.doesNotMatch(workflow, /tauri:build:linux.*\brpm\b/i);
  assert.ok(!/flatpak|snap\.yaml|snapcraft/i.test(workflow));
});

test("CI builds and runs the host DSP suite", () => {
  assert.match(workflow, /^\s+host-tests:\s*$/m);
  assert.match(
    workflow,
    /run:\s*cmake -S tests\/host -B build-host -G Ninja -DCMAKE_BUILD_TYPE=Release\b/,
  );
  assert.match(workflow, /run:\s*cmake --build build-host\b/);
  assert.match(workflow, /run:\s*ctest --test-dir build-host --output-on-failure\b/);
});

test("CI compiles both documented firmware environments", () => {
  assert.match(workflow, /^\s+firmware:\s*$/m);
  assert.match(workflow, /env:\s*\[esp32s3, esp32c3\]/);
  assert.match(workflow, /platformio==6\.2\.0/);
  assert.match(workflow, /platformio run -d firmware -e \$\{\{ matrix\.env \}\}/);
});

test("CI commands are the documented local npm scripts", () => {
  const scripts = packageJson.scripts;
  assert.equal(scripts["check:artifact"], "node tools/check-artifact.mjs");
  assert.equal(
    scripts["check:rust:fmt"],
    "cargo fmt --manifest-path src-tauri/Cargo.toml --check",
  );
  assert.equal(
    scripts["check:rust:clippy"],
    "cargo clippy --manifest-path src-tauri/Cargo.toml --all-targets --locked -- -D warnings",
  );
  assert.equal(
    scripts["check:rust:check"],
    "cargo check --manifest-path src-tauri/Cargo.toml --all-targets --locked",
  );

  const section = readme.slice(readme.indexOf("## Continuous integration"));
  assert.ok(section.length > 0, "README has no Continuous integration note");
  for (const script of [
    "npm run build",
    "npm test",
    "npm run check:artifact",
    "npm run check:rust:fmt",
    "npm run check:rust:check",
    "npm run check:rust:clippy",
  ]) {
    assert.ok(section.includes(script), `README misses ${script}`);
    assert.ok(workflow.includes(script), `workflow misses ${script}`);
  }
});

test("CI needs no Bluetooth adapter, instrument or signing secrets", () => {
  assert.ok(!/\bsecrets\./.test(workflow));
  assert.ok(
    !/TAURI_SIGNING|APPLE_CERTIFICATE|ANDROID_KEY|certificate|thumbprint/i.test(
      workflow,
    ),
  );
  assert.match(
    workflow,
    /no\s+Bluetooth adapter,\s+no instrument and no signing secrets/i,
  );
});

test("artifact check rejects every external reference form", () => {
  const cases = [
    ["external script", '<script src="app.js"></script>'],
    [
      "external stylesheet",
      '<link rel="stylesheet" href="https://cdn.example/x.css">',
    ],
    ["external image", '<img src="icons/icon.png">'],
    ["CSS import", "<style>@import url(theme.css);</style>"],
    [
      "CSS url",
      '<style>body { background: url("https://example.com/bg.png"); }</style>',
    ],
    ["absolute URL", '<a href="https://example.com">link</a>'],
    ["external font face", '<style>@font-face { src: url(font.woff2); }</style>'],
    ["external frame", '<iframe src="panel.html"></iframe>'],
  ];

  for (const [label, html] of cases) {
    const issues = findExternalReferences(html);
    assert.ok(issues.length > 0, `${label} was not rejected`);
    assert.ok(issues.every((issue) => issue.line >= 1));
  }
});

test("artifact check accepts inline scripts, styles and data URLs", () => {
  const inline = [
    "<style>body { background: url(data:image/png;base64,AAAA); }</style>",
    '<div style="background: url(#glow)">x</div>',
    '<script>const markup = \'<img src="x.png">\'; link.href = url;</script>',
  ].join("");

  assert.deepEqual(findExternalReferences(inline), []);
});

test("built artifact passes the documented self-containment check", () => {
  const artifact = readFileSync(
    path.join(root, "web", "dist", "index.html"),
    "utf8",
  );
  assert.deepEqual(findExternalReferences(artifact), []);
});

test("signing material stays out of version control", () => {
  const lines = gitignore.split(/\r?\n/);
  for (const pattern of ["*.jks", "*.keystore", "*.p12", "*.pfx"]) {
    assert.ok(lines.includes(pattern), `gitignore misses ${pattern}`);
  }
});
