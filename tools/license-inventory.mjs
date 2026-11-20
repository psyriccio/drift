#!/usr/bin/env node
// Generates the committed third-party licence inventory.
//
// The inventory is the single source for the npm packages and Rust crates that
// the DRIFT surface and the DRIFT Controller application depend on. The
// generated Markdown is committed as THIRD_PARTY_NOTICES.md and is also
// embedded in the built surface artifact, so About shows the same list that
// this script checks in CI.
//
// Usage:
//   node tools/license-inventory.mjs            # regenerate THIRD_PARTY_NOTICES.md
//   node tools/license-inventory.mjs --check    # fail when the file is out of date
//   node tools/license-inventory.mjs --check <path>
//
// The Rust side reads `cargo metadata --locked`, so it honours
// src-tauri/Cargo.lock. It works offline on a warm cargo cache. A clean
// container must resolve the lockfile once (for example `cargo fetch --locked
// --manifest-path src-tauri/Cargo.toml`); CI caches the cargo registry before
// running the check.
import { execFileSync } from "node:child_process";
import { existsSync, readFileSync, writeFileSync } from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
const root = path.resolve(here, "..");
const defaultOutput = path.join(root, "THIRD_PARTY_NOTICES.md");
const noticePath = path.join(root, "NOTICE");
const licensePath = path.join(root, "LICENSE");
const packageLockPath = path.join(root, "package-lock.json");
const cargoManifestPath = path.join(root, "src-tauri", "Cargo.toml");

const BEGIN_MARKER = "<!-- BEGIN GENERATED LICENCE INVENTORY -->";
const END_MARKER = "<!-- END GENERATED LICENCE INVENTORY -->";

// Named components that must remain explicit in NOTICE. These are firmware or
// runtime pieces that are not rows in the npm or Rust lockfiles.
const REQUIRED_NOTICE_COMPONENTS = [
  "ESP-IDF",
  "NimBLE",
  "FreeRTOS",
  "Tauri",
  "btleplug",
  "esbuild",
  "happy-dom",
];

// Packages that must appear in the generated inventory itself. This keeps a
// silent lockfile edit from dropping the bundler, test harness or shell.
const REQUIRED_INVENTORY_COMPONENTS = [
  { ecosystem: "npm", name: "@tauri-apps/cli" },
  { ecosystem: "npm", name: "esbuild" },
  { ecosystem: "npm", name: "happy-dom" },
  { ecosystem: "rust", name: "tauri" },
  { ecosystem: "rust", name: "btleplug" },
];

function compareText(left, right) {
  if (left < right) return -1;
  if (left > right) return 1;
  return 0;
}

function compareEntry(left, right) {
  return compareText(left.name, right.name) ||
    compareText(left.version, right.version);
}

// package-lock.json v3 omits the `name` field on node_modules entries. The
// install path is authoritative and handles scoped and nested packages.
export function packageNameFromLockPath(lockPath) {
  const marker = "node_modules/";
  const index = lockPath.lastIndexOf(marker);
  return index === -1 ? lockPath : lockPath.slice(index + marker.length);
}

export function collectNpmPackages(lock) {
  const packages = [];
  for (const [lockPath, entry] of Object.entries(lock.packages ?? {})) {
    if (!lockPath) continue; // the root project is not a third-party package
    packages.push({
      name: entry.name ?? packageNameFromLockPath(lockPath),
      version: entry.version ?? "(unversioned)",
      license: entry.license ?? "not declared",
    });
  }
  return packages.sort(compareEntry);
}

// The project ships these targets. `cargo metadata --filter-platform` keeps
// platform-specific crates out of the inventory when the lockfile also
// resolves targets this project does not ship (macOS or wasm, for example).
export const SHIPPED_RUST_TARGETS = [
  "x86_64-pc-windows-msvc",
  "x86_64-unknown-linux-gnu",
  "aarch64-linux-android",
];

