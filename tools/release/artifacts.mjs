// Release artifact collection, naming, notes and checksums.
//
// The canonical release contains application artifacts for Windows, Linux,
// Android and the browser, plus the firmware images for a paired release. Every
// application file name states the product, application version, platform and
// architecture. Firmware names state the product, firmware version and target;
// they deliberately do not change when only the application version changes.
import { createHash } from "node:crypto";
import {
  copyFileSync,
  existsSync,
  mkdirSync,
  readFileSync,
  readdirSync,
  rmSync,
  writeFileSync,
} from "node:fs";
import path from "node:path";
import { createZip } from "./zip.mjs";

export const PRODUCT = "DRIFT Controller";
export const PARTITION_TABLE_OFFSET = 0x8000;
export const CHECKSUM_FILE = "SHA256SUMS";
export const NOTES_FILE = "release-notes.md";
export const MANIFEST_FILE = "manifest.json";

/** The application artifacts every release must contain. */
export const APP_ARTIFACT_SPECS = [
  {
    id: "windows-nsis",
    label: "Windows NSIS installer",
    platform: "windows",
    architecture: "x64",
    qualifier: "setup",
    extension: ".exe",
    bundleSubdirectory: "nsis",
  },
  {
    id: "windows-msi",
    label: "Windows MSI installer",
    platform: "windows",
    architecture: "x64",
    qualifier: "",
    extension: ".msi",
    bundleSubdirectory: "msi",
  },
  {
    id: "linux-appimage",
    label: "Linux AppImage",
    platform: "linux",
    architecture: "x86_64",
    qualifier: "",
    extension: ".AppImage",
    bundleSubdirectory: "appimage",
  },
  {
    id: "linux-deb",
    label: "Linux deb package",
    platform: "linux",
    architecture: "x86_64",
    qualifier: "",
    extension: ".deb",
    bundleSubdirectory: "deb",
  },
  {
    id: "android-apk",
    label: "Android universal APK",
    platform: "android",
    architecture: "universal",
    qualifier: "",
    extension: ".apk",
    bundleSubdirectory: null,
  },
  {
    id: "browser-archive",
    label: "Self-contained browser archive",
    platform: "browser",
    architecture: "any",
    qualifier: "",
    extension: ".zip",
    bundleSubdirectory: null,
  },
];

export function applicationArtifactName(plan, spec) {
  const qualifier = spec.qualifier ? `-${spec.qualifier}` : "";
  return `${PRODUCT.replaceAll(" ", "-")}-${plan.app.version}-${spec.platform}-${spec.architecture}${qualifier}${spec.extension}`;
}

export function firmwareArtifactNames(plan) {
  const base = `DRIFT-firmware-${plan.firmware.version}-${plan.firmware.target}`;
  return {
    application: `${base}.bin`,
    full: `${base}-full.bin`,
  };
}

export function expectedApplicationArtifacts(plan) {
  return APP_ARTIFACT_SPECS.map((spec) => ({
    spec,
    name: applicationArtifactName(plan, spec),
  }));
}

export function releaseJson(plan) {
  return `${JSON.stringify(
    {
      product: PRODUCT,
      applicationVersion: plan.app.version,
      firmwareVersion: plan.firmware.version,
      controlProtocolVersion: plan.firmware.protocol,
      stateSchemaVersion: plan.firmware.stateSchema,
      sceneSchemaVersion: plan.firmware.sceneSchema.text,
      androidVersionCode: plan.app.android.versionCode,
      tag: plan.tag,
      releaseKind: plan.kind,
      firmwareIncluded: plan.buildFirmware,
    },
    null,
    2,
  )}\n`;
}

function compareNames(left, right) {
  if (left.name < right.name) return -1;
  if (left.name > right.name) return 1;
  return 0;
}

function sha256(buffer) {
  return createHash("sha256").update(buffer).digest("hex");
}

export function sha256File(filePath) {
  return sha256(readFileSync(filePath));
}

function walkFiles(directory) {
  if (!existsSync(directory)) return [];
  const found = [];
  for (const entry of readdirSync(directory, { withFileTypes: true })) {
    const fullPath = path.join(directory, entry.name);
    if (entry.isDirectory()) found.push(...walkFiles(fullPath));
    else if (entry.isFile()) found.push(fullPath);
  }
  return found;
}

