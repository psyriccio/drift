// Release pipeline checks.
//
// These tests need no GitHub, no signing secrets and no rebuild of the desktop
// artifacts. They cover tag parsing, the version matrix, paired versus
// application-only artifact sets, canonical names, checksum stability, the
// release notes, the workflow's structure and the repository's ignore rules.
import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { createHash } from "node:crypto";
import {
  existsSync,
  mkdirSync,
  mkdtempSync,
  readFileSync,
  rmSync,
  writeFileSync,
} from "node:fs";
import os from "node:os";
import path from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";
import {
  APP_ARTIFACT_SPECS,
  applicationArtifactName,
  assembleRelease,
  buildBrowserArchive,
  buildFirmwareImages,
  expectedApplicationArtifacts,
  firmwareArtifactNames,
  readPartitionLayout,
  releaseJson,
  sha256File,
} from "../../tools/release/artifacts.mjs";
import { parseYaml } from "../../tools/release/mini-yaml.mjs";
import {
  androidVersionCode,
  parseReleaseTag,
  readVersionSources,
  resolveRelease,
} from "../../tools/release/version.mjs";
import { createZip } from "../../tools/release/zip.mjs";

const here = path.dirname(fileURLToPath(import.meta.url));
const root = path.resolve(here, "..", "..");
const readText = (relative) => readFileSync(path.join(root, relative), "utf8");
const sources = readVersionSources(root);
const paired = resolveRelease(`v${sources.firmware.version}`, root);
const appOnly = resolveRelease(
  `v${sources.firmware.version}-app.${sources.app.version}`,
  root,
);

function temporaryDirectory() {
  return mkdtempSync(path.join(os.tmpdir(), "drift-release-test-"));
}

function hash(buffer) {
  return createHash("sha256").update(buffer).digest("hex");
}

function writeSyntheticArtifacts(directory, plan, { firmware = true } = {}) {
  mkdirSync(directory, { recursive: true });
  for (const { spec, name } of expectedApplicationArtifacts(plan)) {
    if (spec.id === "browser-archive") {
      writeFileSync(
        path.join(directory, name),
        createZip([
          { name: "index.html", data: "<!doctype html><title>fixture</title>" },
          { name: "release.json", data: releaseJson(plan) },
        ]),
      );
    } else {
      writeFileSync(
        path.join(directory, name),
        Buffer.from(`fixture bytes for ${name}\n`),
      );
    }
  }
  if (firmware && plan.buildFirmware) {
    const names = firmwareArtifactNames(plan);
    writeFileSync(path.join(directory, names.application), Buffer.from([0xe9, 1, 2, 3]));
    writeFileSync(path.join(directory, names.full), Buffer.from([0xe9, 4, 5, 6]));
  }
}

function parseChecksums(text) {
  return text
    .trim()
    .split(/\r?\n/)
    .map((line) => {
      const match = /^([0-9a-f]{64}) {2}(.+)$/.exec(line);
      assert.ok(match, `malformed checksum line: ${line}`);
      return { hash: match[1], name: match[2] };
    });
}

test("release tags resolve paired and application-only forms", () => {
  const pairedTag = parseReleaseTag("v0.25.0");
  assert.equal(pairedTag.kind, "paired");
  assert.equal(pairedTag.firmwareVersion, "0.25.0");
  assert.equal(pairedTag.tagAppVersion, null);
  assert.equal(pairedTag.preRelease, false);

  const applicationTag = parseReleaseTag("v0.25.0-app.0.1.0");
  assert.equal(applicationTag.kind, "app-only");
  assert.equal(applicationTag.firmwareVersion, "0.25.0");
  assert.equal(applicationTag.tagAppVersion, "0.1.0");

  const firmwarePrerelease = parseReleaseTag("v0.26.0-rc.1");
  assert.equal(firmwarePrerelease.kind, "paired");
  assert.equal(firmwarePrerelease.firmwareVersion, "0.26.0-rc.1");
  assert.equal(firmwarePrerelease.preRelease, true);

  const applicationPrerelease = parseReleaseTag("v0.26.0-rc.1-app.0.2.0-beta.2");
  assert.equal(applicationPrerelease.kind, "app-only");
  assert.equal(applicationPrerelease.firmwareVersion, "0.26.0-rc.1");
  assert.equal(applicationPrerelease.tagAppVersion, "0.2.0-beta.2");

  for (const invalid of [
    "",
    "0.25.0",
    "v0.25",
    "v0.25.0.1",
    "v0.25.0+build.7",
    "v0.25.0-app.1",
    "v0.25.0-app.0.1",
    "v0.25.0-app.0.1.0+build.7",
    "release-v0.25.0",
  ]) {
    assert.throws(
      () => parseReleaseTag(invalid),
      /not recognised|empty|ambiguous/,
      `${invalid} should be rejected`,
    );
  }

  assert.throws(
    () => parseReleaseTag("v0.25.0-app.foo"),
    /ambiguous|not recognised/,
    "a firmware pre-release starting with app. must not be mistaken for a release",
  );
});