export function collectCargoMetadata() {
  return SHIPPED_RUST_TARGETS.map((target) => {
    const output = execFileSync(
      process.env.CARGO ?? "cargo",
      [
        "metadata",
        "--locked",
        "--format-version",
        "1",
        "--manifest-path",
        cargoManifestPath,
        "--filter-platform",
        target,
      ],
      {
        cwd: root,
        encoding: "utf8",
        maxBuffer: 64 * 1024 * 1024,
        stdio: ["ignore", "pipe", "pipe"],
      },
    );
    return JSON.parse(output);
  });
}

// Keep crates reachable through normal dependencies. Build dependencies (the
// bundler helper) and dev dependencies (test-only) are not shipped in the
// desktop or Android binary.
export function collectRustCrates(metadataInput) {
  const metadataList = Array.isArray(metadataInput)
    ? metadataInput
    : [metadataInput];
  const packages = new Map();
  const nodes = new Map();
  for (const metadata of metadataList) {
    for (const pkg of metadata.packages) packages.set(pkg.id, pkg);
    for (const node of metadata.resolve.nodes) nodes.set(node.id, node);
  }

  const root = metadataList[0].resolve.root;
  const seen = new Set();
  const pending = [root];

  while (pending.length > 0) {
    const id = pending.pop();
    if (seen.has(id)) continue;
    seen.add(id);
    const node = nodes.get(id);
    for (const dependency of node?.deps ?? []) {
      if ((dependency.dep_kinds ?? []).some((kind) => kind.kind === null)) {
        pending.push(dependency.pkg);
      }
    }
  }

  const crates = [];
  for (const id of seen) {
    if (id === root) continue;
    const pkg = packages.get(id);
    if (!pkg) continue;
    crates.push({
      name: pkg.name,
      version: pkg.version,
      license: pkg.license ?? "not declared",
    });
  }
  return crates.sort(compareEntry);
}

function escapeCell(text) {
  return String(text).replace(/\|/g, "\\|").replace(/\r?\n/g, " ");
}

function table(header, rows) {
  return [
    `| ${header[0]} | ${header[1]} | ${header[2]} |`,
    "|---|---|---|",
    ...rows.map((row) =>
      `| ${escapeCell(row.name)} | ${escapeCell(row.version)} | ` +
      `${escapeCell(row.license)} |`),
  ].join("\n");
}

export function renderInventory(npmPackages, rustCrates) {
  return [
    BEGIN_MARKER,
    "## npm packages",
    "",
    "Build and test dependencies from `package-lock.json`, including their",
    "transitive dependencies.",
    "",
    table(["Package", "Version", "Declared licence"], npmPackages),
    "",
    "## Rust crates",
    "",
    "Crates reachable from the application's normal dependencies in",
    "`src-tauri/Cargo.lock` for the Windows, Linux and Android target",
    "triples the project ships. Build and dev-only dependencies are excluded.",
    "",
    table(["Crate", "Version", "Declared licence"], rustCrates),
    END_MARKER,
  ].join("\n");
}

export function renderDocument(npmPackages, rustCrates) {
  return [
    "# Third-party notices",
    "",
    "This file is generated by `node tools/license-inventory.mjs` from",
    "`package-lock.json` and `cargo metadata --locked`. Do not edit it by hand.",
    "Run `npm run licenses` to regenerate it; `npm run check:licenses` verifies",
    "that the committed file and the lockfiles agree.",
    "",
    `Inventory: ${npmPackages.length} npm packages and ` +
      `${rustCrates.length} Rust crates.`,
    "",
    renderInventory(npmPackages, rustCrates),
    "",
    "The project itself is licensed under Apache-2.0; see `LICENSE` and",
    "`NOTICE`. This file covers only third-party components.",
    "",
  ].join("\n");
}

// Compare as multisets of lines, so a changed row reports one removal and one
// addition and duplicate identical rows keep their counts.
export function summariseDiff(expected, actual) {
  const counts = new Map();
  for (const line of expected.split(/\r?\n/)) {
    counts.set(line, (counts.get(line) ?? 0) + 1);
  }
  for (const line of actual.split(/\r?\n/)) {
    counts.set(line, (counts.get(line) ?? 0) - 1);
  }

  const removed = [];
  const added = [];
  for (const [line, count] of counts) {
    if (count > 0) removed.push(line);
    if (count < 0) added.push(line);
  }
  removed.sort(compareText);
  added.sort(compareText);

  const LIMIT = 20;
  const lines = [
    `  lines only in the committed file: ${removed.length}`,
    `  lines only in the generated inventory: ${added.length}`,
  ];
  for (const line of removed.slice(0, LIMIT)) lines.push(`  - ${line}`);
  if (removed.length > LIMIT) {
    lines.push(`  - ... ${removed.length - LIMIT} more`);
  }
  for (const line of added.slice(0, LIMIT)) lines.push(`  + ${line}`);
  if (added.length > LIMIT) {
    lines.push(`  + ... ${added.length - LIMIT} more`);
  }
  return lines.join("\n");
}