function findSingle(directory, matches, label) {
  const candidates = walkFiles(directory).filter(matches);
  if (candidates.length === 0) {
    throw new Error(`no ${label} found under ${directory}`);
  }
  if (candidates.length > 1) {
    throw new Error(
      `expected one ${label} under ${directory}, found ${candidates.length}:\n` +
        candidates.map((file) => `  ${file}`).join("\n"),
    );
  }
  return candidates[0];
}

export function defaultArtifactDirectories(root) {
  return {
    windows: path.join(root, "src-tauri", "target", "release", "bundle"),
    linux: path.join(root, "src-tauri", "target", "release", "bundle"),
    android: path.join(
      root,
      "src-tauri",
      "gen",
      "android",
      "app",
      "build",
      "outputs",
      "apk",
    ),
    firmware: path.join(root, "firmware", ".pio", "build", "esp32s3"),
    browserDist: path.join(root, "web", "dist", "index.html"),
    browserRelease: path.join(root, "dist-release"),
  };
}

function isDebugOrUnsigned(filePath) {
  return /(?:^|[-_.])(debug|unsigned)(?:[-_.]|$)/i.test(path.basename(filePath));
}

/**
 * Locate the Windows, Linux and Android files produced by the normal build
 * commands. Directories may be overridden so the release job can assemble
 * downloaded artifacts without guessing.
 *
 * @returns {{located: Array<{spec: object, name: string, source: string}>,
 *   missing: Array<{spec: object, name: string}>}}
 */
export function locateApplicationArtifacts({
  plan,
  directories,
  allowDebugApk = false,
  androidApk = null,
  skipMissing = false,
  platforms = null,
}) {
  const located = [];
  const missing = [];
  for (const spec of APP_ARTIFACT_SPECS) {
    if (spec.platform === "browser") continue;
    if (platforms && !platforms.includes(spec.platform)) continue;
    const name = applicationArtifactName(plan, spec);

    if (spec.id === "android-apk") {
      let source = androidApk;
      if (!source) {
        const roots = [
          path.join(directories.android, "universal", "release"),
          path.join(directories.android, "release"),
          path.join(directories.android, "universal", "debug"),
          path.join(directories.android, "debug"),
        ];
        for (const directory of roots) {
          const candidates = walkFiles(directory).filter((file) =>
            file.toLowerCase().endsWith(".apk"),
          );
          if (candidates.length > 0) {
            source = candidates.sort()[0];
            break;
          }
        }
      }
      if (!source || !existsSync(source)) {
        if (skipMissing) {
          missing.push({ spec, name });
          continue;
        }
        throw new Error(
          `no Android APK found under ${directories.android}; build one with ` +
            "`npm run tauri:build:android` and the release signing secrets",
        );
      }
      if (!allowDebugApk && isDebugOrUnsigned(source)) {
        if (skipMissing) {
          located.push({
            spec,
            name,
            source,
            debugOrUnsigned: true,
          });
          continue;
        }
        throw new Error(
          `refusing ${path.basename(source)} as a release artifact: it is ` +
            "debug or unsigned. Provide the signed release APK or pass " +
            "--allow-debug-apk for a local sample build.",
        );
      }
      located.push({
        spec,
        name,
        source,
        debugOrUnsigned: isDebugOrUnsigned(source),
      });
      continue;
    }

    const base = directories[spec.platform];
    const directory = spec.bundleSubdirectory
      ? path.join(base, spec.bundleSubdirectory)
      : base;
    let source;
    try {
      source = findSingle(
        directory,
        (file) => file.toLowerCase().endsWith(spec.extension.toLowerCase()),
        spec.label,
      );
    } catch (error) {
      if (skipMissing) {
        missing.push({ spec, name });
        continue;
      }
      throw error;
    }
    located.push({ spec, name, source });
  }
  return { located, missing };
}

/**
 * Read the app offset from firmware/partitions.csv. The partition table offset
 * is the ESP-IDF default used by this project's sdkconfig.
 */
