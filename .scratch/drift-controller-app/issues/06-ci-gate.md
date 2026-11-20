# 06: CI gate for artifact and shell

**What to build:** Every change is built and tested before merge: the artifact is produced, the behavioural suite runs on Linux and Windows, and the Rust shell is checked. This gate protects the native work that follows.

**Blocked by:** 05 Tauri shell installs and opens the surface on Windows.

**Status:** done

- [x] CI builds the frontend artifact and fails when the build fails.
- [x] CI runs the complete automated suite on Linux and Windows.
- [x] CI fails when the artifact references an external resource.
- [x] CI checks the Rust shell for formatting and lint and fails on warnings.
- [x] CI commands match the documented local commands.
- [x] CI needs no Bluetooth hardware and no signing secrets.
- [x] Build outputs, native build directories and keystores are not committed.
- [x] The workflow runs on pull requests and on the main branch.

## Comments

### 2026-11-20 — CI gate added

Workflow: `.github/workflows/ci.yml`, triggered by `pull_request` and by pushes
to `main`. Two jobs, each on `ubuntu-latest` and `windows-latest`:

- `frontend` — `npm ci`, `npm run build`, `npm run check:artifact`, `npm test`.
- `rust` — Tauri system libraries on Ubuntu (`build-essential`, `pkg-config`,
  `patchelf`, `libwebkit2gtk-4.1-dev`, `libgtk-3-dev`, `libsoup-3.0-dev`,
  `libjavascriptcoregtk-4.1-dev`, `librsvg2-dev`), Rust stable with `rustfmt`
  and `clippy`, then `npm run check:rust:fmt`, `npm run check:rust:check` and
  `npm run check:rust:clippy` (`-D warnings`).

The artifact self-containment rules live in `tools/check-artifact.mjs`,
exported as `findExternalReferences` and reused by `tools/build-web.mjs`.
New npm scripts are the single source of the local/CI commands:
`check:artifact`, `check:rust:fmt`, `check:rust:check`, `check:rust:clippy`.
`tests/app/ci.test.mjs` keeps workflow, npm scripts, README and gitignore in
step and proves the checker rejects external scripts, stylesheets, images,
fonts, CSS imports, `url()` files and absolute URLs. The workflow uses no
`secrets.` context and needs no adapter, instrument or signing material; the
shell is compiled unsigned.

Local results (Windows, `vcvars64.bat` for the Rust commands):

- `npm run build` — `wrote web/dist/index.html (390 KiB)`, exit 0.
- `npm test` — `tests 154`, `pass 154`, `fail 0`, `cancelled 0`.
- `npm run check:artifact` — `artifact check passed: web\dist\index.html is
  self-contained (390 KiB)`, exit 0.
- `npm run check:rust:fmt` — exit 0.
- `npm run check:rust:check` — `Finished dev profile [unoptimized + debuginfo]
  target(s) in 0.87s`, exit 0.
- `npm run check:rust:clippy` — `Finished dev profile [unoptimized + debuginfo]
  target(s) in 0.88s`, exit 0; no Rust format or lint fixes were needed.
- YAML parsed with PyYAML: triggers, two jobs, matrices and every referenced
  npm script resolved. `actionlint` is not installed locally.
- `git status --untracked-files=all` contains no `src-tauri/target/`,
  `src-tauri/gen/`, `src-tauri/bundle/`, `web/dist/` or keystore files;
  `.gitignore` now covers `*.jks`, `*.keystore`, `*.p12` and `*.pfx`.

Limitation: the workflow has not yet executed on GitHub, so the first hosted
run is still unverified. It has been parsed and path/command reviewed locally.
