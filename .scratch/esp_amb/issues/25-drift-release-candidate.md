# 25: DRIFT release candidate

**What to build:** A user and maintainer receive a verified DRIFT release candidate whose factory content, stereo output, controls, persistence, documentation and long-running stability have all passed the agreed acceptance gates.

**Blocked by:** 24 — Control, reconnect and panic hardening.

**Status:** ready-for-agent

- [ ] All automated host tests and browser/mock-device tests pass from a clean checkout using the documented pinned toolchain.
- [ ] All four Factory scenes are rendered for WAV review and verified on physical C3/PCM5102A stereo hardware with autonomous, macro and MIDI control.
- [ ] Locked-seed musical events repeat exactly, and binary/JSON Scene round trips preserve every supported parameter.
- [ ] The most demanding supported Scene completes a 30-minute soak with active BLE/UI traffic, zero underruns, zero watchdog resets and no progressive heap loss.
- [ ] The complete audio path meets the agreed CPU budget, or the release explicitly uses and documents the lower supported quality profile.
- [ ] Listening verifies stereo routing and the absence of clicks, DC/rumble, runaway resonance and objectionable delay/reverb modulation artefacts.
- [ ] Build/flash instructions, English UI operation, MIDI map, Scene/version policy, quality profiles, diagnostics and known limits are documented sufficiently for an independent user and future maintainer.
