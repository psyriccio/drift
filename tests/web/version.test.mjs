import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import path from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";
import { APP_VERSION } from "../../web/src/app/version.js";

const here = path.dirname(fileURLToPath(import.meta.url));
const root = path.resolve(here, "..", "..");

test("application version has one explicit source shared by the build", async () => {
  assert.match(APP_VERSION, /^\d+\.\d+\.\d+(?:[-+][0-9A-Za-z.-]+)?$/,
    "the application version constant must be a semantic version");
  const packageJson = JSON.parse(
    await readFile(path.join(root, "package.json"), "utf8"),
  );
  const tauriConfig = JSON.parse(
    await readFile(path.join(root, "src-tauri", "tauri.conf.json"), "utf8"),
  );
  assert.equal(APP_VERSION, packageJson.version,
    "the application version must match package.json");
  assert.equal(APP_VERSION, tauriConfig.version,
    "the application version must match src-tauri/tauri.conf.json");
});