test("the version matrix comes from the real sources and agrees across binaries", () => {
  assert.match(sources.firmware.version, /^\d+\.\d+\.\d+(?:-[0-9A-Za-z.-]+)?$/);
  assert.match(sources.app.version, /^\d+\.\d+\.\d+(?:-[0-9A-Za-z.-]+)?$/);
  assert.ok(sources.firmware.protocol > 0);
  assert.equal(sources.firmware.protocol, sources.app.protocol);
  assert.ok(sources.firmware.stateSchema > 0);
  assert.equal(sources.firmware.sceneSchema.text, sources.app.sceneSchema.text);
  assert.equal(
    sources.app.android.versionCode,
    androidVersionCode(sources.app.version),
  );
  assert.equal(androidVersionCode("1.2.3"), 1_002_003);
  assert.equal(androidVersionCode("0.25.0"), 25_000);

  assert.equal(paired.kind, "paired");
  assert.equal(paired.buildFirmware, true);
  assert.equal(paired.app.version, sources.app.version);
  assert.equal(paired.firmware.version, sources.firmware.version);

  assert.equal(appOnly.kind, "app-only");
  assert.equal(appOnly.buildFirmware, false);
  assert.equal(appOnly.app.version, sources.app.version);
  assert.equal(appOnly.firmware.version, sources.firmware.version);
});

test("a tag that disagrees with the tree is refused", () => {
  assert.throws(
    () => resolveRelease("v9.9.9", root),
    /does not match|builds firmware/,
  );
  assert.throws(
    () => resolveRelease(`v${sources.firmware.version}-app.9.9.9`, root),
    /does not match|builds application/,
  );
});

test("application artifact names carry product, version, platform and architecture", () => {
  for (const spec of APP_ARTIFACT_SPECS) {
    const name = applicationArtifactName(paired, spec);
    assert.ok(name.startsWith("DRIFT-Controller-"), name);
    assert.ok(name.includes(paired.app.version), name);
    assert.ok(name.includes(spec.platform), name);
    assert.ok(name.includes(spec.architecture), name);
    assert.ok(name.endsWith(spec.extension), name);
  }

  const names = expectedApplicationArtifacts(paired).map((item) => item.name);
  assert.equal(new Set(names).size, names.length, "artifact names must be unique");
  assert.ok(
    names.some(
      (name) =>
        name ===
        `DRIFT-Controller-${sources.app.version}-windows-x64-setup.exe`,
    ),
  );
  assert.ok(
    names.some(
      (name) =>
        name ===
        `DRIFT-Controller-${sources.app.version}-linux-x86_64.AppImage`,
    ),
  );
  assert.ok(
    names.some(
      (name) =>
        name ===
        `DRIFT-Controller-${sources.app.version}-android-universal.apk`,
    ),
  );
  assert.ok(names.some((name) => name.endsWith("-browser-any.zip")));
});

test("paired releases include firmware and application-only releases do not", () => {
  const pairedFirmware = firmwareArtifactNames(paired);
  assert.equal(
    pairedFirmware.application,
    `DRIFT-firmware-${paired.firmware.version}-esp32s3.bin`,
  );
  assert.equal(
    pairedFirmware.full,
    `DRIFT-firmware-${paired.firmware.version}-esp32s3-full.bin`,
  );

  assert.equal(appOnly.buildFirmware, false);
  assert.equal(appOnly.kind, "app-only");
  assert.equal(paired.buildFirmware, true);
});

