# DRIFT release candidate

Status: verification in progress. Firmware 0.26.0 / protocol 23 passes the
host/browser suites, both embedded builds and the final objective WAV gate with
114 factory scenes in seven groups. Short S3 serial screening passes for all
scenes, including new DnB IDs 74-93 and Psy-Trance IDs 94-113. The final WAV
render contains 114 unique payloads and 114 byte-identical repeat pairs.
Physical S3/PCM5102A listening, a current-catalog long BLE/MIDI soak and
subjective stereo review remain open.

Target: ESP32-S3-DevKitC-1 N16R8 with PCM5102A. ESP32-C3 is a build-only,
best-effort fallback; dense factory scenes are not guaranteed there.

Firmware: `0.26.0`, control protocol `23`, state schema `19`, Scene schema `1.1`.

## Automated gates

From a clean copy of the working tree:

```powershell
cmake -S tests/host -B build-host -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-host
ctest --test-dir build-host --output-on-failure
npm install
npm test
```

Current 114-scene result: **25/25 host tests and 256/256 browser/app tests
pass** after the Mono Harmonic recipe changes and Perform mode. Factory coverage includes
deterministic builds and validation for all 114 scenes, unique names and
lowercase-hyphenated slugs, reachable enabled-lane events, musical fingerprints,
distinct A/B/C/D content and full user-slot round trips for every factory.
Protocol and browser factory load/copy tests accept ID 113 and reject 114.
Automated browser group coverage checks Original 0..3, Ambient / Drone 4..23,
IDM 24..43, Dub 44..53, Techno 54..73, DnB 74..93 and Psy-Trance 94..113. The
block-configuration test expects 384 frames / 768 interleaved stereo samples. A
performance-macro regression proves that `process(384)` equals three successive
`process(128)` calls and that split 64+64-frame calls preserve the remainder
across quanta.

Earlier gates recorded 39/39 browser tests at 0.25.0 and 122/122 on
2026-11-20. The recorded 255/255 browser/app figure includes the subsequent
Perform-first UI, native-shell and release coverage. The redesigned page boots
with no console or startup errors. The release-candidate listening, long-soak
and subjective audio gates below are unchanged and remain open.

Firmware 0.26.0 builds pass with the pinned PlatformIO/ESP-IDF toolchain and the
final 114-scene catalog:

```powershell
python -m platformio run -d firmware -e esp32s3
python -m platformio run -d firmware -e esp32c3
```

| Target | RAM | Flash |
|---|---:|---:|
| ESP32-S3 N16R8 | 65.8% (215616 / 327680) | 55.3% (580085 / 1048576) |
| ESP32-C3 fallback | 63.5% (208060 / 327680) | 58.4% (612566 / 1048576) |

The Windows NSIS and MSI installers and the Android universal debug APK also
rebuilt successfully with the 114-scene catalog. The Android result is a debug
package, not a signed release APK.

## Factory WAV review (final 114-scene catalog)

The release renderer builds each read-only factory Scene, runs its active
patterns through Harmonic, Texture, Percussion, Delay, Reverb and Master, and
writes a 30-second stereo WAV at 44.1 kHz:

```powershell
.\build-host\drift_factory_render.exe build-host\factory-wavs 30
python tools\release\analyze_factory_wavs.py build-host\factory-wavs
```

All 114 output paths use lowercase-hyphenated slugs. The original 74 paths are
listed below; DnB and Psy-Trance use the same `factory-<slug>.wav` convention
with the scene names in `README.md`:

- `build-host/factory-wavs/factory-slow-field.wav`
- `build-host/factory-wavs/factory-shortwave-garden.wav`
- `build-host/factory-wavs/factory-rust-mechanics.wav`
- `build-host/factory-wavs/factory-falling-orbits.wav`
- `build-host/factory-wavs/factory-glass-estuary.wav`
- `build-host/factory-wavs/factory-low-tide-relay.wav`
- `build-host/factory-wavs/factory-aerial-ferrofluid.wav`
- `build-host/factory-wavs/factory-distant-chapel.wav`
- `build-host/factory-wavs/factory-solar-dust.wav`
- `build-host/factory-wavs/factory-rain-on-glass.wav`
- `build-host/factory-wavs/factory-suspended-signal.wav`
- `build-host/factory-wavs/factory-granite-harmonics.wav`
- `build-host/factory-wavs/factory-polar-loom.wav`
- `build-host/factory-wavs/factory-night-reservoir.wav`
- `build-host/factory-wavs/factory-velvet-meridian.wav`
- `build-host/factory-wavs/factory-glassine-canopy.wav`
- `build-host/factory-wavs/factory-subterranean-bloom.wav`
- `build-host/factory-wavs/factory-cinder-horizon.wav`
- `build-host/factory-wavs/factory-silent-relay.wav`
- `build-host/factory-wavs/factory-opaline-drift.wav`
- `build-host/factory-wavs/factory-winter-sirens.wav`
- `build-host/factory-wavs/factory-hollow-aurora.wav`
- `build-host/factory-wavs/factory-memory-bracken.wav`
- `build-host/factory-wavs/factory-eventide-static.wav`
- `build-host/factory-wavs/factory-fracture-nursery.wav`
- `build-host/factory-wavs/factory-copper-polynomial.wav`
- `build-host/factory-wavs/factory-broken-tessellations.wav`
- `build-host/factory-wavs/factory-latency-cathedral.wav`
- `build-host/factory-wavs/factory-glass-cipher.wav`
- `build-host/factory-wavs/factory-servo-lament.wav`
- `build-host/factory-wavs/factory-violet-interrupt.wav`
- `build-host/factory-wavs/factory-asymmetric-bloom.wav`
- `build-host/factory-wavs/factory-null-pointer-dub.wav`
- `build-host/factory-wavs/factory-terminal-frost.wav`
- `build-host/factory-wavs/factory-parallax-servo.wav`
- `build-host/factory-wavs/factory-iridescent-glitch.wav`
- `build-host/factory-wavs/factory-fractal-knife.wav`
- `build-host/factory-wavs/factory-modular-torrent.wav`
- `build-host/factory-wavs/factory-cobalt-syntax.wav`
- `build-host/factory-wavs/factory-broken-vector.wav`
- `build-host/factory-wavs/factory-chrome-labyrinth.wav`
- `build-host/factory-wavs/factory-phantom-register.wav`
- `build-host/factory-wavs/factory-pixel-requiem.wav`
- `build-host/factory-wavs/factory-machine-reverie.wav`
- `build-host/factory-wavs/factory-blackboard-echo.wav`
- `build-host/factory-wavs/factory-copper-spring-dub.wav`
- `build-host/factory-wavs/factory-midnight-version.wav`
- `build-host/factory-wavs/factory-red-clay-echoes.wav`
- `build-host/factory-wavs/factory-submarine-skank.wav`
- `build-host/factory-wavs/factory-velvet-one-drop.wav`
- `build-host/factory-wavs/factory-static-horizon-dub.wav`
- `build-host/factory-wavs/factory-thunderclap-tape.wav`
- `build-host/factory-wavs/factory-ghost-channel.wav`
- `build-host/factory-wavs/factory-kingston-orbital.wav`
- `build-host/factory-wavs/factory-concrete-pulse.wav`
- `build-host/factory-wavs/factory-berlin-shadows.wav`
- `build-host/factory-wavs/factory-acid-meridian.wav`
- `build-host/factory-wavs/factory-warehouse-signal.wav`
- `build-host/factory-wavs/factory-hypnotic-circuit.wav`
- `build-host/factory-wavs/factory-detroit-dawn.wav`
- `build-host/factory-wavs/factory-sub-bass-ritual.wav`
- `build-host/factory-wavs/factory-modular-pressure.wav`
- `build-host/factory-wavs/factory-iron-cathedral.wav`
- `build-host/factory-wavs/factory-rave-ghost.wav`
- `build-host/factory-wavs/factory-kinetic-bloom.wav`
- `build-host/factory-wavs/factory-midnight-motor.wav`
- `build-host/factory-wavs/factory-tunnel-vision.wav`
- `build-host/factory-wavs/factory-analog-surge.wav`
- `build-host/factory-wavs/factory-industrial-rite.wav`
- `build-host/factory-wavs/factory-strobe-memory.wav`
- `build-host/factory-wavs/factory-machine-funk.wav`
- `build-host/factory-wavs/factory-acid-rain.wav`
- `build-host/factory-wavs/factory-afterhours-relay.wav`
- `build-host/factory-wavs/factory-final-sequence.wav`

Recorded 30-second objective checks for IDs 0-73, whose files were unchanged by
the final Mono Harmonic edits:

| Scene (ID) | Peak | RMS | DC L/R | Stereo correlation |
|---|---:|---:|---:|---:|
| Slow Field (0) | 4833 | 577.9 | 103.2 / 101.9 | 0.656 |
| Shortwave Garden (1) | 27239 | 2642.4 | 626.0 / 624.6 | -0.370 |
| Rust Mechanics (2) | 24364 | 4328.7 | 86.4 / 86.0 | 0.960 |
| Falling Orbits (3) | 10250 | 1785.5 | 747.1 / 371.1 | 0.645 |
| Glass Estuary (4) | 2049 | 201.2 | 31.4 / 30.9 | 0.796 |
| Low Tide Relay (5) | 3082 | 945.8 | 631.1 / 633.7 | -0.697 |
| Aerial Ferrofluid (6) | 5852 | 1159.1 | 1048.7 / 542.4 | -0.238 |
| Distant Chapel (7) | 3982 | 1195.3 | 686.0 / 678.7 | -0.406 |
| Solar Dust (8) | 4902 | 671.6 | 665.1 / 336.9 | 0.414 |
| Rain on Glass (9) | 769 | 170.2 | 107.2 / 107.8 | -0.756 |
| Suspended Signal (10) | 8352 | 2113.3 | 635.2 / 613.9 | 0.831 |
| Granite Harmonics (11) | 1740 | 594.1 | 434.0 / 393.4 | 0.011 |
| Polar Loom (12) | 17726 | 3332.1 | 704.7 / 702.8 | 0.422 |
| Night Reservoir (13) | 3683 | 974.0 | 637.2 / 640.1 | -0.702 |
| Velvet Meridian (14) | 7802 | 1136.3 | 641.7 / 640.1 | 0.607 |
| Glassine Canopy (15) | 28592 | 5490.2 | 699.3 / 699.6 | 0.452 |
| Subterranean Bloom (16) | 3457 | 1155.3 | 1050.6 / 1003.1 | 0.406 |
| Cinder Horizon (17) | 7223 | 1339.0 | 710.6 / 714.7 | -0.573 |
| Silent Relay (18) | 2289 | 447.4 | 314.4 / 313.3 | 0.771 |
| Opaline Drift (19) | 27821 | 3225.5 | 654.8 / 657.8 | 0.346 |
| Winter Sirens (20) | 1707 | 450.4 | 362.9 / 362.0 | -0.282 |
| Hollow Aurora (21) | 13559 | 1873.4 | 697.4 / 700.1 | 0.143 |
| Memory Bracken (22) | 20559 | 2596.0 | 488.9 / 167.7 | 0.283 |
| Eventide Static (23) | 17140 | 2592.6 | 610.9 / 610.4 | 0.470 |
| Fracture Nursery (24) | 22484 | 3089.0 | 351.9 / -7.3 | 0.992 |
| Copper Polynomial (25) | 17922 | 2936.0 | 265.6 / 265.9 | 0.929 |
| Broken Tessellations (26) | 26029 | 3233.1 | -417.2 / -339.5 | 0.977 |
| Latency Cathedral (27) | 18526 | 3512.1 | 469.6 / 464.6 | 0.794 |
| Glass Cipher (28) | 21382 | 3199.0 | 187.3 / 187.1 | 0.981 |
| Servo Lament (29) | 19322 | 2389.6 | 241.4 / 211.6 | 0.970 |
| Violet Interrupt (30) | 24191 | 4898.7 | 57.6 / -17.6 | 0.960 |
| Asymmetric Bloom (31) | 16449 | 2630.5 | 323.5 / 324.7 | 0.916 |
| Null Pointer Dub (32) | 21667 | 2747.0 | 627.5 / 312.0 | 0.885 |
| Terminal Frost (33) | 26706 | 5514.7 | 235.6 / 235.2 | 0.960 |
| Parallax Servo (34) | 23952 | 3270.9 | 220.5 / 220.1 | 0.971 |
| Iridescent Glitch (35) | 25392 | 4764.9 | 107.7 / 108.1 | 0.960 |
| Fractal Knife (36) | 20347 | 3535.4 | 684.6 / -4.6 | 0.908 |
| Modular Torrent (37) | 24891 | 4961.6 | 65.0 / 63.2 | 0.956 |
| Cobalt Syntax (38) | 22935 | 4123.5 | 288.5 / 142.1 | 0.973 |
| Broken Vector (39) | 22390 | 4190.9 | 177.8 / 178.3 | 0.949 |
| Chrome Labyrinth (40) | 24027 | 3068.9 | 363.0 / 361.8 | 0.941 |
| Phantom Register (41) | 27561 | 5154.3 | 70.6 / 71.1 | 0.950 |
| Pixel Requiem (42) | 28381 | 4289.3 | 916.9 / -6.4 | 0.793 |
| Machine Reverie (43) | 24464 | 5649.2 | 249.9 / 250.2 | 0.951 |
| Blackboard Echo (44) | 22217 | 3520.6 | 823.9 / 826.2 | 0.570 |
| Copper Spring Dub (45) | 21906 | 3237.7 | 1013.6 / 506.5 | 0.864 |
| Midnight Version (46) | 27989 | 3353.0 | 755.5 / 751.0 | 0.406 |
| Red Clay Echoes (47) | 21443 | 3688.2 | 1013.5 / 503.5 | 0.888 |
| Submarine Skank (48) | 28396 | 3786.6 | 849.3 / 853.8 | 0.439 |
| Velvet One Drop (49) | 21182 | 3882.1 | 1036.2 / 516.2 | 0.874 |
| Static Horizon Dub (50) | 20653 | 3525.7 | 892.3 / 889.1 | 0.541 |
| Thunderclap Tape (51) | 23941 | 3788.8 | 1020.8 / 507.9 | 0.830 |
| Ghost Channel (52) | 19803 | 3660.2 | 838.1 / 836.5 | 0.570 |
| Kingston Orbital (53) | 25312 | 3924.3 | 1112.4 / 553.4 | 0.754 |
| Concrete Pulse (54) | 21974 | 4955.3 | 126.7 / 127.1 | 0.994 |
| Berlin Shadows (55) | 19789 | 4697.8 | 217.8 / 219.8 | 0.990 |
| Acid Meridian (56) | 20177 | 6553.7 | 36.6 / 37.1 | 0.996 |
| Warehouse Signal (57) | 19099 | 5536.7 | 138.8 / 138.7 | 0.995 |
| Hypnotic Circuit (58) | 20240 | 4408.5 | 329.9 / 329.1 | 0.991 |
| Detroit Dawn (59) | 21771 | 5405.9 | 294.9 / 296.9 | 0.984 |
| Sub Bass Ritual (60) | 20134 | 4832.1 | 40.3 / 40.9 | 0.994 |
| Modular Pressure (61) | 20432 | 7444.7 | -936.8 / -748.4 | 0.997 |
| Iron Cathedral (62) | 21317 | 7079.7 | 288.0 / 287.4 | 0.996 |
| Rave Ghost (63) | 20867 | 7122.1 | 331.1 / 331.0 | 0.989 |
| Kinetic Bloom (64) | 20621 | 4860.3 | 369.0 / 367.6 | 0.990 |
| Midnight Motor (65) | 20072 | 4857.0 | 332.3 / 331.3 | 0.983 |
| Tunnel Vision (66) | 21215 | 7899.5 | 557.9 / 461.0 | 0.996 |
| Analog Surge (67) | 20429 | 5641.9 | 378.0 / 375.6 | 0.981 |
| Industrial Rite (68) | 21271 | 8230.6 | 105.9 / 106.5 | 0.997 |
| Strobe Memory (69) | 20906 | 6182.4 | 281.8 / 280.1 | 0.991 |
| Machine Funk (70) | 21602 | 7748.2 | 186.0 / 185.9 | 0.996 |
| Acid Rain (71) | 21706 | 7691.6 | 240.9 / 239.1 | 0.993 |
| Afterhours Relay (72) | 22514 | 5380.5 | 478.9 / 477.4 | 0.953 |
| Final Sequence (73) | 22765 | 8326.2 | 141.9 / 148.2 | 0.995 |

