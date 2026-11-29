// Repository-level licensing checks.
//
// These tests prove the legal surface is complete without a Tauri runtime or a
// Windows machine: the licence and notices exist, the generated inventory
// matches the lockfiles, a deliberate drift is detected, the installer points
// at the root licence, CI wires the check, and the built artifact carries the
// licence and notices.
import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import {
  existsSync, mkdtempSync, readFileSync, statSync, writeFileSync,
} from "node:fs";
import os from "node:os";
import path from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
const root = path.resolve(here, "..", "..");
const licensePath = path.join(root, "LICENSE");
const noticePath = path.join(root, "NOTICE");
const inventoryPath = path.join(root, "THIRD_PARTY_NOTICES.md");
const configPath = path.join(root, "src-tauri", "tauri.conf.json");

const license = readFileSync(licensePath, "utf8");
const notice = readFileSync(noticePath, "utf8");
const inventory = readFileSync(inventoryPath, "utf8");
const config = JSON.parse(readFileSync(configPath, "utf8"));
const packageJson = JSON.parse(
  readFileSync(path.join(root, "package.json"), "utf8"),
);
const workflow = readFileSync(
  path.join(root, ".github", "workflows", "ci.yml"),
  "utf8",
);
const readme = readFileSync(path.join(root, "README.md"), "utf8");
const contributing = readFileSync(path.join(root, "CONTRIBUTING.md"), "utf8");

test("LICENSE carries the complete Apache-2.0 text and project copyright", () => {
  for (const phrase of [
    "Apache License",
    "Version 2.0, January 2004",
    "TERMS AND CONDITIONS FOR USE, REPRODUCTION, AND DISTRIBUTION",
    "Grant of Patent License",
    "Disclaimer of Warranty",
    "Limitation of Liability",
    "END OF TERMS AND CONDITIONS",
    "Copyright 2026 psyriccio",
  ]) {
    assert.ok(license.includes(phrase), `LICENSE is missing "${phrase}"`);
  }
  assert.ok(license.length > 10000, "LICENSE is shorter than the full text");
});

test("NOTICE names the project, scope and explicit firmware components", () => {
  assert.match(notice, /^DRIFT\s*$/m);
  assert.match(notice, /Copyright \(c\) 2026 psyriccio/);
  assert.match(notice, /Apache-2\.0/);
  assert.match(notice, /LICENSE/);
  assert.match(notice, /THIRD_PARTY_NOTICES\.md/);
  for (const component of [
    "ESP-IDF",
    "NimBLE",
    "FreeRTOS",
    "Tauri",
    "btleplug",
    "esbuild",
    "happy-dom",
  ]) {
    assert.ok(notice.includes(component), `NOTICE is missing ${component}`);
  }
  assert.match(notice, /project names/i);
});

