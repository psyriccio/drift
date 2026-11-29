# Security policy

DRIFT is a firmware instrument and a controller application. Security reports
are welcome, but this project is provided **as is**, without warranty. See
[LICENSE](LICENSE) and the safety notes in [README.md](README.md).

## Supported versions

Security fixes are made on the latest release line only.

| Component | Supported |
|---|---|
| DRIFT firmware 0.26.x | Yes |
| DRIFT Controller 0.1.x | Yes |
| Older firmware or controller releases | No |

## Reporting a vulnerability

**Do not open a public issue for a security problem.**

Use GitHub's private vulnerability reporting:

<https://github.com/psyriccio/esp_amb/security/advisories/new>

If that form is unavailable, contact the maintainer
[@psyriccio](https://github.com/psyriccio) through GitHub and ask for a private
channel before sharing details.

Please include:

- the affected component and version (firmware, controller, browser surface or
  release tooling);
- the platform and, for firmware, the board and DAC wiring;
- a minimal reproduction or proof of concept;
- the impact you believe the issue has;
- whether the issue is already public.

Never include private keys, keystores, signing passwords, personal data or
third-party secrets in a report. Redact serial numbers and device identifiers.

## What to expect

This is a volunteer project without a paid security team or a response SLA. The
maintainer will acknowledge a complete report when possible, investigate it, and
coordinate disclosure after a fix is available. Credit is offered unless you ask
to remain anonymous.

## Scope

In scope:

- the firmware, its Bluetooth LE and Serial control surfaces, the protocol
  parser and Scene import/export paths;
- the browser, desktop and Android controller applications;
- release scripts and CI workflows that could expose signing material or
  publish unintended artifacts.

Out of scope:

- loud audio, hearing damage or hardware damage caused by normal use — these are
  safety issues, not software vulnerabilities; read the hearing-safety notes;
- vulnerabilities in ESP-IDF, Tauri, btleplug or other third-party components
  that are already reported upstream (tell us anyway if DRIFT needs a version
  bump);
- attacks that require physical access to an unlocked device, a modified
  firmware image or an already-compromised host.
