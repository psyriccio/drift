# Contributing to DRIFT

DRIFT is licensed under the Apache License, Version 2.0
([LICENSE](LICENSE)). Contributions are accepted under Apache-2.0 without an
additional contributor licence agreement.

By submitting a pull request, patch, issue attachment or other change, you
confirm that you have the right to license the contribution under Apache-2.0
and that you are not knowingly submitting work that conflicts with a third
party's rights. You retain copyright in your contribution.

## Before you send a change

- Keep the firmware, protocol, Scene schema and parameter identifiers stable
  unless the change is explicitly about one of them.
- Run the frontend suite and the Rust checks from the repository root:

  ```powershell
  npm ci
  npm run build
  npm test
  npm run check:artifact
  npm run check:licenses
  npm run check:rust:fmt
  npm run check:rust:check
  npm run check:rust:clippy
  ```

- If you add or remove a dependency intentionally, run `npm run licenses` and
  commit the regenerated `THIRD_PARTY_NOTICES.md` with the change. CI rejects a
  stale inventory.
- Do not commit build output, signing keys, keystores or generated release
  binaries. See `.gitignore` and `RELEASE.md`.

## Not licensed as code

The Apache-2.0 licence covers the software. It does not grant permission to use
the names "DRIFT" or "DRIFT Controller", the project logo or other brand
identifiers, except as required for reasonable and customary use in describing
the origin of the work.

This file is a practical contribution policy, not legal advice.