export function readPartitionLayout(root) {
  const partitionsPath = path.join(root, "firmware", "partitions.csv");
  const lines = readFileSync(partitionsPath, "utf8").split(/\r?\n/);
  let application = null;
  for (const line of lines) {
    const trimmed = line.trim();
    if (!trimmed || trimmed.startsWith("#")) continue;
    const columns = trimmed.split(",").map((column) => column.trim());
    if (columns.length < 5) continue;
    const [name, type, subtype, offsetText, sizeText] = columns;
    if (type === "app" || type === "0") {
      application = {
        name,
        subtype,
        offset: Number.parseInt(offsetText, 16),
        size: Number.parseInt(sizeText, 16),
      };
      break;
    }
  }
  if (!application || !Number.isFinite(application.offset)) {
    throw new Error(`no application partition found in ${partitionsPath}`);
  }
  return {
    partitionTableOffset: PARTITION_TABLE_OFFSET,
    application,
  };
}

function locateFirmwareInputs(buildDirectory) {
  const candidate = (relative, alternatives) => {
    for (const name of [relative, ...alternatives]) {
      const filePath = path.join(buildDirectory, name);
      if (existsSync(filePath)) return filePath;
    }
    return null;
  };
  const bootloader = candidate("bootloader.bin", [
    path.join("bootloader", "bootloader.bin"),
  ]);
  const partitionTable = candidate("partitions.bin", [
    path.join("partition_table", "partition-table.bin"),
  ]);
  const application = candidate("firmware.bin", ["drift.bin"]);
  const missing = [
    ["bootloader.bin", bootloader],
    ["partitions.bin", partitionTable],
    ["firmware.bin", application],
  ]
    .filter(([, file]) => !file)
    .map(([name]) => name);
  if (missing.length > 0) {
    throw new Error(
      `firmware build output ${buildDirectory} is missing ${missing.join(", ")}; ` +
        "run `python -m platformio run -d firmware -e esp32s3` first",
    );
  }
  return { bootloader, partitionTable, application };
}

/**
 * Merge the PlatformIO outputs into the two images the README documents:
 * the application image for an update at its partition offset, and a full
 * image for a first flash from offset 0.
 */
export function buildFirmwareImages({
  root,
  plan,
  buildDirectory,
  outDirectory,
}) {
  if (plan.kind !== "paired") {
    throw new Error("firmware images are only built for paired release tags");
  }
  const inputs = locateFirmwareInputs(buildDirectory);
  const layout = readPartitionLayout(root);

  const descriptionPath = path.join(buildDirectory, "project_description.json");
  if (existsSync(descriptionPath)) {
    const description = JSON.parse(readFileSync(descriptionPath, "utf8"));
    if (description.project_version !== plan.firmware.version) {
      throw new Error(
        `firmware build reports version ${description.project_version}, but ` +
          `the release plan is ${plan.firmware.version}; rebuild the firmware`,
      );
    }
  }

  const bootloader = readFileSync(inputs.bootloader);
  const partitionTable = readFileSync(inputs.partitionTable);
  const application = readFileSync(inputs.application);
  if (bootloader[0] !== 0xe9 || application[0] !== 0xe9) {
    throw new Error(
      `firmware image in ${buildDirectory} does not start with the ESP image magic 0xe9`,
    );
  }
  if (partitionTable.readUInt16LE(0) !== 0x50aa) {
    throw new Error(
      `partition table in ${buildDirectory} does not start with magic 0xaa50`,
    );
  }

  const names = firmwareArtifactNames(plan);
  const appPath = path.join(outDirectory, names.application);
  const fullPath = path.join(outDirectory, names.full);
  mkdirSync(outDirectory, { recursive: true });
  writeFileSync(appPath, application);

  const pieces = [
    { offset: 0, data: bootloader },
    { offset: layout.partitionTableOffset, data: partitionTable },
    { offset: layout.application.offset, data: application },
  ];
  const end = Math.max(...pieces.map((piece) => piece.offset + piece.data.length));
  const merged = Buffer.alloc(end, 0xff);
  for (const piece of pieces) {
    piece.data.copy(merged, piece.offset);
  }
  writeFileSync(fullPath, merged);

  return {
    offsets: {
      bootloader: 0,
      partitionTable: layout.partitionTableOffset,
      application: layout.application.offset,
    },
    entries: [
      {
        name: names.application,
        source: appPath,
        role: "firmware",
        platform: plan.firmware.target,
        architecture: plan.firmware.architecture,
      },
      {
        name: names.full,
        source: fullPath,
        role: "firmware",
        platform: plan.firmware.target,
        architecture: plan.firmware.architecture,
      },
    ],
  };
}

