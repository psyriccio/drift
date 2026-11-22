#!/usr/bin/env node
// Resolve and validate a release tag against the version sources.
//
// Usage:
//   node tools/release/resolve-tag.mjs v0.25.0
//   node tools/release/resolve-tag.mjs v0.25.0-app.0.1.1 --github-output "$GITHUB_OUTPUT"
//
// The workflow uses this as the first gate: an invalid tag or a tag that does
// not match firmware/CMakeLists.txt and web/src/app/version.js fails before any
// artifact is built.
import { appendFileSync } from "node:fs";
import { resolveRelease } from "./version.mjs";

function option(args, name) {
  const index = args.indexOf(name);
  return index === -1 ? null : args[index + 1] ?? null;
}

const args = process.argv.slice(2);
const tag = args.find((argument) => !argument.startsWith("--"));
if (!tag) {
  console.error(
    "usage: node tools/release/resolve-tag.mjs <tag> [--github-output <file>]",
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

const githubOutput = option(args, "--github-output");
if (githubOutput) {
  const outputs = {
    kind: plan.kind,
    app_version: plan.app.version,
    firmware_version: plan.firmware.version,
    protocol_version: String(plan.firmware.protocol),
    state_schema_version: String(plan.firmware.stateSchema),
    scene_schema_version: plan.firmware.sceneSchema.text,
    build_firmware: String(plan.buildFirmware),
    title: plan.title,
  };
  appendFileSync(
    githubOutput,
    Object.entries(outputs)
      .map(([key, value]) => `${key}=${value}`)
      .join("\n") + "\n",
  );
}

console.log(
  [
    `tag: ${plan.tag} (${plan.kind})`,
    `title: ${plan.title}`,
    `application: ${plan.app.version} (protocol ${plan.app.protocol}, Scene schema ${plan.app.sceneSchema.text})`,
    `firmware: ${plan.firmware.version} (protocol ${plan.firmware.protocol}, STATE schema ${plan.firmware.stateSchema}, Scene schema ${plan.firmware.sceneSchema.text})`,
    `build firmware: ${plan.buildFirmware ? "yes" : "no"}`,
    `android versionCode: ${plan.app.android.versionCode}`,
  ].join("\n"),
);