test("generated inventory lists the real npm and Rust components", () => {
  const lock = JSON.parse(
    readFileSync(path.join(root, "package-lock.json"), "utf8"),
  );
  for (const name of ["esbuild", "happy-dom", "@tauri-apps/cli"]) {
    const entry = Object.entries(lock.packages)
      .find(([key, value]) =>
        (value.name ?? key.replace(/^.*node_modules\//, "")) === name);
    assert.ok(entry, `package-lock.json has no ${name}`);
    assert.ok(inventory.includes(`| ${name} |`),
      `inventory is missing npm package ${name}`);
  }
  for (const crate of ["tauri", "btleplug", "tokio", "serde"]) {
    assert.ok(inventory.includes(`| ${crate} |`),
      `inventory is missing Rust crate ${crate}`);
  }
  assert.match(inventory, /Inventory: \d+ npm packages and \d+ Rust crates/);
  assert.match(inventory, /BEGIN GENERATED LICENCE INVENTORY/);
  assert.match(inventory, /END GENERATED LICENCE INVENTORY/);
});

test("licence inventory check passes against the committed file", () => {
  const output = execFileSync(
    process.execPath,
    ["tools/license-inventory.mjs", "--check"],
    { cwd: root, encoding: "utf8" },
  );
  assert.match(output, /licence inventory check passed/);
});

test("licence inventory check detects a deliberate mismatch with a clear diff", () => {
  const directory = mkdtempSync(path.join(os.tmpdir(), "drift-licences-"));
  const candidatePath = path.join(directory, "THIRD_PARTY_NOTICES.md");
  const changed = inventory.replace(
    /^\| esbuild \| [^|]+ \| MIT \|$/m,
    "| esbuild | 0.0.0-deliberate | MIT |",
  );
  assert.notEqual(changed, inventory, "the deliberate change must apply");
  writeFileSync(candidatePath, changed);

  let failure;
  try {
    execFileSync(
      process.execPath,
      ["tools/license-inventory.mjs", "--check", candidatePath],
      { cwd: root, encoding: "utf8", stdio: "pipe" },
    );
  } catch (error) {
    failure = error;
  }
  assert.ok(failure, "the check must fail on a modified inventory");
  assert.equal(failure.status, 1);
  assert.match(failure.stderr, /does not match the lockfiles/);
  assert.match(failure.stderr, /lines only in the committed file: 1/);
  assert.match(failure.stderr, /lines only in the generated inventory: 1/);
  assert.match(failure.stderr, /esbuild/);
});

test("installer configuration points at the root licence and deb notices", () => {
  assert.equal(config.bundle.license, "Apache-2.0");
  assert.equal(config.bundle.licenseFile, "../LICENSE");
  const resolved = path.resolve(path.dirname(configPath),
    config.bundle.licenseFile);
  assert.equal(resolved, licensePath,
    "bundle.licenseFile must resolve to the repository-root LICENSE");

  const debFiles = config.bundle.linux.deb.files;
  assert.equal(debFiles["usr/share/doc/drift-controller/copyright"], "../LICENSE");
  assert.equal(debFiles["usr/share/doc/drift-controller/NOTICE"], "../NOTICE");
  assert.equal(
    debFiles["usr/share/doc/drift-controller/THIRD_PARTY_NOTICES.md"],
    "../THIRD_PARTY_NOTICES.md",
  );
  for (const [destination, source] of Object.entries(debFiles)) {
    const local = path.resolve(path.dirname(configPath), source);
    assert.ok(existsSync(local), `deb file ${destination} points at missing ${source}`);
  }
});

test("generated NSIS script shows the licence page and references the file", {
  skip: !existsSync(path.join(
    root, "src-tauri", "target", "release", "nsis", "x64", "installer.nsi",
  )) ? "run `npm run tauri:build` first" : false,
}, () => {
  const scriptPath = path.join(
    root, "src-tauri", "target", "release", "nsis", "x64", "installer.nsi",
  );
  const script = readFileSync(scriptPath, "utf8");
  assert.match(script, /; 2\. License Page \(if defined\)/);
  assert.match(script, /!define LICENSE "[^"]*license_file"/);
  assert.match(script, /MUI_PAGE_LICENSE "\$\{LICENSE\}"/);
  const licenceCopy = path.join(path.dirname(scriptPath), "license_file");
  assert.ok(existsSync(licenceCopy));
  assert.match(readFileSync(licenceCopy, "utf8"),
    /Apache License[\s\S]*END OF TERMS AND CONDITIONS/);
});

test("CI and npm scripts regenerate and check the licence inventory", () => {
  assert.equal(
    packageJson.scripts.licenses,
    "node tools/license-inventory.mjs",
  );
  assert.equal(
    packageJson.scripts["check:licenses"],
    "node tools/license-inventory.mjs --check",
  );
  assert.match(workflow, /^\s+licences:\s*$/m);
  assert.match(workflow, /run:\s*npm run check:licenses\b/);
  assert.match(
    workflow,
    /cargo fetch --locked --manifest-path src-tauri\/Cargo\.toml/,
    "CI must warm the cargo cache before the offline-capable check",
  );
  assert.match(workflow, /uses:\s*Swatinem\/rust-cache@v2/);
});

test("README carries safety, warranty, licence, contribution and name terms", () => {
  assert.match(readme, /## Safety, warranty and licensing/);
  assert.match(readme, /Hearing safety/i);
  assert.match(readme, /No warranty/i);
  assert.match(readme, /without\s+warranty\s+of\s+any\s+kind/i);
  assert.match(readme, /Apache License, Version 2\.0/);
  assert.match(readme, /CONTRIBUTING\.md/);
  assert.match(readme, /without an\s+additional contributor licence agreement/i);
  assert.match(readme, /does not\s+grant permission to use the names "DRIFT"/i);
  assert.match(readme, /npm run check:licenses/);
  assert.match(contributing, /Apache-2\.0 without an\s+additional contributor licence agreement/i);
  assert.match(contributing, /does not grant permission to use\s+the names/i);
});

test("built artifact embeds the full licence and notices without external fetches", () => {
  const artifactPath = path.join(root, "web", "dist", "index.html");
  assert.ok(existsSync(artifactPath), "run `npm run build` before this test");
  const artifact = readFileSync(artifactPath, "utf8");

  for (const phrase of [
    "Apache License",
    "Copyright (c) 2026 psyriccio",
    "ESP-IDF",
    "NimBLE",
    "FreeRTOS",
    "Tauri",
    "btleplug",
    "esbuild",
    "happy-dom",
    "THIRD_PARTY_NOTICES.md",
  ]) {
    assert.ok(artifact.includes(phrase),
      `artifact is missing licence/notice text: ${phrase}`);
  }
  assert.ok(!/fetch\(\s*["']https?:/i.test(artifact),
    "the artifact must not fetch the licence over the network");
  assert.ok(statSync(artifactPath).size < 1.5 * 1024 * 1024,
    "embedding the legal text must keep the artifact reasonable");
});