export function writeBrowserSite({ plan, distPath, siteDirectory }) {
  if (!existsSync(distPath)) {
    throw new Error(
      `browser artifact ${distPath} does not exist; run \`npm run build\` first`,
    );
  }
  mkdirSync(siteDirectory, { recursive: true });
  copyFileSync(distPath, path.join(siteDirectory, "index.html"));
  writeFileSync(path.join(siteDirectory, "release.json"), releaseJson(plan));
  writeFileSync(path.join(siteDirectory, ".nojekyll"), "");
  return siteDirectory;
}

/**
 * Build the browser archive and the Pages site from the built HTML artifact.
 * The archive contains only the single-file surface and release.json, so it
 * stays self-contained and can be hosted from any static server.
 */
export function buildBrowserArchive({
  plan,
  distPath,
  outDirectory,
  withSite = true,
}) {
  const siteDirectory = withSite ? path.join(outDirectory, "site") : null;
  if (siteDirectory) {
    writeBrowserSite({ plan, distPath, siteDirectory });
  }
  const archiveName = applicationArtifactName(
    plan,
    APP_ARTIFACT_SPECS.find((spec) => spec.id === "browser-archive"),
  );
  const archive = createZip([
    {
      name: "index.html",
      data: readFileSync(distPath),
    },
    {
      name: "release.json",
      data: Buffer.from(releaseJson(plan)),
    },
  ]);
  const archivePath = path.join(outDirectory, archiveName);
  writeFileSync(archivePath, archive);
  return {
    archive: {
      name: archiveName,
      source: archivePath,
      role: "browser",
      platform: "browser",
      architecture: "any",
    },
    siteDirectory,
  };
}

function compatibilityStatement(plan) {
  if (plan.kind === "paired") {
    return (
      `Application ${plan.app.version} and firmware ${plan.firmware.version} ` +
      `ship together from \`${plan.tag}\`. They use control protocol ` +
      `${plan.firmware.protocol} and Scene schema ` +
      `${plan.firmware.sceneSchema.text}, so they are compatible.`
    );
  }
  return (
    `Application ${plan.app.version} is an application-only release for the ` +
    `unchanged firmware ${plan.firmware.version}. They use control protocol ` +
    `${plan.firmware.protocol} and Scene schema ` +
    `${plan.firmware.sceneSchema.text}. No firmware image is attached; use the ` +
    `firmware image from the paired release \`v${plan.firmware.version}\` if ` +
    `the instrument is not already on that version.`
  );
}

function artifactRows(entries) {
  return entries
    .filter((entry) => entry.role !== "documentation")
    .sort(compareNames)
    .map(
      (entry) =>
        `| \`${entry.name}\` | ${entry.platform} | ${entry.architecture} | ` +
        `${entry.bytes} | \`${entry.sha256}\` |`,
    )
    .join("\n");
}

/**
 * Render the release notes from the plan and the hashed release entries.
 */
