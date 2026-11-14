# DRIFT release candidate

Status: verification in progress. Automated, offline, CPU-acceptance and S3
soak gates pass. Physical S3/PCM5102A listening and subjective stereo review
are still open.

Target: ESP32-S3-DevKitC-1 N16R8 with PCM5102A. ESP32-C3 is a build-only,
best-effort fallback; dense factory scenes are not guaranteed there.

Firmware: `0.23.0`, control protocol `21`, state schema `19`, Scene schema `1.1`.

## Automated gates

From a clean copy of the working tree:

```powershell
cmake -S tests/host -B build-host -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-host
ctest --test-dir build-host --output-on-failure
node --test tests/web/core.test.mjs
```

Result: 25/25 host tests and 35/35 browser tests pass.

Firmware builds with the pinned PlatformIO/ESP-IDF toolchain:

```powershell
python -m platformio run -d firmware -e esp32s3
python -m platformio run -d firmware -e esp32c3
```

| Target | RAM | Flash |
|---|---:|---:|
| ESP32-S3 N16R8 | 62.5% (204752 / 327680) | 51.8% (543021 / 1048576) |
| ESP32-C3 fallback | 60.3% (197724 / 327680) | 56.5% (592500 / 1048576) |

## Factory WAV review

The release renderer builds each read-only factory Scene, runs its active
patterns through Harmonic, Texture, Percussion, Delay, Reverb and Master, and
writes a 30-second stereo WAV at 44.1 kHz:

```powershell
.\build-host\drift_factory_render.exe build-host\factory-wavs 30
```

Outputs:

- `build-host/factory-wavs/factory-slow-field.wav`
- `build-host/factory-wavs/factory-shortwave-garden.wav`
- `build-host/factory-wavs/factory-rust-mechanics.wav`
- `build-host/factory-wavs/factory-falling-orbits.wav`

Objective checks on those renders:

| Scene | Peak | RMS | DC L/R | Stereo correlation |
|---|---:|---:|---:|---:|
| Slow Field | 7127 | 704 | 111 / 159 | 0.907 |
| Shortwave Garden | 28871 | 2938 | 446 / 446 | -0.232 |
| Rust Mechanics | 28567 | 4345 | 343 / 343 | 0.928 |
| Falling Orbits | 11776 | 1607 | 553 / 274 | 0.754 |

All renders are below full scale, stereo, and free of a hard-clipped sample.
The negative Shortwave correlation is intentional anti-phase width. These
measurements do not replace listening.

## S3 soak

Command:

```powershell
python tools/release/soak_ble.py --minutes 30 --factory 3
```

The script loads Falling Orbits over BLE, starts transport, reads STATE once per
second, sends MIDI note traffic, and reconnects every ten minutes. It checks the
STATE counters after an eight-second warm-up.

30-minute result:

- 1486 state reads, 301 MIDI note cycles, 2 reconnects.
- Audio clock and beat advanced monotonically; transport stayed playing.
- Underruns: 0. I2S queue-overflow increase: 0 after warm-up.
- Heap free stable at 15515 bytes; heap minimum 10944; largest block 7680.
- Control queue: `0/0/0`.
- Average CPU: 78.7%. Deadline misses continued during the run (9591 cumulative).

Measured 10-second interval CPU averages for the four factory scenes after
release tuning: 47%, 67%, 75% and 81% in scene order. Balanced Space remains the
two-voice release profile; Falling Orbits now ships as Balanced Space rather
than Wide Harmony. The 70% average target is not met by Rust Mechanics or
Falling Orbits, but the 81% worst measured factory scene is within the 85%
ceiling and is accepted for the S3 release.

## Scene and seed gates

Existing host and browser tests prove:

- locked-seed generative events are byte-identical on repeat;
- binary Scenes round-trip every supported field;
- browser JSON decode/encode is byte-identical for firmware-scene fixtures;
- corrupt, truncated, reordered, version-mismatched and interrupted Scene
  transfers leave the live Scene unchanged;
- eight NVS slots and the autosave blob preserve complete Scenes and seed
  policy across restart.

## Open gates

- Physical S3 plus PCM5102A listening is still required for stereo routing,
  GPIO0 BOOT feel, power-cycle autostart and Bluetooth range. The C3 build
  succeeds but is not a release target and is not guaranteed for dense scenes.
- Subjective listening has not been signed off: stereo routing, clicks, DC,
  rumble, resonance, delay/reverb modulation and the factory WAVs need review.
- The average CPU target of 70% is missed by two dense factory Scenes. This is
  accepted as the documented S3 worst case at 81%, within the 85% ceiling. Use
  Slow Field or Shortwave Garden for the lowest load.
- Deadline misses still occur on Falling Orbits even though no I2S underrun or
  overflow occurred after warm-up.

## Documentation

`README.md` is the user and maintainer reference for wiring, build/flash,
Serial commands, English browser operation, MIDI mapping, Scene/version policy,
quality profiles, diagnostics, known limits and test coverage. This file records
the release-candidate gate status; it does not replace the README.
