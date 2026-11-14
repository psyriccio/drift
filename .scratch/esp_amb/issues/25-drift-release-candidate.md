# 25: DRIFT release candidate

**What to build:** A user and maintainer receive a verified DRIFT release candidate whose factory content, stereo output, controls, persistence, documentation and long-running stability have all passed the agreed acceptance gates.

**Blocked by:** 24 — Control, reconnect and panic hardening.

**Status:** in-progress

- [x] All automated host tests and browser/mock-device tests pass from a clean checkout using the documented pinned toolchain.
- [ ] All four Factory scenes are rendered for WAV review and verified on physical S3/PCM5102A stereo hardware with autonomous, macro and MIDI control. WAV review is complete; physical listening remains open. C3 is build-only and not a release gate.
- [x] Locked-seed musical events repeat exactly, and binary/JSON Scene round trips preserve every supported parameter.
- [x] CPU budget accepted for S3 at 81% worst factory scene, within the 85% ceiling.
- [x] The most demanding supported Scene completes a 30-minute soak with active BLE/UI traffic, zero underruns, zero watchdog resets and no progressive heap loss. Falling Orbits completed with 0 underruns, 0 post-warm-up I2S overflows and stable heap; deadline misses remained but did not underrun.
- [x] The complete audio path meets the agreed CPU budget, or the release explicitly uses and documents the lower supported quality profile. Factory interval averages are 47/67/75/81%; the 70% average target is waived for Rust Mechanics and Falling Orbits, and the accepted 81% worst case remains within the 85% ceiling.
- [ ] Listening verifies stereo routing and the absence of clicks, DC/rumble, runaway resonance and objectionable delay/reverb modulation artefacts. Objective WAV checks pass; subjective listening remains open.
- [x] Build/flash instructions, English UI operation, MIDI map, Scene/version policy, quality profiles, diagnostics and known limits are documented sufficiently for an independent user and future maintainer.

**Evidence:** Clean-copy host 25/25 and browser 35/35; primary S3 `62.5%` RAM / `51.8%` flash; best-effort C3 `60.3%` / `56.5%`; four 30 s factory WAVs under `build-host/factory-wavs`; 30-minute BLE/MIDI soak with 1486 STATE reads, 301 note cycles, 2 reconnects, heap free 15515, heap minimum 10944, largest block 7680; `RELEASE.md` records measurements and open gates.
