# Contributing to DRIFT

DRIFT is licensed under the Apache License, Version 2.0
([LICENSE](LICENSE)). Contributions are accepted under Apache-2.0 without an
additional contributor licence agreement.

By submitting a pull request, patch, issue attachment or other change, you
confirm that you have the right to license the contribution under Apache-2.0
and that you are not knowingly submitting work that conflicts with a third
party's rights. You retain copyright in your contribution.

Participation is covered by the [Code of Conduct](CODE_OF_CONDUCT.md). Report
security problems through [SECURITY.md](SECURITY.md), not in a public issue.

## Before you send a change

- Keep the firmware, protocol, Scene schema and parameter identifiers stable
  unless the change is explicitly about one of them. A protocol or schema break
  needs a version bump and an update to the browser core in the same change.
- Add a regression test for new behaviour. Host DSP tests live in
  `tests/host/`; browser, application and release checks live in `tests/`.
- Keep the surface dependency-free. The built artifact must remain one
  self-contained HTML document with no CDN or runtime network access.
- Match the surrounding style. Formatting is enforced by `rustfmt`, Clippy,
  `-Wall -Wextra -Werror` for C, and the existing JavaScript conventions.

## Checks

Run the checks that cover your change from the repository root. A full pass
before a pull request is:

```powershell
npm ci
npm run build
npm test
npm run check:artifact
npm run check:licenses
npm run check:rust:fmt
npm run check:rust:check
npm run check:rust:clippy
cmake -S tests/host -B build-host -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-host
ctest --test-dir build-host --output-on-failure
```

On Windows, run the Rust checks from a Developer PowerShell so the MSVC linker
is available. Firmware changes should also compile for both documented targets:

```powershell
python -m platformio run -d firmware -e esp32s3
python -m platformio run -d firmware -e esp32c3
```

Hardware testing is welcome but not required for a pull request. Say which
board, DAC and firmware version you used, and do not present an untested change
as hardware-verified.

- If you add or remove a dependency intentionally, run `npm run licenses` and
  commit the regenerated `THIRD_PARTY_NOTICES.md` with the change. CI rejects a
  stale inventory.
- Do not commit build output, signing keys, keystores or generated release
  binaries. See `.gitignore` and `RELEASE.md`.
- Update the README when a command, control, protocol message or documented
  behaviour changes.

## Pull requests and issues

Use the issue templates for bug reports and feature requests. A good bug report
includes the firmware version, controller version and platform, hardware,
reproduction steps and redacted logs. Remove serial numbers, personal paths and
secrets before posting.

Pull requests should explain the problem, the change and the verification you
ran. Small, focused changes are easier to review than a mixed refactor and
feature. Maintainers may ask for a protocol or schema decision to be recorded
before implementation.

## Not licensed as code

The Apache-2.0 licence covers the software. It does not grant permission to use
the names "DRIFT" or "DRIFT Controller", the project logo or other brand
identifiers, except as required for reasonable and customary use in describing
the origin of the work.