export function renderReleaseNotes(plan, entries, skipped = []) {
  const firmwareEntries = entries.filter((entry) => entry.role === "firmware");
  const applicationImage = firmwareEntries.find((entry) =>
    !entry.name.endsWith("-full.bin"),
  );
  const fullImage = firmwareEntries.find((entry) =>
    entry.name.endsWith("-full.bin"),
  );
  const appOffset = plan.firmwareOffsets
    ? `0x${plan.firmwareOffsets.application.toString(16)}`
    : "<app offset>";
  const firmwareSection = plan.buildFirmware
    ? `## Firmware

Flash the full image for a first install, or the application image to update an
instrument that already has this partition layout. The full image writes from
offset \`0x0\` through the application and therefore overwrites the NVS
partition, clearing user Scene slots; the application image at its partition
offset preserves them.

\`\`\`text
esptool.py --chip esp32s3 -p <PORT> write_flash 0x0 ${fullImage?.name ?? "<full firmware image>"}
esptool.py --chip esp32s3 -p <PORT> write_flash ${appOffset} ${applicationImage?.name ?? "<application image>"}
\`\`\`

The ESP32-C3 build remains a best-effort fallback and is not part of this
release.`
    : `## Firmware

This is an application-only release. Firmware ${plan.firmware.version} is
unchanged and no firmware image is attached. The firmware image is available
from the paired release \`v${plan.firmware.version}\`.`;

  const skippedSection =
    skipped.length === 0
      ? ""
      : `\n## Not included\n\n${skipped
          .map((item) => `- **${item.id}**: ${item.reason}`)
          .join("\n")}\n`;

  const warnings = entries.filter((entry) => entry.warning);
  const warningSection =
    warnings.length === 0
      ? ""
      : `\n## Sample warnings\n\n${warnings
          .map((entry) => `- \`${entry.name}\`: ${entry.warning}`)
          .join("\n")}\n`;

  const releaseKindText =
    plan.kind === "paired"
      ? "a paired firmware and application release"
      : "an application-only release";

  return `# ${plan.title}

Released from tag \`${plan.tag}\` as ${releaseKindText}.

## Version compatibility

| Component | Version | Compatibility |
|---|---|---|
| Application (DRIFT Controller) | ${plan.app.version} | Built with control protocol ${plan.app.protocol} and Scene schema ${plan.app.sceneSchema.text}; Windows, Linux, Android and browser use the same artifact. |
| Firmware (DRIFT) | ${plan.firmware.version} | ESP32-S3 primary target; protocol ${plan.firmware.protocol}. |
| Control protocol | ${plan.firmware.protocol} | Application and firmware agree. A future mismatch is reported by the application instead of silently corrupting transfers. |
| STATE schema | ${plan.firmware.stateSchema} | Diagnostic State payload emitted by this firmware. |
| Scene schema | ${plan.firmware.sceneSchema.text} | Binary Scene and JSON archive schema shared by this application and firmware. |

${compatibilityStatement(plan)}

## Artifacts

Every file attached to this release is covered by \`${CHECKSUM_FILE}\`.

| File | Platform | Architecture | Bytes | SHA-256 |
|---|---|---|---:|---|
${artifactRows(entries)}
${skippedSection}${warningSection}
${firmwareSection}

## Windows

The Windows binaries are intentionally unsigned, so SmartScreen shows the
standard **Windows protected your PC** prompt on first launch. Choose **More
info** and then **Run anyway** only after verifying the SHA-256 checksum above.
The NSIS installer is per-user and needs no administrator rights; the MSI is the
per-machine package and may prompt for elevation.

## Linux

The AppImage runs without installation. On Ubuntu 24.04 install \`libfuse2t64\`
or run it with \`--appimage-extract-and-run\`. Install the deb with
\`sudo apt install ./<file>.deb\`; remove it with \`sudo apt remove drift-controller\`.
BlueZ must be running and the local adapter powered.

## Android

The APK is a universal build signed with the project release key. Android 8.0
(API 26) or newer is required. Because the identifier stays
\`dev.drift.controller\`, a newer APK installs over the previous one. Android 12
and newer ask for Nearby devices; Android 8 through 11 ask for location, used
only for Bluetooth scanning.

## Browser and GitHub Pages

The browser archive contains the same self-contained \`index.html\` plus
\`release.json\`. It can be served from any static server over HTTPS or
localhost. The same files are deployed to the project Pages site, because Web
Bluetooth and Web Serial are only exposed in a secure context; Pages provides
HTTPS while \`file://\` does not. The page makes no outbound network requests and
contains no CDN references.

## Verification

\`\`\`text
sha256sum -c ${CHECKSUM_FILE}
\`\`\`

On Windows, compare the value from
\`Get-FileHash <file> -Algorithm SHA256\` with the table above.

## Licence

DRIFT firmware, the control surface and DRIFT Controller are licensed under the
Apache License 2.0. See \`LICENSE\`, \`NOTICE\` and \`THIRD_PARTY_NOTICES.md\` in the
source repository, and the About view in the application.
`;
}