test("assembly copies canonical artifacts, writes notes and stable checksums", () => {
  const temporary = temporaryDirectory();
  try {
    const artifacts = path.join(temporary, "artifacts");
    writeSyntheticArtifacts(artifacts, paired);
    const first = path.join(temporary, "first");
    const second = path.join(temporary, "second");
    const firstResult = assembleRelease({
      root,
      plan: paired,
      outDirectory: first,
      artifactsDirectory: artifacts,
    });
    const secondResult = assembleRelease({
      root,
      plan: paired,
      outDirectory: second,
      artifactsDirectory: artifacts,
    });

    assert.equal(
      readFileSync(path.join(first, "SHA256SUMS"), "utf8"),
      readFileSync(path.join(second, "SHA256SUMS"), "utf8"),
      "the checksum file must be stable across runs",
    );
    assert.equal(
      readFileSync(path.join(first, "release-notes.md"), "utf8"),
      readFileSync(path.join(second, "release-notes.md"), "utf8"),
    );

    const checksums = parseChecksums(firstResult.checksumText);
    const files = firstResult.written;
    assert.equal(checksums.length, files.length);
    for (const entry of checksums) {
      assert.equal(
        sha256File(path.join(first, entry.name)),
        entry.hash,
        `${entry.name} checksum must match`,
      );
    }

    for (const { name } of expectedApplicationArtifacts(paired)) {
      assert.ok(files.includes(name), `${name} must be included`);
    }
    for (const name of Object.values(firmwareArtifactNames(paired))) {
      assert.ok(files.includes(name), `${name} must be included`);
    }
    assert.ok(files.includes("release-notes.md"));
    assert.ok(files.includes("manifest.json"));
    assert.ok(!files.some((name) => name.startsWith("site/")));

    const manifest = JSON.parse(readFileSync(path.join(first, "manifest.json"), "utf8"));
    assert.equal(manifest.tag, paired.tag);
    assert.equal(manifest.releaseKind, "paired");
    assert.equal(manifest.applicationVersion, paired.app.version);
    assert.equal(manifest.firmwareVersion, paired.firmware.version);
    assert.equal(manifest.controlProtocolVersion, paired.firmware.protocol);
    assert.equal(manifest.stateSchemaVersion, paired.firmware.stateSchema);
    assert.equal(manifest.sceneSchemaVersion, paired.firmware.sceneSchema.text);
    assert.equal(manifest.firmwareBuilt, true);
    assert.deepEqual(manifest.skipped, []);
  } finally {
    rmSync(temporary, { recursive: true, force: true });
  }
});

test("application-only assembly skips firmware and says so", () => {
  const temporary = temporaryDirectory();
  try {
    const artifacts = path.join(temporary, "artifacts");
    writeSyntheticArtifacts(artifacts, appOnly, { firmware: false });
    const outDirectory = path.join(temporary, "release");
    const result = assembleRelease({
      root,
      plan: appOnly,
      outDirectory,
      artifactsDirectory: artifacts,
    });

    assert.ok(
      result.skipped.some((item) => item.id === "firmware"),
      "firmware must be reported as skipped",
    );
    for (const name of Object.values(firmwareArtifactNames(appOnly))) {
      assert.ok(!existsSync(path.join(outDirectory, name)), `${name} must be absent`);
      assert.ok(!result.written.includes(name));
    }

    const notes = readFileSync(path.join(outDirectory, "release-notes.md"), "utf8");
    assert.match(notes, /application-only release/i);
    assert.match(notes, /unchanged/i);
    assert.match(notes, /Firmware\n\nThis is an application-only release/);
    const manifest = JSON.parse(
      readFileSync(path.join(outDirectory, "manifest.json"), "utf8"),
    );
    assert.equal(manifest.firmwareBuilt, false);
    assert.ok(manifest.skipped.some((item) => item.id === "firmware"));
  } finally {
    rmSync(temporary, { recursive: true, force: true });
  }
});

