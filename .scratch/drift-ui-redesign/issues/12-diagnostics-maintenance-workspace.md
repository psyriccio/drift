# 12: Diagnostics and maintenance workspace

**What to build:** A maintainer opens Diagnostics on demand and sees health, resource and fault information before deep state detail. Diagnostic Tone, Refresh State and the log share the same maintenance workspace, while the main instrument editor uses the width formerly reserved for permanent diagnostics.

**Blocked by:** 01 — Full-page UI test seam and workspace shell.

**Status:** ready-for-agent

- [ ] Diagnostics opens with clear Health, CPU/render timing, fault counter, audio and memory summaries.
- [ ] Zero/nonzero faults and warning/error states are distinguishable through text/icon/shape as well as colour.
- [ ] Complete Harmonic, Transport, Sequencer, Texture, Percussion, Delay, Reverb, Master, audio clock, memory/task and fault-counter values remain available under Advanced diagnostics.
- [ ] Diagnostic Tone, Refresh State and the severity-aware log are located in Diagnostics rather than Perform.
- [ ] The log retains its bounded history, readable severity and accessible live-status behaviour without taking space in other workspaces.
- [ ] Diagnostics no longer reserves a permanent sidebar or reduces the width of unrelated workspaces.
- [ ] Existing Serial polling, Bluetooth notification limits, chunk reassembly and STATE update behaviour continue without changes.
- [ ] Viewing or leaving Diagnostics does not stop transport or issue unintended maintenance commands.
- [ ] Full-page tests verify representative normal/warning/fault STATE, Advanced values, Diagnostic Tone, Refresh State, log output and protocol-visible maintenance actions.