export function validateRequiredComponents(npmPackages, rustCrates) {
  const problems = [];

  const notice = readFileSync(noticePath, "utf8");
  for (const component of REQUIRED_NOTICE_COMPONENTS) {
    if (!notice.includes(component)) {
      problems.push(`NOTICE is missing the required component ${component}`);
    }
  }
  for (const required of ["LICENSE", "THIRD_PARTY_NOTICES.md", "Apache-2.0"]) {
    if (!notice.includes(required)) {
      problems.push(`NOTICE is missing the required reference ${required}`);
    }
  }

  const license = readFileSync(licensePath, "utf8");
  for (const required of [
    "Apache License",
    "Version 2.0, January 2004",
    "END OF TERMS AND CONDITIONS",
  ]) {
    if (!license.includes(required)) {
      problems.push(`LICENSE is missing the expected Apache-2.0 text: ${required}`);
    }
  }

  const npmNames = new Set(npmPackages.map((entry) => entry.name));
  const rustNames = new Set(rustCrates.map((entry) => entry.name));
  for (const required of REQUIRED_INVENTORY_COMPONENTS) {
    const names = required.ecosystem === "npm" ? npmNames : rustNames;
    if (!names.has(required.name)) {
      problems.push(
        `generated inventory is missing the ${required.ecosystem} component ` +
        `${required.name}`,
      );
    }
  }

  return problems;
}

function main(argv) {
  const checkIndex = argv.indexOf("--check");
  const check = checkIndex !== -1;
  let outputPath = defaultOutput;
  if (check) {
    const candidate = argv[checkIndex + 1];
    if (candidate && !candidate.startsWith("--")) {
      outputPath = path.resolve(candidate);
    }
  }

  const lock = JSON.parse(readFileSync(packageLockPath, "utf8"));
  const npmPackages = collectNpmPackages(lock);
  const rustCrates = collectRustCrates(collectCargoMetadata());
  const generated = renderDocument(npmPackages, rustCrates);

  const problems = validateRequiredComponents(npmPackages, rustCrates);
  if (problems.length > 0) {
    console.error("licence inventory failed:");
    for (const problem of problems) console.error(`  ${problem}`);
    process.exitCode = 1;
    return;
  }

  if (!check) {
    writeFileSync(outputPath, generated);
    console.log(
      `wrote ${path.relative(root, outputPath)} ` +
      `(${npmPackages.length} npm packages, ${rustCrates.length} Rust crates)`,
    );
    return;
  }

  if (!existsSync(outputPath)) {
    console.error(
      `licence inventory check failed: ${path.relative(root, outputPath)} is missing`,
    );
    console.error("Run `npm run licenses` to create it.");
    process.exitCode = 1;
    return;
  }

  const committed = readFileSync(outputPath, "utf8");
  if (committed === generated) {
    console.log(
      `licence inventory check passed: ${path.relative(root, outputPath)} ` +
      `matches the lockfiles (${npmPackages.length} npm packages, ` +
      `${rustCrates.length} Rust crates)`,
    );
    return;
  }

  console.error(
    `licence inventory check failed: ${path.relative(root, outputPath)} ` +
    "does not match the lockfiles",
  );
  console.error(summariseDiff(committed, generated));
  console.error("Run `npm run licenses` to regenerate the inventory.");
  process.exitCode = 1;
}

const invokedDirectly =
  process.argv[1] !== undefined &&
  path.resolve(process.argv[1]) === fileURLToPath(import.meta.url);

if (invokedDirectly) {
  main(process.argv.slice(2));
}
