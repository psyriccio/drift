#!/usr/bin/env node
// Assemble a complete release directory from artifacts that already exist.
//
// Usage:
//   node tools/release/assemble-release.mjs --tag v0.25.0 --from-existing
//   node tools/release/assemble-release.mjs --tag v0.25.0-app.0.1.1 \
//     --artifacts-dir downloaded --out release/v0.25.0-app.0.1.1
//   node tools/release/assemble-release.mjs --tag v0.25.0 --dry-run
//
// The script never builds an application binary. It copies what the platform
// builds produced, merges the firmware images from the PlatformIO output,
// writes release-notes.md and manifest.json, and finally SHA256SUMS over every
// other file in the directory. Binaries therefore exist only in the release
// directory and as release assets.
import path from "node:path";
import {
  assembleRelease,
  defaultArtifactDirectories,
} from "./artifacts.mjs";
import { repositoryRoot, resolveRelease } from "./version.mjs";

function option(args, name, fallback = null) {
  const index = args.indexOf(name);
  return index === -1 ? fallback : args[index + 1] ?? fallback;
}

function flag(args, name) {
  return args.includes(name);
}

const args = process.argv.slice(2);
const tag = option(args, "--tag");
if (!tag) {
  console.error(
    "usage: node tools/release/assemble-release.mjs --tag <tag> " +
      "[--out <directory>] [--artifacts-dir <directory>] [--app-only] " +
      "[--from-existing] [--dry-run] [--allow-debug-apk]",
  );
  process.exit(2);
}

let plan;
try {
  plan = resolveRelease(tag);
} catch (error) {
  console.error(`release tag rejected: ${error.message}`);
  process.exit(1);
}

if (flag(args, "--app-only") && plan.kind !== "app-only") {
  console.error(
    `--app-only requires an application-only tag such as v${plan.firmware.version}-app.${plan.app.version}; ` +
      `${tag} is a paired tag`,
  );
  process.exit(1);
}

const directories = defaultArtifactDirectories(repositoryRoot);
const windowsDirectory = option(args, "--windows-dir");
if (windowsDirectory) directories.windows = windowsDirectory;
const linuxDirectory = option(args, "--linux-dir");
if (linuxDirectory) directories.linux = linuxDirectory;
const androidDirectory = option(args, "--android-dir");
if (androidDirectory) directories.android = androidDirectory;
const firmwareDirectory = option(args, "--firmware-dir");
if (firmwareDirectory) directories.firmware = firmwareDirectory;
const distPath = option(args, "--dist");
if (distPath) directories.browserDist = distPath;

const outDirectory = path.resolve(
  option(args, "--out", path.join("release", tag)),
);
const dryRun = flag(args, "--dry-run");

let result;
try {
  result = assembleRelease({
    root: repositoryRoot,
    plan,
    outDirectory,
    artifactsDirectory: option(args, "--artifacts-dir"),
    allowDebugApk: flag(args, "--allow-debug-apk"),
    browserArchive: option(args, "--browser-archive"),
    directories,
    dryRun,
  });
} catch (error) {
  console.error(`release assembly failed: ${error.message}`);
  process.exit(1);
}

if (dryRun) {
  console.log(`release plan for ${plan.tag} (${plan.kind}) -> ${outDirectory}`);
  console.log(
    `application ${plan.app.version}, firmware ${plan.firmware.version}, ` +
      `protocol ${plan.firmware.protocol}, STATE schema ${plan.firmware.stateSchema}, ` +
      `Scene schema ${plan.firmware.sceneSchema.text}`,
  );
  for (const item of result.planned) {
    const warning = item.warning ? ` (${item.warning})` : "";
    console.log(
      `  include ${item.name} <- ${item.source ?? item.generate}${warning}`,
    );
  }
  for (const item of result.skipped) {
    console.log(`  skip    ${item.id}: ${item.reason}`);
  }
  console.log("dry run: no files written");
  process.exit(0);
}

console.log(`release assembled in ${result.outDirectory}`);
for (const name of result.written) console.log(`  ${name}`);
if (result.skipped.length > 0) {
  console.log("skipped:");
  for (const item of result.skipped) console.log(`  ${item.id}: ${item.reason}`);
}
console.log("");
console.log(result.checksumText);