The previous full 114-scene render was non-silent, clip-free and contained 114
unique payloads, with 114 byte-identical pairs on repeat. After the Mono
Harmonic edits, the final full re-render again produced **114 unique payloads
and 114 byte-identical pairs**. The other 112 files were unchanged and retain
their full non-silent/clip-free analysis. The two changed scenes have these
final measurements:

| Scene (ID) | Peak | RMS | Clipped samples |
|---|---:|---:|---:|
| Amen Signal (77) | 19405 | 6140.4 | 0 |
| Sonic Mandala (102) | 19931 | 5992.3 | 0 |

The final WAV gate therefore passes for all 114 scenes. This repeatability claim
does not make the current PCM/timing byte-identical to older 128-frame-block
builds. Negative correlations in the recorded table are intentional
stereo/anti-phase width. These measurements do not replace listening; DC and
stereo character still require subjective review.

## S3 soak and CPU evidence

### Archived 0.25.0 S3 serial screening (original 54 scenes)

The recorded firmware used `DRIFT_BLOCK_FRAMES = 384` at 44100 Hz stereo, so
one I2S/render block was approximately 8.71 ms. Sequencer events retained exact
sample offsets, while Harmonic performer servicing and performance-macro
smoothing retained 128-frame control quanta. The measurements below are
therefore archived 384-frame-block results, not the historical 128-frame
benchmarks.

