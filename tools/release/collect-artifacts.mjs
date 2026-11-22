#!/usr/bin/env node
// Collect one platform's built artifacts under their canonical release names.
//
// Usage:
//   node tools/release/collect-artifacts.mjs --tag v0.25.0 --kind windows --out dist-release
//   node tools/release/collect-artifacts.mjs --tag v0.25.0 --kind android --out dist-release
//   node tools/release/collect-artifacts.mjs --tag v0.25.0 --kind firmware --out dist-release
//   node tools/release/collect-artifacts.mjs --tag v0.25.0 --kind browser --out dist-release
//
// Every build job runs this immediately after the platform build, so the
// workflow does not repeat the naming rules and the assembly job can look for
// one known name per artifact.
import { copyFileSync, existsSync, mkdirSync } from "node:fs";
import path from "node:path";
import {
  buildBrowserArchive,
  buildFirmwareImages,
  defaultArtifactDirectories,
  locateApplicationArtifacts,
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
const kind = option(args, "--kind");
const outDirectory = option(args, "--out");
const knownKinds = ["windows", "linux", "android", "firmware", "browser"];

if (!tag || !kind || !outDirectory || !knownKinds.includes(kind)) {
  console.error(
    "usage: node tools/release/collect-artifacts.mjs --tag <tag> " +
      "--kind <windows|linux|android|firmware|browser> --out <directory>",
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

const directories = defaultArtifactDirectories(repositoryRoot);
const bundleDirectory = option(args, "--bundle-dir");
if (bundleDirectory) {
  directories.windows = bundleDirectory;
  directories.linux = bundleDirectory;
}
const firmwareDirectory = option(args, "--build-dir");
if (firmwareDirectory) directories.firmware = firmwareDirectory;
const distPath = option(args, "--dist");
if (distPath) directories.browserDist = distPath;

mkdirSync(outDirectory, { recursive: true });
const collected = [];

try {
  if (kind === "browser") {
    const built = buildBrowserArchive({
      plan,
      distPath: directories.browserDist,
      outDirectory,
    });
    collected.push(built.archive.name);
  } else if (kind === "firmware") {
    if (!plan.buildFirmware) {
      throw new Error(
        `tag ${tag} is application-only; firmware is not built for this release`,
      );
    }
    const built = buildFirmwareImages({
      root: repositoryRoot,
      plan,
      buildDirectory: directories.firmware,
      outDirectory,
    });
    collected.push(...built.entries.map((entry) => entry.name));
  } else {
    const platforms = [kind === "windows" ? "windows" : kind === "linux" ? "linux" : "android"];
    const { located } = locateApplicationArtifacts({
      plan,
      directories,
      allowDebugApk: flag(args, "--allow-debug-apk"),
      androidApk: option(args, "--android-apk"),
      platforms,
    });
    for (const item of located) {
      const destination = path.join(outDirectory, item.name);
      copyFileSync(item.source, destination);
      collected.push(item.name);
    }
  }
} catch (error) {
  console.error(`artifact collection failed: ${error.message}`);
  process.exit(1);
}

for (const name of collected) {
  const filePath = path.join(outDirectory, name);
  if (!existsSync(filePath)) {
    console.error(`artifact collection failed: ${filePath} was not written`);
    process.exit(1);
  }
  console.log(name);
}
