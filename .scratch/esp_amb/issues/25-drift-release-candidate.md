# 25: DRIFT release candidate

**What to build:** A user and maintainer receive a verified DRIFT release candidate whose factory content, stereo output, controls, persistence, documentation and long-running stability have all passed the agreed acceptance gates.

**Blocked by:** 24 — Control, reconnect and panic hardening.

**Status:** in-progress

- [x] All automated host tests and browser/mock-device tests pass from a clean checkout using the documented pinned toolchain.
- [ ] All 54 Factory scenes are rendered for WAV review and verified on physical S3/PCM5102A stereo hardware with autonomous, macro and MIDI control. Objective WAV review is complete; physical listening remains open. C3 is build-only and not a release gate.
- [x] Locked-seed musical events repeat exactly, and binary/JSON Scene round trips preserve every supported parameter.
- [x] CPU budget accepted for S3 at 70.5% worst factory scene, within the 85% ceiling.
- [ ] The most demanding supported Scene completes a 30-minute soak with active BLE/UI traffic, zero underruns, zero watchdog resets and no progressive heap loss. The historical 30-minute Falling Orbits run remains valid only for that older 128-frame configuration; the current 54-scene catalog and Modular Torrent (ID 37) have not yet completed a long soak.
- [x] The complete audio path meets the agreed CPU budget, or the release explicitly uses and documents the lower supported quality profile. Current 0.25.0 all-54 screening is 29.3–70.5% CPU, with Modular Torrent worst at 70.5% and every 3-second interval clean for deadline deltas, underruns and I2S overflows. These short intervals do not replace the open long soak.
- [ ] Listening verifies stereo routing and the absence of clicks, DC/rumble, runaway resonance and objectionable delay/reverb modulation artefacts. Objective WAV checks pass; subjective listening remains open.
- [x] Build/flash instructions, English UI operation, MIDI map, Scene/version policy, quality profiles, diagnostics and known limits are documented sufficiently for an independent user and future maintainer.

**Evidence:** `0.25.0` host 25/25 and browser 35/35; primary S3 `65.8%` RAM (`215616 / 327680`) / `54.8%` flash (`574097 / 1048576`); best-effort C3 `63.5%` (`208060 / 327680`) / `57.7%` (`605418 / 1048576`). All 54 factory scenes render non-silent, clipped-sample-free 30 s stereo WAVs under `build-host/factory-wavs`; each run has 54 unique payloads and repeated files are byte-identical. Final S3 all-54 screening (`settle=1s`, `seconds=3`) measured 29.3–70.5% CPU, worst Modular Torrent (ID 37) at 70.5%, with zero deadline deltas, underruns and I2S overflows in every interval. Key scene-switch checks completed clean, and autosave restart restored factory 44 (Blackboard Echo) stopped at `bpm=72`. Historical 30-minute BLE/MIDI soak on Falling Orbits: 1486 STATE reads, 301 note cycles, 2 reconnects, 0 underruns, 0 post-warm-up I2S overflows, heap free 15515, minimum 10944, largest block 7680; it predates the current catalog and 384-frame configuration. Open: current-catalog long soak, physical S3/PCM5102A listening, subjective stereo/artifact review, BOOT-button feel, power-cycle autostart and BLE range. See `RELEASE.md`.