function releaseManifest(plan, entries, skipped) {
  return `${JSON.stringify(
    {
      schemaVersion: 1,
      tag: plan.tag,
      releaseKind: plan.kind,
      title: plan.title,
      applicationVersion: plan.app.version,
      firmwareVersion: plan.firmware.version,
      controlProtocolVersion: plan.firmware.protocol,
      stateSchemaVersion: plan.firmware.stateSchema,
      sceneSchemaVersion: plan.firmware.sceneSchema.text,
      androidVersionCode: plan.app.android.versionCode,
      firmwareBuilt: plan.buildFirmware,
      included: entries
        .filter((entry) => entry.role !== "documentation")
        .sort(compareNames)
        .map((entry) => ({
          name: entry.name,
          role: entry.role,
          platform: entry.platform,
          architecture: entry.architecture,
          bytes: entry.bytes,
          sha256: entry.sha256,
        })),
      skipped: [...skipped].sort((left, right) => left.id.localeCompare(right.id)),
      warnings: entries
        .filter((entry) => entry.warning)
        .map((entry) => ({ name: entry.name, warning: entry.warning })),
      notes: NOTES_FILE,
      checksums: CHECKSUM_FILE,
    },
    null,
    2,
  )}\n`;
}

function hashEntry(entry) {
  const bytes = readFileSync(entry.source);
  return { ...entry, bytes: bytes.length, sha256: sha256(bytes) };
}

function findByName(directory, name) {
  const direct = path.join(directory, name);
  if (existsSync(direct)) return direct;
  return walkFiles(directory).find((file) => path.basename(file) === name) ?? null;
}

function assertSafeOutput(outDirectory) {
  const resolved = path.resolve(outDirectory);
  if (resolved === path.parse(resolved).root || resolved === process.cwd()) {
    throw new Error(`refusing to assemble a release into ${resolved}`);
  }
}

/**
 * Assemble a release directory from artifacts that already exist.
 *
 * `artifactsDirectory` is the CI mode: every canonical file name is expected in
 * one directory (download-artifact with merge-multiple). Without it, the normal
 * build output directories are searched. Dry-run performs the same discovery
 * but writes nothing and reports missing files as skipped.
 */
