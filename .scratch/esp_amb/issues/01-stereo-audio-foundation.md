# 01: Stereo audio foundation

**What to build:** A user can build and flash DRIFT onto the ESP32-C3, hear a deterministic stereo test tone through the PCM5102A, control that tone through Serial, and observe basic audio health. The same application-level tone can be rendered offline for repeatable verification.

**Blocked by:** None (can start immediately).

**Status:** done

- [x] A documented, pinned PlatformIO/ESP-IDF toolchain produces a bootable ESP32-C3 firmware without depending on whichever framework version happens to be installed.
- [x] The PCM5102A outputs 44.1 kHz, 16-bit stereo with independently verifiable left and right channels using the established I2S pin assignment.
- [x] A Serial user can start, stop and change the level of the test tone without disruptive clicks.
- [x] Sample rate, 128-frame render blocks, channel count and the 64-bit audio sample counter have one shared configuration and no duplicated incompatible definitions.
- [x] Audio-clock, heap, stack and I2S underrun diagnostics are available without performing blocking logging or allocation in the audio path.
- [x] The offline application harness renders deterministic stereo PCM/WAV for the same public tone controls.
- [x] Automated checks cover stereo routing, bounded samples, deterministic rendering and transport-ramp behaviour.

ender_tone.

**Implementation note (2026-11-13):** Complete. Firmware builds and flashes on the pinned ESP-IDF 6.1.0 toolchain; deterministic stereo tone, Serial controls, telemetry and offline WAV rendering are verified. Covered by `tests/host/test_tone.c` and `render_tone`.
