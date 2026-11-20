# 12: Diagnostics and maintenance workspace

**What to build:** A maintainer opens Diagnostics on demand and sees health, resource and fault information before deep state detail. Diagnostic Tone, Refresh State and the log share the same maintenance workspace, while the main instrument editor uses the width formerly reserved for permanent diagnostics.

**Blocked by:** 01 — Full-page UI test seam and workspace shell.

**Status:** done

- [x] Diagnostics opens with clear Health, CPU/render timing, fault counter, audio and memory summaries.
- [x] Zero/nonzero faults and warning/error states are distinguishable through text/icon/shape as well as colour.
- [x] Complete Harmonic, Transport, Sequencer, Texture, Percussion, Delay, Reverb, Master, audio clock, memory/task and fault-counter values remain available under Advanced diagnostics.
- [x] Diagnostic Tone, Refresh State and the severity-aware log are located in Diagnostics rather than Perform.
- [x] The log retains its bounded history, readable severity and accessible live-status behaviour without taking space in other workspaces.
- [x] Diagnostics no longer reserves a permanent sidebar or reduces the width of unrelated workspaces.
- [x] Existing Serial polling, Bluetooth notification limits, chunk reassembly and STATE update behaviour continue without changes.
- [x] Viewing or leaving Diagnostics does not stop transport or issue unintended maintenance commands.
- [x] Full-page tests verify representative normal/warning/fault STATE, Advanced values, Diagnostic Tone, Refresh State, log output and protocol-visible maintenance actions.

## Comments

2026-11-20 (closeout): implementation shipped in `17f5b2f` ("Add Diagnostics
maintenance workspace"). The acceptance criteria above are covered by the
automated suite (`node --test tests/web/*.test.mjs`, 122/122) and by the
decisions and evidence recorded in
[../wiki/2026-11-20-diagnostics-maintenance-workspace.md](../wiki/2026-11-20-diagnostics-maintenance-workspace.md).
Closed during the DRIFT UI redesign tracker closeout; the criteria keep their
original wording.