export function assembleRelease({
  root,
  plan,
  outDirectory,
  artifactsDirectory = null,
  allowDebugApk = false,
  browserArchive = null,
  directories = defaultArtifactDirectories(root),
  dryRun = false,
}) {
  assertSafeOutput(outDirectory);
  const skipped = [];
  const planned = [];
  const missing = [];

  const expected = expectedApplicationArtifacts(plan);
  if (artifactsDirectory) {
    for (const { spec, name } of expected) {
      const source = findByName(artifactsDirectory, name);
      if (source) {
        planned.push({
          name,
          source,
          role: spec.id === "browser-archive" ? "browser" : "application",
          platform: spec.platform,
          architecture: spec.architecture,
        });
      } else if (dryRun) {
        skipped.push({ id: spec.id, reason: `missing ${name}` });
      } else {
        missing.push(name);
      }
    }
  } else {
    const { located, missing: notFound } = locateApplicationArtifacts({
      plan,
      directories,
      allowDebugApk,
      skipMissing: dryRun,
    });
    for (const item of located) {
      planned.push({
        name: item.name,
        source: item.source,
        role: "application",
        platform: item.spec.platform,
        architecture: item.spec.architecture,
        ...(item.debugOrUnsigned
          ? { warning: "debug or unsigned APK; local sample only" }
          : {}),
      });
    }
    for (const item of notFound) {
      skipped.push({ id: item.spec.id, reason: `missing ${item.name}` });
    }
  }

  const browserSpec = APP_ARTIFACT_SPECS.find(
    (spec) => spec.id === "browser-archive",
  );
  const browserName = applicationArtifactName(plan, browserSpec);
  if (!planned.some((item) => item.name === browserName)) {
    let source = browserArchive;
    if (!source) {
      const released = findByName(directories.browserRelease, browserName);
      if (released) source = released;
    }
    if (source && existsSync(source)) {
      planned.push({
        name: browserName,
        source,
        role: "browser",
        platform: "browser",
        architecture: "any",
      });
    } else if (dryRun) {
      skipped.push({
        id: "browser-archive",
        reason: existsSync(directories.browserDist)
          ? `would build ${browserName} from ${directories.browserDist}`
          : `no browser build at ${directories.browserDist}`,
      });
    } else if (existsSync(directories.browserDist)) {
      planned.push({
        name: browserName,
        source: null,
        role: "browser",
        platform: "browser",
        architecture: "any",
        generate: "browser",
      });
    } else {
      missing.push(browserName);
    }
  }

  const firmwareNames = firmwareArtifactNames(plan);
  if (plan.buildFirmware) {
    const expectedFirmware = [firmwareNames.application, firmwareNames.full];
    if (artifactsDirectory) {
      for (const name of expectedFirmware) {
        const source = findByName(artifactsDirectory, name);
        if (source) {
          planned.push({
            name,
            source,
            role: "firmware",
            platform: plan.firmware.target,
            architecture: plan.firmware.architecture,
          });
        } else if (dryRun) {
          skipped.push({ id: "firmware", reason: `missing ${name}` });
        } else {
          missing.push(name);
        }
      }
    } else {
      const buildDirectory = directories.firmware;
      if (existsSync(buildDirectory)) {
        if (dryRun) {
          for (const name of expectedFirmware) {
            skipped.push({ id: "firmware", reason: `would build ${name}` });
          }
        } else {
          planned.push({
            name: "firmware",
            source: null,
            role: "firmware",
            generate: "firmware",
          });
        }
      } else if (dryRun) {
        skipped.push({
          id: "firmware",
          reason: `no firmware build output at ${buildDirectory}`,
        });
      } else {
        missing.push(...expectedFirmware);
      }
    }
  } else {
    skipped.push({
      id: "firmware",
      reason:
        `application-only release: firmware ${plan.firmware.version} is ` +
        "unchanged and is not rebuilt",
    });
  }

  if (missing.length > 0) {
    throw new Error(
      `release artifacts missing:\n${missing.map((name) => `  ${name}`).join("\n")}\n` +
        "Build them first, pass --artifacts-dir with the collected files, or use --dry-run.",
    );
  }

  if (dryRun) {
    return { outDirectory, planned, skipped, written: [] };
  }

  rmSync(outDirectory, { recursive: true, force: true });
  mkdirSync(outDirectory, { recursive: true });

  const entries = [];
  for (const item of planned) {
    if (item.generate === "firmware") {
      const built = buildFirmwareImages({
        root,
        plan,
        buildDirectory: directories.firmware,
        outDirectory,
      });
      entries.push(...built.entries.map(hashEntry));
      continue;
    }
    if (item.generate === "browser") {
      const built = buildBrowserArchive({
        plan,
        distPath: directories.browserDist,
        outDirectory,
        withSite: false,
      });
      entries.push(hashEntry(built.archive));
      continue;
    }
    const destination = path.join(outDirectory, item.name);
    copyFileSync(item.source, destination);
    entries.push(
      hashEntry({
        name: item.name,
        source: destination,
        role: item.role,
        platform: item.platform,
        architecture: item.architecture,
        ...(item.warning ? { warning: item.warning } : {}),
      }),
    );
  }

  if (plan.buildFirmware) {
    const layout = readPartitionLayout(root);
    plan.firmwareOffsets = {
      application: layout.application.offset,
      partitionTable: layout.partitionTableOffset,
      bootloader: 0,
    };
  }

  const notes = renderReleaseNotes(plan, entries, skipped);
  writeFileSync(path.join(outDirectory, NOTES_FILE), notes);
  const manifest = releaseManifest(plan, entries, skipped);
  writeFileSync(path.join(outDirectory, MANIFEST_FILE), manifest);

  const checksummed = walkFiles(outDirectory)
    .filter((file) => path.basename(file) !== CHECKSUM_FILE)
    .map((file) => ({
      name: path.relative(outDirectory, file).split(path.sep).join("/"),
      hash: sha256File(file),
    }))
    .sort(compareNames);
  const checksumText =
    checksummed.map((file) => `${file.hash}  ${file.name}`).join("\n") + "\n";
  writeFileSync(path.join(outDirectory, CHECKSUM_FILE), checksumText);

  return {
    outDirectory,
    entries,
    skipped,
    checksumText,
    notes,
    manifest,
    written: checksummed.map((file) => file.name),
  };
}
