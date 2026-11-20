// Builds the single-file DRIFT surface artifact.
//
// web/index.html is the document template: markup and styles, with a
// <!-- build:bundle --> marker where the script goes. web/src/main.js is the
// module entry point. esbuild compiles the module graph into one script, and
// this script inlines it back into the template so the result has no external
// references and no runtime dependencies.
import { build } from "esbuild";
import { mkdir, readFile, writeFile } from "node:fs/promises";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { findExternalReferences, formatIssues } from "./check-artifact.mjs";
import { APP_VERSION } from "../web/src/app/version.js";

const here = path.dirname(fileURLToPath(import.meta.url));
const root = path.resolve(here, "..");
const templatePath = path.join(root, "web", "index.html");
const outputDir = path.join(root, "web", "dist");
const outputPath = path.join(outputDir, "index.html");
const marker = "<!-- build:bundle -->";

// The compiled application version is one explicit constant. The build is the
// gate that keeps package.json and the Tauri manifest on that same value.
const packageJson = JSON.parse(
  await readFile(path.join(root, "package.json"), "utf8"),
);
const tauriConfig = JSON.parse(
  await readFile(path.join(root, "src-tauri", "tauri.conf.json"), "utf8"),
);
for (const [label, version] of [
  ["package.json", packageJson.version],
  ["src-tauri/tauri.conf.json", tauriConfig.version],
]) {
  if (version !== APP_VERSION) {
    throw new Error(
      `application version mismatch: web/src/app/version.js has ` +
      `${APP_VERSION}, ${label} has ${version}`,
    );
  }
}

const result = await build({
  entryPoints: [path.join(root, "web", "src", "main.js")],
  bundle: true,
  format: "iife",
  target: "es2020",
  charset: "utf8",
  legalComments: "none",
  write: false,
  define: {
    __DRIFT_LICENSE_TEXT__: JSON.stringify(
      await readFile(path.join(root, "LICENSE"), "utf8"),
    ),
    __DRIFT_NOTICE_TEXT__: JSON.stringify(
      await readFile(path.join(root, "NOTICE"), "utf8"),
    ),
    __DRIFT_THIRD_PARTY_NOTICES__: JSON.stringify(
      await readFile(path.join(root, "THIRD_PARTY_NOTICES.md"), "utf8"),
    ),
  },
});

const script = result.outputFiles[0].text.replace(/\n?$/, "\n");
const template = await readFile(templatePath, "utf8");

if (!template.includes(marker)) {
  throw new Error(`web/index.html is missing the ${marker} marker`);
}

const html = template.replace(marker, `<script>\n${script}</script>`);

// The artifact must stay self-contained: no external stylesheets, scripts,
// fonts, images, CSS fetches or absolute URLs. `npm run check:artifact` runs
// the same rules against the written file, so local and CI failures match.
const issues = findExternalReferences(html);
if (issues.length > 0) {
  throw new Error(formatIssues(outputPath, issues));
}

await mkdir(outputDir, { recursive: true });
await writeFile(outputPath, html);
console.log(`wrote web/dist/index.html (${(html.length / 1024).toFixed(0)} KiB)`);