test("release notes state all versions and the compatibility decision", () => {
  const temporary = temporaryDirectory();
  try {
    const artifacts = path.join(temporary, "artifacts");
    writeSyntheticArtifacts(artifacts, paired);
    const outDirectory = path.join(temporary, "release");
    assembleRelease({
      root,
      plan: paired,
      outDirectory,
      artifactsDirectory: artifacts,
    });
    const notes = readFileSync(path.join(outDirectory, "release-notes.md"), "utf8");

    assert.match(notes, /## Version compatibility/);
    assert.ok(notes.includes(paired.app.version));
    assert.ok(notes.includes(paired.firmware.version));
    assert.ok(notes.includes(String(paired.firmware.protocol)));
    assert.ok(notes.includes(String(paired.firmware.stateSchema)));
    assert.ok(notes.includes(paired.firmware.sceneSchema.text));
    assert.match(notes, /compatible/i);
    assert.match(notes, /SHA256SUMS/);
    assert.match(notes, /esptool\.py --chip esp32s3/);
    assert.match(notes, new RegExp(`0x${(0x90000).toString(16)}`));
  } finally {
    rmSync(temporary, { recursive: true, force: true });
  }
});

test("dry-run writes nothing and reports missing artifacts", () => {
  const temporary = temporaryDirectory();
  try {
    const outDirectory = path.join(temporary, "release");
    const result = assembleRelease({
      root,
      plan: paired,
      outDirectory,
      artifactsDirectory: path.join(temporary, "empty"),
      dryRun: true,
    });
    assert.ok(!existsSync(outDirectory), "dry-run must not create the release directory");
    assert.ok(result.skipped.length >= 6);
    assert.ok(result.skipped.some((item) => item.id === "firmware"));
  } finally {
    rmSync(temporary, { recursive: true, force: true });
  }
});

test("firmware images merge at the partition offsets", () => {
  const temporary = temporaryDirectory();
  try {
    const buildDirectory = path.join(temporary, "build");
    mkdirSync(path.join(buildDirectory, "bootloader"), { recursive: true });
    mkdirSync(path.join(buildDirectory, "partition_table"), { recursive: true });
    const bootloader = Buffer.alloc(0x6000, 0x11);
    bootloader[0] = 0xe9;
    const partitionTable = Buffer.alloc(0xc00, 0x22);
    partitionTable.writeUInt16LE(0x50aa, 0);
    const application = Buffer.alloc(0x1000, 0x33);
    application[0] = 0xe9;
    writeFileSync(path.join(buildDirectory, "bootloader", "bootloader.bin"), bootloader);
    writeFileSync(
      path.join(buildDirectory, "partition_table", "partition-table.bin"),
      partitionTable,
    );
    writeFileSync(path.join(buildDirectory, "firmware.bin"), application);
    writeFileSync(
      path.join(buildDirectory, "project_description.json"),
      JSON.stringify({ project_version: paired.firmware.version }),
    );

    const outDirectory = path.join(temporary, "firmware");
    const layout = readPartitionLayout(root);
    const result = buildFirmwareImages({
      root,
      plan: paired,
      buildDirectory,
      outDirectory,
    });
    assert.equal(result.offsets.bootloader, 0);
    assert.equal(result.offsets.partitionTable, 0x8000);
    assert.equal(result.offsets.application, layout.application.offset);

    const names = firmwareArtifactNames(paired);
    assert.deepEqual(
      readFileSync(path.join(outDirectory, names.application)),
      application,
    );
    const merged = readFileSync(path.join(outDirectory, names.full));
    assert.equal(merged[0], 0xe9);
    assert.equal(merged[0x8000], 0xaa);
    assert.equal(merged[0x8001], 0x50);
    assert.equal(merged[layout.application.offset], 0xe9);

    assert.throws(
      () =>
        buildFirmwareImages({
          root,
          plan: appOnly,
          buildDirectory,
          outDirectory,
        }),
      /only built for paired/,
    );
  } finally {
    rmSync(temporary, { recursive: true, force: true });
  }
});

test("browser archive and Pages manifest are deterministic and self-contained", () => {
  const temporary = temporaryDirectory();
  try {
    const first = path.join(temporary, "first");
    const second = path.join(temporary, "second");
    const firstResult = buildBrowserArchive({
      plan: paired,
      distPath: path.join(root, "web", "dist", "index.html"),
      outDirectory: first,
    });
    const secondResult = buildBrowserArchive({
      plan: paired,
      distPath: path.join(root, "web", "dist", "index.html"),
      outDirectory: second,
    });
    assert.deepEqual(
      readFileSync(firstResult.archive.source),
      readFileSync(secondResult.archive.source),
      "the browser archive must be byte-stable",
    );
    assert.ok(existsSync(path.join(first, "site", "index.html")));
    const manifest = JSON.parse(readFileSync(path.join(first, "site", "release.json"), "utf8"));
    assert.equal(manifest.applicationVersion, paired.app.version);
    assert.equal(manifest.firmwareVersion, paired.firmware.version);
    assert.equal(manifest.controlProtocolVersion, paired.firmware.protocol);
    assert.equal(manifest.stateSchemaVersion, paired.firmware.stateSchema);
    assert.equal(manifest.sceneSchemaVersion, paired.firmware.sceneSchema.text);
    assert.equal(manifest.releaseKind, "paired");
  } finally {
    rmSync(temporary, { recursive: true, force: true });
  }
});

function workflow() {
  return parseYaml(readText(".github/workflows/release.yml"));
}

function jobSteps(job) {
  return job.steps ?? [];
}

function allSteps(parsed) {
  return Object.values(parsed.jobs).flatMap((job) => jobSteps(job));
}

test("the release workflow parses and triggers on release tags", () => {
  const parsed = workflow();
  assert.deepEqual(Object.keys(parsed.jobs).sort(), [
    "android",
    "browser",
    "firmware",
    "linux",
    "pages",
    "prepare",
    "release",
    "windows",
  ]);
  assert.deepEqual(parsed.on.push.tags, ["v*.*.*", "v*-app.*"]);
  assert.equal(parsed.on.pull_request, undefined);
  assert.deepEqual(parsed.permissions, { contents: "read" });
  assert.equal(parsed.jobs.prepare.outputs.build_firmware.includes("build_firmware"), true);

  const prepareRun = jobSteps(parsed.jobs.prepare).map((step) => step.run ?? "").join("\n");
  assert.match(prepareRun, /npm run release:resolve/);
  assert.match(prepareRun, /--github-output/);
});

test("the release workflow uses the documented npm scripts and existing files", () => {
  const parsed = JSON.parse(readText("package.json"));
  const parsedWorkflow = workflow();
  const runs = allSteps(parsedWorkflow)
    .map((step) => step.run ?? "")
    .join("\n");

  for (const match of runs.matchAll(/npm run ([A-Za-z0-9:_-]+)/g)) {
    assert.ok(
      parsed.scripts[match[1]],
      `workflow runs missing npm script ${match[1]}`,
    );
  }
  for (const match of runs.matchAll(/node (tools\/[A-Za-z0-9./-]+)/g)) {
    assert.ok(
      existsSync(path.join(root, match[1])),
      `workflow runs missing file ${match[1]}`,
    );
  }
  for (const relative of [
    ".github/workflows/release.yml",
    "tools/release/version.mjs",
    "tools/release/artifacts.mjs",
    "tools/release/assemble-release.mjs",
    "tools/release/collect-artifacts.mjs",
    "tools/release/resolve-tag.mjs",
  ]) {
    assert.ok(existsSync(path.join(root, relative)), `${relative} must exist`);
  }
});

test("the release workflow keeps least privilege and isolates Android secrets", () => {
  const parsed = workflow();
  assert.equal(parsed.jobs.prepare.permissions, undefined);
  assert.equal(parsed.jobs.browser.permissions, undefined);
  assert.deepEqual(parsed.jobs.release.permissions, { contents: "write" });
  assert.deepEqual(parsed.jobs.pages.permissions, {
    pages: "write",
    "id-token": "write",
  });

  const raw = readText(".github/workflows/release.yml");
  const secretNames = [
    ...raw.matchAll(/secrets\.([A-Z0-9_]+)/g),
  ].map((match) => match[1]);
  assert.deepEqual([...new Set(secretNames)].sort(), [
    "DRIFT_ANDROID_KEYSTORE_BASE64",
    "DRIFT_ANDROID_KEYSTORE_PASSWORD",
    "DRIFT_ANDROID_KEY_ALIAS",
    "DRIFT_ANDROID_KEY_PASSWORD",
  ]);

  const androidText = JSON.stringify(parsed.jobs.android);
  for (const name of new Set(secretNames)) {
    assert.ok(
      androidText.includes(name),
      `the Android job must reference ${name}`,
    );
  }
  // Secrets must not leak into the prepare, browser, windows, linux, firmware,
  // release or pages jobs.
  for (const jobName of [
    "prepare",
    "browser",
    "windows",
    "linux",
    "firmware",
    "release",
    "pages",
  ]) {
    assert.doesNotMatch(
      JSON.stringify(parsed.jobs[jobName]),
      /secrets\./,
      `${jobName} must not read secrets`,
    );
  }

  const androidSteps = jobSteps(parsed.jobs.android);
  const guard = androidSteps.find((step) =>
    /Require the Android release signing secrets/.test(step.name ?? ""),
  );
  assert.ok(guard, "the Android job must fail clearly without signing secrets");
  assert.match(guard.run, /DRIFT_ANDROID_KEYSTORE_BASE64/);
  assert.match(guard.run, /DRIFT_ANDROID_KEYSTORE_PASSWORD/);
  assert.match(guard.run, /DRIFT_ANDROID_KEY_ALIAS/);
  assert.match(guard.run, /DRIFT_ANDROID_KEY_PASSWORD/);
  assert.match(guard.run, /refusing to publish an unsigned APK/);
  assert.match(guard.run, /test "\$missing" -eq 0/);

  assert.doesNotMatch(raw, /TAURI_SIGNING|APPLE_CERTIFICATE|GITHUB_TOKEN:/);
});

test("the release workflow builds every platform and gates publication on all of them", () => {
  const parsed = workflow();
  const runOf = (jobName) =>
    jobSteps(parsed.jobs[jobName])
      .map((step) => step.run ?? "")
      .join("\n");

  assert.match(runOf("browser"), /--kind browser/);
  assert.match(runOf("windows"), /npm run tauri:build\b/);
  assert.match(runOf("windows"), /--kind windows/);
  assert.match(runOf("linux"), /npm run tauri:build:linux\b/);
  assert.match(runOf("linux"), /--kind linux/);
  assert.match(runOf("android"), /npm run tauri:build:android\b/);
  assert.match(runOf("android"), /--kind android/);
  assert.match(runOf("firmware"), /platformio==6\.2\.0/);
  assert.match(runOf("firmware"), /platformio run -d firmware -e esp32s3/);
  assert.match(runOf("firmware"), /--kind firmware/);
  assert.match(runOf("release"), /npm run release:assemble/);
  assert.match(runOf("release"), /--from-existing/);
  assert.match(runOf("release"), /--artifacts-dir artifacts/);
  assert.match(runOf("release"), /gh release create/);
  assert.match(runOf("release"), /--notes-file release\/release-notes\.md/);

  assert.match(parsed.jobs.firmware.if, /build_firmware == 'true'/);
  assert.deepEqual(parsed.jobs.release.needs, [
    "prepare",
    "browser",
    "windows",
    "linux",
    "android",
    "firmware",
  ]);
  assert.match(parsed.jobs.release.if, /needs\.firmware\.result == 'skipped'/);

  const uses = allSteps(parsed)
    .map((step) => step.uses ?? "")
    .filter(Boolean);
  for (const action of uses) {
    if (action.startsWith("actions/checkout@")) {
      assert.equal(action, "actions/checkout@v7");
    }
    if (action.startsWith("actions/setup-node@")) {
      assert.equal(action, "actions/setup-node@v7");
    }
  }
  assert.ok(uses.some((action) => action.startsWith("actions/upload-artifact@")));
  assert.ok(uses.some((action) => action.startsWith("actions/download-artifact@")));
  assert.ok(uses.some((action) => action.startsWith("actions/upload-pages-artifact@")));
  assert.ok(uses.includes("actions/deploy-pages@v5"));
  for (const action of uses.filter((value) =>
    value.startsWith("actions/upload-artifact@"),
  )) {
    assert.equal(action, "actions/upload-artifact@v7");
  }
  for (const action of uses.filter((value) =>
    value.startsWith("actions/download-artifact@"),
  )) {
    assert.equal(action, "actions/download-artifact@v8");
  }
  assert.ok(
    uses.every(
      (action) =>
        !action.startsWith("actions/upload-pages-artifact@") ||
        action === "actions/upload-pages-artifact@v5",
    ),
  );
  assert.ok(
    uses.every(
      (action) =>
        !action.startsWith("actions/setup-java@") ||
        action === "actions/setup-java@v6",
    ),
  );
  assert.ok(uses.includes("android-actions/setup-android@v4"));
});

test("the Pages job deploys the staged browser site", () => {
  const parsed = workflow();
  assert.ok(
    jobSteps(parsed.jobs.browser).some(
      (step) => step.uses === "actions/upload-pages-artifact@v5",
    ),
  );
  assert.equal(parsed.jobs.pages.needs.includes("browser"), true);
  assert.equal(parsed.jobs.pages.needs.includes("release"), true);
  assert.match(parsed.jobs.pages.if, /needs\.release\.result == 'success'/);
  assert.equal(parsed.jobs.pages.environment.name, "github-pages");
  assert.ok(
    jobSteps(parsed.jobs.pages).some((step) => step.uses === "actions/deploy-pages@v5"),
  );
});

test("the CI workflow also parses and keeps its existing shape", () => {
  const parsed = parseYaml(readText(".github/workflows/ci.yml"));
  assert.deepEqual(Object.keys(parsed.jobs).sort(), [
    "firmware",
    "frontend",
    "host-tests",
    "licences",
    "linux-bundles",
    "rust",
  ]);
  assert.equal(parsed.permissions.contents, "read");
});

test("release output and signing material stay out of version control", () => {
  const gitignore = readText(".gitignore").split(/\r?\n/);
  for (const pattern of [
    "/release/", "/dist-release/", "*.jks", "*.keystore", "*.p12", "*.pfx",
  ]) {
    assert.ok(gitignore.includes(pattern), `.gitignore misses ${pattern}`);
  }
  assert.equal(
    gitignore.filter((line) => line === "release/").length,
    0,
    "the release-output ignore must not also hide tools/release",
  );

  const tracked = execFileSync("git", ["ls-files"], {
    cwd: root,
    encoding: "utf8",
  })
    .split(/\r?\n/)
    .filter(Boolean);
  for (const file of tracked) {
    assert.doesNotMatch(
      file,
      /(?:\.jks|\.keystore|\.p12|\.pfx|(?:^|\/)keystore\.properties)$/,
      `${file} must not be tracked`,
    );
  }
  for (const file of [
    "tools/release/artifacts.mjs",
    "tools/release/assemble-release.mjs",
    "tools/release/collect-artifacts.mjs",
    "tools/release/mini-yaml.mjs",
    "tools/release/resolve-tag.mjs",
    "tools/release/version.mjs",
    "tools/release/zip.mjs",
  ]) {
    assert.ok(tracked.includes(file), `${file} must be tracked for releases`);
  }
  assert.ok(
    existsSync(path.join(root, "src-tauri/gen/android/keystore.properties.example")),
    "the example file must stay in the repository",
  );
});

test("README documents the tag rules, local reproduction and Pages secure context", () => {
  const readme = readText("README.md");
  const section = readme.slice(readme.indexOf("## Release engineering"));
  assert.ok(section.length > 0);
  assert.match(section, /v<firmware>-app\.<application>/);
  assert.match(section, /application-only/i);
  assert.match(section, /npm run release:assemble/);
  assert.match(section, /python -m platformio run -d firmware -e esp32s3/);
  assert.match(readme, /esptool\.py --chip esp32s3/);
  assert.ok(
    readme.includes(
      `DRIFT-firmware-${sources.firmware.version}-esp32s3-full.bin`,
    ),
  );
  assert.match(section, /secure context/i);
  assert.match(section, /GitHub Pages/);
  assert.match(section, /release\//);
  assert.match(section, /DRIFT_ANDROID_KEYSTORE_PATH/);
  assert.doesNotMatch(section, /cdn\.|https:\/\/cdn/i);
});