The final all-54 native-USB serial screening used `settle=1s` and `seconds=3`
per scene. IDs 54-73 were added after this hardware run and are not covered by
these CPU measurements:

```powershell
python tools/release/measure_factory_serial.py --port COM7 --first 0 --last 53 --settle 1 --seconds 3
```

**All 54 measurement intervals had zero deadline deltas, zero underruns and zero
I2S overflows.** CPU estimates were:

| ID | Factory scene | CPU estimate |
|---:|---|---:|
| 0 | Slow Field | 29.7% |
| 1 | Shortwave Garden | 37.1% |
| 2 | Rust Mechanics | 43.3% |
| 3 | Falling Orbits | 61.1% |
| 4 | Glass Estuary | 47.4% |
| 5 | Low Tide Relay | 55.4% |
| 6 | Aerial Ferrofluid | 60.0% |
| 7 | Distant Chapel | 45.2% |
| 8 | Solar Dust | 58.6% |
| 9 | Rain on Glass | 57.1% |
| 10 | Suspended Signal | 57.3% |
| 11 | Granite Harmonics | 47.5% |
| 12 | Polar Loom | 58.8% |
| 13 | Night Reservoir | 55.4% |
| 14 | Velvet Meridian | 57.6% |
| 15 | Glassine Canopy | 61.7% |
| 16 | Subterranean Bloom | 61.0% |
| 17 | Cinder Horizon | 57.1% |
| 18 | Silent Relay | 47.2% |
| 19 | Opaline Drift | 64.8% |
| 20 | Winter Sirens | 60.2% |
| 21 | Hollow Aurora | 62.8% |
| 22 | Memory Bracken | 62.8% |
| 23 | Eventide Static | 56.1% |
| 24 | Fracture Nursery | 53.5% |
| 25 | Copper Polynomial | 58.9% |
| 26 | Broken Tessellations | 69.2% |
| 27 | Latency Cathedral | 49.6% |
| 28 | Glass Cipher | 63.8% |
| 29 | Servo Lament | 44.5% |
| 30 | Violet Interrupt | 68.2% |
| 31 | Asymmetric Bloom | 65.7% |
| 32 | Null Pointer Dub | 44.5% |
| 33 | Terminal Frost | 66.5% |
| 34 | Parallax Servo | 48.8% |
| 35 | Iridescent Glitch | 65.0% |
| 36 | Fractal Knife | 60.0% |
| 37 | Modular Torrent | **70.5%** |
| 38 | Cobalt Syntax | 55.6% |
| 39 | Broken Vector | 58.3% |
| 40 | Chrome Labyrinth | 60.6% |
| 41 | Phantom Register | 64.4% |
| 42 | Pixel Requiem | 64.8% |
| 43 | Machine Reverie | 66.7% |
| 44 | Blackboard Echo | 52.2% |
| 45 | Copper Spring Dub | 49.1% |
| 46 | Midnight Version | 29.3% |
| 47 | Red Clay Echoes | 44.3% |
| 48 | Submarine Skank | 51.2% |
| 49 | Velvet One Drop | 56.8% |
| 50 | Static Horizon Dub | 41.1% |
| 51 | Thunderclap Tape | 47.3% |
| 52 | Ghost Channel | 33.0% |
| 53 | Kingston Orbital | 49.1% |

The overall range is **29.3-70.5%**, with Modular Torrent (ID 37) worst at
**70.5%**. These 3-second measurement intervals are intentionally distinct from
the historical 10-second screening below and do not constitute a long soak.

### Archived Techno hardware screening (IDs 54-73)

The new group was measured on the primary ESP32-S3 over native USB with
`--settle 1 --seconds 2`:

```powershell
python tools/release/measure_factory_serial.py --port COM7 --first 54 --last 73 --settle 1 --seconds 2
```

| ID | Techno scene | CPU estimate |
|---:|---|---:|
| 54 | Concrete Pulse | 72.8% |
| 55 | Berlin Shadows | 58.8% |
| 56 | Acid Meridian | 78.6% |
| 57 | Warehouse Signal | 78.9% |
| 58 | Hypnotic Circuit | 72.0% |
| 59 | Detroit Dawn | 70.9% |
| 60 | Sub Bass Ritual | 66.0% |
| 61 | Modular Pressure | 71.8% |
| 62 | Iron Cathedral | 78.9% |
| 63 | Rave Ghost | **80.7%** |
| 64 | Kinetic Bloom | 77.8% |
| 65 | Midnight Motor | 61.6% |
| 66 | Tunnel Vision | 77.6% |
| 67 | Analog Surge | 74.7% |
| 68 | Industrial Rite | 75.8% |
| 69 | Strobe Memory | 78.9% |
| 70 | Machine Funk | 72.7% |
| 71 | Acid Rain | 68.0% |
| 72 | Afterhours Relay | 78.4% |
| 73 | Final Sequence | 77.6% |

All 20 scenes loaded and ran with zero underruns and zero I2S overflows. The
range is **58.8-80.7%**, worst Rave Ghost (63) at **80.7%**, inside the 85%
ceiling. Acid Meridian (56) reported one deadline delta during its 2-second
interval; a 5-second repeat measured 75.2% with zero deadline deltas. Only the
clean repeat is claimed as passing. These short runs are not a long soak.

Additional post-fix scene-switch checks on Falling Orbits (3), Broken
Tessellations (26), Terminal Frost (33), Modular Torrent (37) and Machine
Reverie (43) completed their final clean runs with zero post-switch faults. An
earlier Terminal Frost run recorded a single unrelated immediate miss; it then
passed three clean repeats. Only the final clean runs are claimed as passing,
and these short checks do not replace the open long soak. The tracked regression
driver is:

```powershell
python tools/release/diagnose_scene_switch.py --cycles 2 --seconds 10 --window 6 --scenes 26 43
```

### DnB and Psy-Trance hardware screening (IDs 74-113)

The final short S3 serial screening passes for all 40 new scenes. Every scene
loaded; final/clean CPU measurements ranged from **59.0% to 81.6%**, with
Crystal Trance (ID 106) highest at **81.6%**. Underruns and I2S overflows were
zero across the screening.

Initial deadline deltas at Amen Signal (77), Urban Frequency (90) and Sonic
Mandala (102) were resolved and confirmed by clean 5-second repeats. Urban
Frequency measured **77.5%** with zero deadline deltas, underruns and I2S
overflows. Amen Signal and Sonic Mandala required Mono Harmonic mode recipe
optimizations to reduce Poly load; their clean repeats measured **73.6%** and
**69.2%** respectively, each with zero deadline deltas, underruns and I2S
overflows. The earlier first-pass 83.3% maximum is superseded and is not the
final post-optimization maximum. These short runs do not replace the open long
BLE/MIDI soak.

### Historical 128-frame baseline soak

All CPU, timing and deadline figures below are historical 128-frame-block
measurements, not results from the current 384-frame configuration.

Original four-scene baseline command:

```powershell
python tools/release/soak_ble.py --minutes 30 --factory 3
```

The script loaded Falling Orbits over BLE, started transport, read STATE once
per second, sent MIDI note traffic, and reconnected every ten minutes. It
checked the STATE counters after an eight-second warm-up.

Original Falling Orbits 30-minute result (historical 128-frame measurement):

- 1486 state reads, 301 MIDI note cycles, 2 reconnects.
- Audio clock and beat advanced monotonically; transport stayed playing.
- Underruns: 0. I2S queue-overflow increase: 0 after warm-up.
- Heap free stable at 15515 bytes; heap minimum 10944; largest block 7680.
- Control queue: `0/0/0`.
- Average CPU: 78.7%. Deadline misses continued during the run (9591 cumulative).

### Historical 0.24.0 CPU screening (128-frame blocks, previous 24-scene catalog)

This historical screening over the native USB serial link used 128-frame blocks
(approximately 2.90 ms), a 1-second settle and a 10-second interval per factory,
estimated from the state block and render-time counters. It is not current
54-scene hardware evidence. IDs below are the old 0.24.0 IDs:

| Old IDs | CPU estimates |
|---|---|
| 0..3 | 34.2, 59.1, 63.0, 70.5% |
| 4..13 | 55.4, 64.0, 65.4, 55.3, 71.2, 66.5, 60.9, 54.9, 66.9, 64.2% |
| 14..23 | 66.6, 73.2, 79.7, 66.4, 76.1, 56.7, 74.4, 73.9, 47.1, 79.9% |

The historical 0.24.0 worst measured factory scenes were **79.9%** at old ID 16
(Broken Tessellations) and old ID 23 (Terminal Frost), within the then-accepted
85% ceiling. All 24 historical screening intervals had zero underruns and zero
I2S queue overflows. Deadline deltas ranged from 0 to 19 per 10-second interval.
Eight scenes exceeded the 70% average target.

The original four-scene baseline recorded 47%, 67%, 75% and 81% for IDs 0..3
under different historical 128-frame measurement conditions. Both that baseline
and the 0.24.0 24-scene screening above remain historical and are not
like-for-like comparisons with the current 3-second intervals.

A historical 0.24.0 5-minute serial/MIDI soak using 128-frame blocks on old ID
23 (Terminal Frost, now ID 33) completed with 280 state reads, 55 note cycles,
monotonic clock, zero underruns, zero new I2S overflows and stable heap (27231
bytes free, 22152 minimum). It accumulated 791 deadline misses, consistent with
the original soak. This short serial smoke does not establish 0.25.0 performance
or replace the current-catalog 30-minute BLE/MIDI release soak, which remains
pending.

## Scene and seed gates

Original four-scene baseline host and browser tests proved:

- locked-seed generative events are byte-identical on repeat;
- binary Scenes round-trip every supported field;
- browser JSON decode/encode is byte-identical for firmware-scene fixtures;
- corrupt, truncated, reordered, version-mismatched and interrupted Scene
  transfers leave the live Scene unchanged;
- eight NVS slots and the autosave blob preserve complete Scenes and seed
  policy across restart.

Current persistent-edit autosave still debounces by 1.5 seconds. After that
deadline, `autosave_take_due` refuses to run NVS while the live transport flag is
set and leaves the save pending while playing; the pending save executes after
transport **Stop**. A short atomic gate chooses between starting playback and
claiming an autosave write; Play or Scene recall arriving during a write is
retried on the next audio block without blocking the audio task. Autosave
therefore waits for Stop to avoid flash stalls during audible playback. Ordinary
edits made while transport remains playing are not saved before Stop.

The hardware persistence check loaded factory 44 (Blackboard Echo), played for 2
seconds, stopped, waited 3 seconds and ran `esptool` `hard_reset`. STATE after
restart returned `bpm=72` with the playing flag clear. This verifies that the
Stop-deferred autosave persisted across restart. It is reproducible with:

```powershell
python tools/release/check_autosave_restart.py
```

## Open gates

- Current 0.26.0 host/browser tests, both firmware builds, all 114 objective WAV
  checks and short S3 serial screening pass for the full 114-scene catalog. A
  long current-catalog BLE/MIDI soak remains pending. The short screening
  intervals and clean scene-switch runs do not establish long-run stability.
- Physical S3 plus PCM5102A listening is still required for stereo routing,
  GPIO0 BOOT feel, power-cycle autostart and Bluetooth range. The current C3
  build succeeds, but C3 is not a release target and is not guaranteed for dense
  scenes.
- Subjective listening has not been signed off: stereo routing, clicks, DC,
  rumble, resonance, delay/reverb modulation and all 114 factory WAVs still need
  listening review despite passing the objective WAV gate.
- The historical 128-frame Falling Orbits soak had deadline misses even though
  no I2S underrun or overflow occurred after warm-up. Historical 0.24.0
  128-frame 10-second screening also saw small non-zero deadline deltas on
  several IDM scenes. Those old results are not current screening evidence, but
  the current-catalog long soak remains open.

## Documentation

`README.md` is the user and maintainer reference for wiring, build/flash,
Serial commands, the redesigned six-workspace English browser UI (Perform,
Sequencer, Sound, FX & Mod, Scenes, Diagnostics) with its knob/fader gesture
reference, MIDI mapping, Scene/version policy, quality profiles, diagnostics,
known limits and test coverage. This file records the release-candidate gate
status; it does not replace the README.
