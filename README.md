# DRIFT

**A generative ambient instrument for the ESP32-S3, with a browser, desktop and
Android controller.**

[![CI](https://img.shields.io/github/actions/workflow/status/psyriccio/esp_amb/ci.yml?branch=main&label=CI)](https://github.com/psyriccio/esp_amb/actions/workflows/ci.yml)
[![License: Apache-2.0](https://img.shields.io/badge/license-Apache--2.0-blue)](LICENSE)
[![Latest release](https://img.shields.io/github/v/release/psyriccio/esp_amb?include_prereleases&label=release)](https://github.com/psyriccio/esp_amb/releases)

![The DRIFT Perform workspace in the browser controller](docs/media/perform.png)

DRIFT is an ESP32-S3 + PCM5102A instrument for ambient, noise, drone, IDM, dub,
techno, DnB and psy-trance. The firmware synthesizes every sound on the chip;
the controller is a dependency-free web surface that also ships as a native
desktop application and an Android app. It talks to the instrument over
Bluetooth LE, Web Serial or BLE-MIDI, and the instrument keeps playing if the
control link drops. The ESP32-C3 Super Mini remains buildable as a best-effort
fallback; dense factory scenes are not guaranteed on C3.

## Highlights

- **114 factory Scenes** in seven groups: Original, Ambient / Drone, IDM, Dub,
  Techno, DnB and Psy-Trance, plus eight user slots and a JSON archive.
- **Two-oscillator Harmonic voices** with Poly, Mono/Legato and latched Drone
  modes, a root/scale field, exact-ratio intervals, detune and dissonance.
- **Stereo Texture and four-voice Percussion engines** across eight sequencer
  lanes, with Euclidean masks, probability, ratchets, swing and microtiming.
- **A/B/C/D pattern variations** and a non-destructive seeded generative
  overlay with global and per-lane locks.
- **Stereo delay, FDN reverb and a protected master stage** with soft
  saturation, a fixed ceiling and one authoritative Master Volume.
- **A 20-source, 8-slot modulation matrix**, four LFOs and six smoothed
  performance macros: Density, Motion, Tension, Space, Dirt and Chaos.
- **Sample-accurate transport**, versioned STATE, live diagnostics, a diagnostic
  stereo tone and BLE-MIDI on channels 1, 2 and 10.
- **Browser, Windows, Linux and Android controllers** built from the same
  dependency-free surface, with no CDN or runtime network dependency.

| Sequencer | Sound | FX & Mod |
|---|---|---|
| ![Sequencer workspace](docs/media/sequencer.png) | ![Sound workspace](docs/media/sound.png) | ![FX and modulation workspace](docs/media/fx.png) |

## Documentation map

| I want to… | Read |
|---|---|
| Wire the DAC, LED and board | [Hardware](#hardware) |
| Build and flash the firmware | [Build and flash](#build-and-flash) |
| Run the controller in a browser | [Browser control](#browser-control) |
| Install the desktop or Android app | [Windows](#windows-desktop-application) · [Linux](#linux-desktop-application) · [Android](#android-application) |
| Understand the synthesis engine | [Harmonic performance](#harmonic-performance) · [Texture engine](#texture-engine) · [Percussion engine](#percussion-engine) |
| Connect MIDI or Serial | [Serial control](#serial-control) · [Control protocol](#control-protocol) |
| Contribute a change | [CONTRIBUTING.md](CONTRIBUTING.md) · [Code of Conduct](CODE_OF_CONDUCT.md) |
| Build or verify a release | [Release engineering](#release-engineering) · [RELEASE.md](RELEASE.md) |
| Report a security problem | [SECURITY.md](SECURITY.md) |

## Project status

Firmware **0.26.0** / protocol **23** / Scene schema **1.1** is a release
candidate. The 25-test host DSP suite and the 258-test browser/application suite
pass, both embedded environments compile, and the 114 factory Scenes render
deterministically. Physical listening, a long BLE/MIDI soak and the subjective
stereo review remain open; measured gate evidence is recorded in
[RELEASE.md](RELEASE.md).

<details>
<summary>Full feature list</summary>

The firmware provides a sample-accurate transport, an optional metronome that is
silent by default, independent two-oscillator Harmonic voices with Poly,
Mono/Legato and latched Drone modes (two in Balanced Space, three in Wide
Harmony), two editable sample-offset Harmonic sequencer lanes, a root/scale
harmonic field with optional MIDI quantization and user-scale editing, exact
ratio intervals, detune and dissonance, long envelopes, band-limited saw/square
waves, a resonant multimode filter, filter envelope, drift and optional
sync/fold/drive, a synthesized stereo Texture engine with two independent noise
colours, resonant filter paths, dust/crackle, slow random movement and two
scheduler lanes, a four-voice Percussion engine with Pulse/Kick, Noise/Snare,
Metal/Hat and Modal/Ping models and four more scheduler lanes, Euclidean masks,
event probability, bounded velocity variation, ratchets, swing and signed
microtiming across all eight lanes, four independent A/B/C/D pattern variations
with bar-aligned manual and seeded probabilistic switching, a non-destructive
seeded generative overlay with global and per-lane locks, a shared stereo delay
with independent Harmonic, Texture and Percussion sends, ping-pong and multi-tap
modes, filtered feedback and interpolated time modulation, a four-line half-rate
FDN reverb with damping and modulated stereo tails, a protected master stage with
soft saturation, Master Volume and a fixed ceiling, a twenty-source eight-slot
modulation matrix with four LFOs, random walks, triggered sample-and-hold,
sequencer values and MIDI CC, six smoothed performance macros for Density,
Motion, Tension, Space, Dirt and Chaos, a complete volatile Scene snapshot with
atomic validated recall, BLE-MIDI channels 1, 2 and 10, Serial and Bluetooth
control, live diagnostics, a diagnostic stereo tone, and offline
tone/drone/texture/percussion renderers built from the same DSP source as the
firmware. The dependency-free browser application, built from modules under
`web/src/` into the single self-contained document `web/dist/index.html`, exposes
the same controls and diagnostics over Web Bluetooth and Web Serial.

</details>

## Safety, warranty and licensing

**Hearing safety.** DRIFT controls an instrument that can produce loud sound.
Set a comfortable listening level before playing, use the master volume and
Panic controls deliberately, and protect your hearing. Do not use the
instrument or this controller at a volume that masks warning sounds or causes
discomfort. Audio continues on the instrument if a control link drops.

**No warranty.** The software and documentation are provided "as is", without
warranty of any kind, express or implied, including but not limited to the
warranties of title, non-infringement, merchantability or fitness for a
particular purpose. You are responsible for determining whether the software
is appropriate for your use and for any risk arising from it.

**Licence.** DRIFT firmware, the DRIFT control surface and the DRIFT Controller
application are licensed under the Apache License, Version 2.0
(Apache-2.0). The full text is in [LICENSE](LICENSE). Third-party attribution
notices are in [NOTICE](NOTICE), and the generated name/version/licence
inventory for npm packages and Rust crates is in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). The same licence and notices
are shown in the application's About dialog; the Windows installer displays the
licence before installation, and the Linux deb installs all three files.

**Contributions.** Contributions are accepted under Apache-2.0 without an
additional contributor licence agreement. By submitting a change you confirm
that you have the right to license it under those terms. See
[CONTRIBUTING.md](CONTRIBUTING.md) and the
[Code of Conduct](CODE_OF_CONDUCT.md). Please report security problems through
the private process in [SECURITY.md](SECURITY.md), never in a public issue.

**Project names.** The Apache-2.0 licence covers the software. It does not
grant permission to use the names "DRIFT" or "DRIFT Controller", the project
logo or other brand identifiers, except as required for reasonable and
customary use in describing the origin of the work. Brand protection, if
wanted, is a separate policy.

These statements are engineering choices and a plain-language summary, not
legal advice.

## Hardware

The primary and release target is the ESP32-S3-DevKitC-1 N16R8. The same wiring
works on the ESP32-C3 Super Mini, but the C3 is an unguaranteed fallback for
lighter scenes only.

| PCM5102A | ESP32-S3 / ESP32-C3 |
|---|---|
| BCK | GPIO4 |
| LRCK / WS | GPIO5 |
| DIN / DOUT | GPIO6 |
| VIN | 3V3 |
| GND | GND |
| SCK | GND |
| FMT | GND |
| DEMP | GND |
| XSMT | 3V3 |

The PCM5102A is self-clocked from BCK; MCLK is not connected. Use both DAC
output channels for stereo verification. The diagnostic tone plays 440 Hz on the
left channel and 660 Hz on the right channel.

The ESP32-S3 onboard addressable RGB LED shows the transport pulse: quarter
notes are blue and the bar downbeat is amber. Both GPIO38 (v1.1) and GPIO48
(v1.0) are initialized so either board revision works. The LED driver starts
after NimBLE sync so its RMT allocation cannot block the BLE stack bring-up.

## Toolchain

The Bluetooth stack is the NimBLE component bundled with the pinned ESP-IDF
below. DRIFT uses only public NimBLE/GAP/GATT APIs; no framework patch is applied,
and no manual patch procedure is required for a clean build.

The PlatformIO environment is pinned to:

- PlatformIO Core 6.2.0 or compatible
- `platform-espressif32` 8.0.0
- `framework-espidf` 4.60100.0, which is ESP-IDF 6.1.0
- Xtensa GCC 15.2.0+20251204 for `esp32s3`
- RISC-V GCC 15.2.0+20251204 for `esp32c3`
- primary and release target `esp32s3`, 240 MHz, 16 MB flash, 8 MB octal PSRAM
- best-effort fallback `esp32c3`, 160 MHz, 4 MB flash; heavy factory scenes are not guaranteed

The audio task is pinned to core 1 on the dual-core S3; BLE, Serial and diagnostics
stay on core 0.

Firmware audio configuration is centralized: 44100 Hz, 16-bit, stereo, with
`DRIFT_BLOCK_FRAMES = 384`. Each I2S/render block contains 384 frames (768
interleaved stereo samples) and lasts approximately 8.71 ms. Sequencer events
still execute at exact sample offsets. Harmonic performer servicing and
performance-macro smoothing retain their 128-frame control quanta within each
render block; the I2S/render block itself is 384 frames.

## Transport and timing

- Play and Stop are controlled through the public Serial transport contract.
- Tempo is an integer BPM from 30 to 300 and defaults to 120.
- The beat clock uses integer rational phase, not floating point, so fractional
  beat lengths do not accumulate tempo drift.
- The scheduler plans at least two render blocks ahead into a statically
  allocated 256-event queue.
- Transport events carry absolute 64-bit sample timestamps. The metronome
  triggers at sample offsets inside a render block.
- The scheduler queue preserves transport, panic and Note Off events, coalesces
  repeated pending controls and exposes dropped/coalesced counters.
- External controls use a separate bounded 64-entry queue. Repeated controls
  coalesce before they consume capacity; Note On/Off order is preserved; panic,
  All Notes Off and transport are never displaced by ordinary controls. Drops,
  coalescing and every saturated post are reported as separate counters.
- Tempo changes cancel stale future beats and reschedule from the current phase.
- Stop cancels future beats; the current 28 ms click tail is allowed to finish.
- Accented clicks occur every fourth beat.
- The sequencer uses the same sample clock and rational phase accumulator. Its
  ticks are planned two blocks ahead, and each tick is applied at its exact sample
  offset by splitting the Harmonic render. Pattern data is read when the tick
  fires, so note, chord, length and direction edits take effect on the next step
  boundary without moving the global audio-clock phase.
- Ratchet subdivisions and signed microtiming are separate internal events with
  absolute sample timestamps. They never expand or rewrite the authored base
  steps, so independent lengths, divisions, directions and polyrhythms keep their
  original phase.

## Harmonic performance

- Two guaranteed Harmonic voices in **Balanced Space**, or three in **Wide Harmony**. Four-voice capacity exists but is not enabled after benchmarking. Each voice contains two oscillators selectable as
  sine, triangle, PolyBLEP band-limited saw or square/PWM, independent Q15 levels,
  coarse interval from -24 to +24 semitones, fine detune from -100 to +100 cents,
  and a shared voice level and pan.
- Poly mode allocates up to the selected voice limit independently for chords.
  Notes above the limit steal a voice; releasing voices are preferred, then the
  quietest, then the oldest. The stolen voice fades for 8 ms before retriggering,
  so allocation does not cut the waveform abruptly. Lowering the limit releases
  excess voices through their normal release envelopes.
- Mono/Legato mode uses last-note priority with an eight-note held stack and a
  configurable glide from 0 to 5000 ms. Note changes move pitch without restarting
  the amplitude or filter envelope; Note Off returns to the previous held note.
- Drone mode latches up to the selected voice limit. Note Off is ignored, a
  repeated Note On unlatches that note, and further notes replace the oldest
  latched note with a glide. All Notes Off or panic clears the drone.
- CC64 sustain works in Poly and Mono without exceeding the voice capacity. CC123
  and CC120 release all voices. The compile-time ceiling is four voices; the
  selectable profiles expose Balanced Space (2) and Wide Harmony (3). Four
  voices are deliberately not selectable until they fit the release budget.
- A bounded harmonic field with root, register low/high, and minor pentatonic,
  Dorian, Phrygian, major, minor, whole-tone or user-defined scales. Quantize can
  be enabled for MIDI and browser notes or left chromatic; field changes release
  held notes to avoid stale note-off mappings.
- Oscillator B can use conventional semitone intervals or exact ratio intervals
  (1:1, 2:1, 3:2, 4:3, 5:4, 6:5, 7:4, 9:8). Fine detune remains available.
  Dissonance spreads the two oscillators apart from 0 to 100 cents, producing
  controlled beating and clusters without invalid pitch values.
- The harmonic-field contract exposes the scale mask, register bounds, allowed
  note count and enumerated allowed notes so future generative lanes can select
  bounded notes through the same rules as live input.
- A two-pole TPT state-variable filter with low-pass, band-pass and high-pass
  modes, cutoff from 20 Hz to 18 kHz, bounded resonance up to controlled
  self-oscillation, and smoothed cutoff/resonance updates.
- A built-in filter ADSR from 1 ms to 20 seconds with bipolar envelope amount,
  plus slow pitch and cutoff drift. Neither uses a future modulation-matrix slot.
- Optional hard sync, wavefolding and cubic drive; each is bypassed when disabled.
- A long-range attack/release amplitude envelope from 1 ms to 20 seconds. Attack
  starts from the current gain, and release is click-free. Note changes keep phase
  running, so retriggering and transitions do not restart the waveform.
- Transport Stop releases all Harmonic voices through their configured release.
- BLE-MIDI channel 1 and the browser note controls use the same note, velocity,
  pitch-bend and filter-control path. Pitch bend defaults to a two-semitone range.
  Incoming MIDI runs on the audio event queue, never on the control task's live
  voice state.
- The state payload exposes the current note, velocity, gate, envelopes, oscillator
  settings, ratio, dissonance, filter, character, drift, performance mode,
  active/gate voice counts, capacity, glide and harmonic field for browser
  diagnostics.

## Modulation matrix

- Four LFOs support sine, triangle, saw-up, saw-down and square shapes, editable
  phase and rates from 1 mHz to 40 Hz. Two random walks and two triggered
  sample-and-hold generators use independent xorshift streams.
- Every sequencer lane exposes its current step velocity as a modulation source;
  Harmonic lane ticks trigger S&H 1 and Percussion lane ticks trigger S&H 2.
- Four MIDI CC sources have editable controller numbers, defaulting to CC16-19.
  Any incoming channel can supply them.
- Eight routes select a source, a destination, a signed Q15 amount and unipolar
  or bipolar interpretation. Unipolar uses the full source range; bipolar centres
  it. Sources are never destinations, so modulation-of-modulation is excluded.
- Destinations cover Harmonic pitch and cutoff, Texture cutoff and resonance,
  Percussion tune, decay and dirt, Delay time, feedback and wet, Reverb size,
  damping and wet, and Master Volume.
- The matrix runs every 16 samples, smooths destination values, and applies
  click-sensitive parameters at control-rate boundaries while the engines retain
  their own sample-rate smoothing. Built-in envelopes and pitch/filter drift do
  not consume routes.

## Quality profiles

- **Balanced Space** is the release profile: two Harmonic voices with the full
  Balanced Space FX path. In a historical 128-frame-block measurement, a
  representative mixed Scene with Harmonic, both Texture lanes, all four dense
  Percussion lanes, eight modulation routes, maximum-feedback multi-tap Delay,
  maximum-size Reverb and all six macros at 127 measured **69.5% average CPU /
  2472 µs maximum**, with zero underruns, queue overflows or deadline misses.
  These are not current 384-frame-block measurements.
- **Wide Harmony** raises the Harmonic limit to three voices. A historical
  128-frame-block three-voice chord smoke test measured **2573 µs maximum** with
  zero underruns. Use it for lighter scenes; Balanced Space remains the
  dense-scene profile.
- Four Harmonic voices are implemented in the voice pool but deliberately not
  selectable: the complete mixed path did not satisfy the release budget.
- **The archived 0.25.0 S3 serial screening covers the original 54-scene
  catalog.** With a 1-second settle and a 3-second measurement interval per
  scene, CPU estimates ranged from **29.3% to 70.5%**; Modular Torrent (ID 37)
  was worst at **70.5%**. Every measured scene had zero deadline deltas, zero
  underruns and zero I2S overflows. This is short-interval 384-frame-block
  evidence, not a long soak or a like-for-like repeat of the historical
  10-second screening. The full table is in `RELEASE.md`.
- **Archived S3 serial screening also covers the 20 Techno scenes.** A 2-second
  interval per scene measured **58.8-80.7%** CPU, worst Rave Ghost (ID 63) at
  **80.7%**, with zero underruns and zero I2S overflows. Acid Meridian (ID 56)
  showed one deadline delta in its 2-second interval; a 5-second repeat was
  clean at **75.2%**. These are historical short screening runs, not a long soak.
- **S3 serial screening passes for DnB/Psy-Trance IDs 74-113.** All 40 scenes
  loaded; final/clean measurements ranged from **59.0% to 81.6%** CPU, with
  Crystal Trance (ID 106) highest at **81.6%**, zero underruns and zero I2S
  overflows. Initial deadline deltas at Amen Signal (77), Urban Frequency (90)
  and Sonic Mandala (102) were cleared by clean 5-second repeats. Amen Signal
  and Sonic Mandala required Mono Harmonic mode optimization to reduce Poly
  load, then measured **73.6%** and **69.2%** respectively with zero deadline
  deltas, underruns and I2S overflows; Urban Frequency's clean repeat measured
  **77.5%** with the same zero counters. These are short screening runs, not a
  long soak.
- Historical 0.24.0 screening of the previous 24-scene catalog used 128-frame
  blocks and measured **34.2-79.9%**; Broken Tessellations (old ID 16) and
  Terminal Frost (old ID 23) were the 79.9% worst cases. Those results are not
  evidence for the expanded 114-scene catalog. `RELEASE.md` preserves them separately.
- Profile and voice limit are explicit parameters (`0x0d00`, `0x0d01`) and
  browser controls. Lowering either limit releases excess voices through their
  normal release envelopes; no sample rate, FX allocation or voice limit changes
  automatically under transient load.

## Performance macros

- Six macros use 0..127 values with a neutral centre of 64. They offset stored
  base parameters rather than replacing them, so returning a macro to neutral
  restores the authored sound exactly.
- Density deterministically gates events below neutral and adds bounded ratchets
  above it without changing the Harmonic voice limit. Chaos scales event
  probability, velocity, swing and microtiming deviations; at zero probability
  decisions are deterministic and autonomous variation is suppressed.
- Motion scales matrix modulation depth and delay/reverb movement. Tension adds
  dissonance, pitch/filter drift, Harmonic resonance and Percussion
  inharmonicity. Space opens Delay/Reverb sends, reverb size, feedback, wet mix
  and Texture width. Dirt adds Harmonic drive/fold and Percussion dirt.
- Macro values are smoothed in their existing 128-frame control quanta,
  independently of the 384-frame I2S/render block, and always clamp to safe
  ranges. Master Volume remains a separate `0x0900` control.
- MIDI CC20 Density, CC21 Motion, CC22 Tension, CC23 Space, CC24 Dirt and CC25
  Chaos match the browser macros. CC1 aliases Motion and CC26 controls Master
  Volume. The Perform panel sends the same parameter ids without downloading a
  scene.
- The Perform workspace has a **Perform mode** toggle. It starts off, and every
  factory, user-slot, archive or volatile Scene load resets it to off. While off,
  all six macros are locked at 50% and DRIFT receives neutral macro values. The
  loaded Scene's macro values are cached; enabling Perform mode restores them.
  Turning it off again immediately returns all macros to neutral.

## Volatile scene

- Save captures one complete live Scene in RAM: Harmonic voice parameters,
  mode, glide and limit, the harmonic field, all four A/B/C/D pattern banks,
  Texture and Percussion parameters and patterns, Delay, Reverb, Master
  Volume, modulation sources/routes and authored bases, six macros and their
  authored bases, quality profile, tempo, transport state and seed policy.
- The snapshot is a versioned binary structure with stable section ids, a
  declared payload length, CRC-32 integrity and schema major/minor handling.
  Unknown sections are ignored and missing sections receive documented engine
  defaults, so compatible additions do not invalidate existing snapshots.
- Recall validates the whole snapshot before touching the engine. It then
  releases held notes, applies the patch and lane patterns inside one audio
  block, and only afterwards resumes scheduling. A rejected snapshot leaves
  the live Scene unchanged.
- The browser's **Scenes** workspace exposes **Save scene** and **Recall
  scene**. Save and Recall
  are protocol opcodes `0x20` and `0x21`; both are also available over Bluetooth.
- The volatile snapshot is separate from the eight user slots and the autosaved
  working state, which survive power-off in NVS. One hundred fourteen read-only
  factory scenes are firmware content and never occupy user-slot storage.

## Scene transfer and JSON archive

- **Download JSON** asks the firmware to capture the live Scene and streams the
  versioned binary snapshot in offset-addressed chunks (`0x22` GET_SCENE,
  `0x23` GET_SCENE_CHUNK, `0x87` SCENE_DATA). Each chunk carries the total
  length, the end-to-end CRC-32 and its byte offset. The browser converts the
  binary to human-readable, versioned JSON and downloads it; no firmware JSON
  parser is involved.
- **Import JSON** validates the archive in the browser (format, schema major,
  every section and field range) and re-encodes it into the binary Scene. Upload
  uses `0x24` SCENE_BEGIN with the total length and CRC-32, then `0x25`
  SCENE_CHUNK (binary, Bluetooth) or `0x28` SCENE_BASE64_CHUNK (base64 text,
  Web Serial), and finally `0x26` SCENE_COMMIT. `0x27` SCENE_ABORT cancels a
  transfer.
- The device accepts only contiguous, in-order chunks that fit the declared
  length. Incomplete, reordered, corrupted or incompatible transfers leave the
  live Scene unchanged. Commit verifies the end-to-end checksum, decodes and
  validates the whole Scene, then applies it through the same atomic recall path
  as a volatile snapshot.
- JSON is lossless: a binary Scene decoded to JSON and encoded back produces
  identical bytes. Incompatible schema versions and invalid values are reported
  in the English UI before any transfer starts, and device-side failures carry a
  scene error detail in the ACK.
- An active transfer is aborted when Bluetooth disconnects and after 15 seconds
  without a valid chunk. A reconnect or a timed-out transfer can therefore begin
  again without restarting the instrument or leaving the storage path locked.

## User scene slots and autosave

- Eight user slots persist complete validated Scenes in a 512 KB NVS partition
  declared by `firmware/partitions.csv`; flashing a build with a different
  partition table may require one full erase, which also clears stored slots.
  Each blob carries a container magic, version, slot identity, declared length
  and CRC-32 around the versioned binary Scene. Corrupt, truncated, mismatched
  or incompatible blobs are rejected without changing the live Scene or the
  other slots.
- **Save slot** captures the live Scene and writes it to the selected slot;
  **Load slot** validates the stored blob, copies it to the live Scene and uses
  the same atomic recall path as a volatile snapshot. The browser marks occupied
  slots from the slot mask (`0x2b` SCENE_SLOT_INFO, `0x88` SCENE_SLOT_DATA).
- MIDI Program Change values 0-7 load user slots 1-8 on any channel.
- The read-only factory catalog contains 114 scenes in seven contiguous UI/ID
  groups. IDs 54-73 form the Techno group, with four-on-the-floor kick patterns,
  bass/stab sequences, noise and metal percussion, modulation and A/B/C/D
  variations. DnB IDs 74-93 use two-step/breakbeat kicks, syncopated sub/reese
  bass, ghost snares, hats and A/B/C/D variations. Psy-Trance IDs 94-113 use
  four-on-the-floor kicks, offbeat bass steps 2/6/10/14, 16th-note arps, hats
  and A/B/C/D variations. In protocol 23 the former IDM IDs 14-23 moved to
  24-33; Null Pointer Dub remains an IDM scene, now at ID 32:

  | Group | ID | Factory Scene |
  |---|---:|---|
  | Original | 0 | Slow Field |
  | Original | 1 | Shortwave Garden |
  | Original | 2 | Rust Mechanics |
  | Original | 3 | Falling Orbits |
  | Ambient / Drone | 4 | Glass Estuary |
  | Ambient / Drone | 5 | Low Tide Relay |
  | Ambient / Drone | 6 | Aerial Ferrofluid |
  | Ambient / Drone | 7 | Distant Chapel |
  | Ambient / Drone | 8 | Solar Dust |
  | Ambient / Drone | 9 | Rain on Glass |
  | Ambient / Drone | 10 | Suspended Signal |
  | Ambient / Drone | 11 | Granite Harmonics |
  | Ambient / Drone | 12 | Polar Loom |
  | Ambient / Drone | 13 | Night Reservoir |
  | Ambient / Drone | 14 | Velvet Meridian |
  | Ambient / Drone | 15 | Glassine Canopy |
  | Ambient / Drone | 16 | Subterranean Bloom |
  | Ambient / Drone | 17 | Cinder Horizon |
  | Ambient / Drone | 18 | Silent Relay |
  | Ambient / Drone | 19 | Opaline Drift |
  | Ambient / Drone | 20 | Winter Sirens |
  | Ambient / Drone | 21 | Hollow Aurora |
  | Ambient / Drone | 22 | Memory Bracken |
  | Ambient / Drone | 23 | Eventide Static |
  | IDM | 24 | Fracture Nursery |
  | IDM | 25 | Copper Polynomial |
  | IDM | 26 | Broken Tessellations |
  | IDM | 27 | Latency Cathedral |
  | IDM | 28 | Glass Cipher |
  | IDM | 29 | Servo Lament |
  | IDM | 30 | Violet Interrupt |
  | IDM | 31 | Asymmetric Bloom |
  | IDM | 32 | Null Pointer Dub |
  | IDM | 33 | Terminal Frost |
  | IDM | 34 | Parallax Servo |
  | IDM | 35 | Iridescent Glitch |
  | IDM | 36 | Fractal Knife |
  | IDM | 37 | Modular Torrent |
  | IDM | 38 | Cobalt Syntax |
  | IDM | 39 | Broken Vector |
  | IDM | 40 | Chrome Labyrinth |
  | IDM | 41 | Phantom Register |
  | IDM | 42 | Pixel Requiem |
  | IDM | 43 | Machine Reverie |
  | Dub | 44 | Blackboard Echo |
  | Dub | 45 | Copper Spring Dub |
  | Dub | 46 | Midnight Version |
  | Dub | 47 | Red Clay Echoes |
  | Dub | 48 | Submarine Skank |
  | Dub | 49 | Velvet One Drop |
  | Dub | 50 | Static Horizon Dub |
  | Dub | 51 | Thunderclap Tape |
  | Dub | 52 | Ghost Channel |
  | Dub | 53 | Kingston Orbital |
  | Techno | 54 | Concrete Pulse |
  | Techno | 55 | Berlin Shadows |
  | Techno | 56 | Acid Meridian |
  | Techno | 57 | Warehouse Signal |
  | Techno | 58 | Hypnotic Circuit |
  | Techno | 59 | Detroit Dawn |
  | Techno | 60 | Sub Bass Ritual |
  | Techno | 61 | Modular Pressure |
  | Techno | 62 | Iron Cathedral |
  | Techno | 63 | Rave Ghost |
  | Techno | 64 | Kinetic Bloom |
  | Techno | 65 | Midnight Motor |
  | Techno | 66 | Tunnel Vision |
  | Techno | 67 | Analog Surge |
  | Techno | 68 | Industrial Rite |
  | Techno | 69 | Strobe Memory |
  | Techno | 70 | Machine Funk |
  | Techno | 71 | Acid Rain |
  | Techno | 72 | Afterhours Relay |
  | Techno | 73 | Final Sequence |
  | DnB | 74 | Breakwater |
  | DnB | 75 | Jungle Circuit |
  | DnB | 76 | Sub Pressure |
  | DnB | 77 | Amen Signal |
  | DnB | 78 | Liquid Meridian |
  | DnB | 79 | Roller State |
  | DnB | 80 | Neuro Current |
  | DnB | 81 | Night Transit |
  | DnB | 82 | Bassline Oracle |
  | DnB | 83 | Chrome Breaks |
  | DnB | 84 | Deep Step |
  | DnB | 85 | Razor Rhythm |
  | DnB | 86 | Velvet Jungle |
  | DnB | 87 | Darkside Relay |
  | DnB | 88 | Solar Roller |
  | DnB | 89 | Ghost Amen |
  | DnB | 90 | Urban Frequency |
  | DnB | 91 | Fractal Break |
  | DnB | 92 | Low End Theory |
  | DnB | 93 | Final Drop |
  | Psy-Trance | 94 | Goa Horizon |
  | Psy-Trance | 95 | Fractal Forest |
  | Psy-Trance | 96 | Psychedelic Pulse |
  | Psy-Trance | 97 | Alien Ritual |
  | Psy-Trance | 98 | Full On Sunrise |
  | Psy-Trance | 99 | Twilight Circuit |
  | Psy-Trance | 100 | Mushroom Signal |
  | Psy-Trance | 101 | Astral Bass |
  | Psy-Trance | 102 | Sonic Mandala |
  | Psy-Trance | 103 | Lunar Trip |
  | Psy-Trance | 104 | Electric Shaman |
  | Psy-Trance | 105 | Hyperspace Relay |
  | Psy-Trance | 106 | Crystal Trance |
  | Psy-Trance | 107 | Quantum Kriya |
  | Psy-Trance | 108 | Neon Serpent |
  | Psy-Trance | 109 | Cosmic Offbeat |
  | Psy-Trance | 110 | Digital Soma |
  | Psy-Trance | 111 | Infinite Loop |
  | Psy-Trance | 112 | Desert Yantra |
  | Psy-Trance | 113 | Final Ascension |

- **Load factory** applies ID `0..113` through the same validated recall path;
  **Copy to slot** writes a factory scene into any user slot without changing
  the live Scene or the factory original (`0x2c` SCENE_FACTORY_LOAD, `0x2d`
  SCENE_FACTORY_COPY).
- A separate storage task debounces persistent working-state edits by 1.5
  seconds and writes only after parameter movement stops. Once the debounce has
  expired, `autosave_take_due` checks the live transport flag: if transport is
  running it refuses to run NVS and leaves the save pending while playing. A
  short atomic gate chooses between starting playback and claiming an autosave
  write; Play or Scene recall arriving during a write is retried on the next
  audio block. The pending save executes after transport **Stop**, avoiding
  flash stalls during audible playback; ordinary
  edits made while transport remains playing are not saved before Stop. The
  audio task captures the Scene and never reads or writes NVS. On boot the
  autosaved working state is validated
  and recalled if present; otherwise the instrument starts with its defaults.
  **Resume last scene on power-on** is a persistent NVS setting (`0x0f00`
  AUTOSTART): when enabled, a Scene that was playing resumes; when disabled, the
  Scene is restored stopped. Seed policy and locks are part of the Scene and
  therefore persist through the same autosave.
- The BOOT button toggles transport on a short press (30-1000 ms) and ignores
  longer holds. GPIO0 is used on the ESP32-S3 and GPIO9 on the C3 fallback.

## Harmonic sequencer

- Lane 0 and lane 7 are the two Harmonic lanes; the representation is an
  eight-lane array so Texture and Percussion lanes use the same pattern and
  scheduler model. Both Harmonic lanes share the voice allocator but keep
  independent patterns, lengths, divisions and directions.
- A pattern has 1 to 64 steps, a rational tempo division (1/1, 1/2, 1/4, 1/8,
  1/8T, 1/16, 1/16T or 1/32), forward, reverse or ping-pong direction, and an
  enable switch.
- Every lane also has an event probability from 0 to 100%, a bounded velocity
  variation from 0 to 127, 1 to 8 ratchets per step, swing from 0 to 100%, signed
  microtiming from -1000 to +1000 samples, and a 64-bit Euclidean mask. The mask
  is generated from editable steps, pulses and rotation and gates base steps
  without changing stored step data.
- Probability and velocity variation use a deterministic per-lane stream derived
  from the editable 32-bit seed and lane index. Restarting a lane from the same
  seed reproduces the same decisions, and edits in one lane do not reshuffle
  another.
- Each step holds a rest or a chord of up to four MIDI notes and one velocity.
  Notes are sorted and deduplicated. A step lasts until the next boundary; rests
  release the previous chord, so envelope release tails overlap naturally.
- Chord notes pass through the current harmonic field, then through the Poly,
  Mono or Drone allocator. Quantization can collapse a chord to fewer selected
  notes. Poly chords above capacity follow the existing stealing rule; a chord
  does not silence an unrelated chord in advance.
- Drone steps replace the previous latched set at each boundary. Mono steps use the
  existing last-note priority. Stop and lane disable release all lane-owned notes.
- Browser editing supports step selection, four-note chord editing, velocity,
  audition, clear step, clear lane and length/division/direction controls. A
  second Harmonic lane editor covers slot 7 with the same controls. Lane chunks
  are 16 steps and use the same binary contract as Serial.
- A shared Rhythm lane editor exposes probability, velocity variation, ratchets,
  swing, signed microtiming, seed, Euclidean enable and a steps/pulses/rotate
  mask generator for any of the eight lanes. Changes are committed on the next
  render block and audition on the next scheduled step.
- Live pattern edits are committed to the audio task at the next render block;
  the next scheduled tick reads the new pattern. The scheduler never rewinds the
  transport phase or discards queued note-off protection.

## Pattern variations

- Four independent A/B/C/D banks each store all eight sequencer patterns,
  including chords, lengths, divisions, directions, probability, velocity
  variation, ratchets, swing, microtiming, Euclidean masks and seeds, plus both
  Texture step patterns and all four Percussion step patterns. Engine parameters,
  macros and FX settings are shared scene state, so selecting a variation never
  changes the unrelated sound design.
- While the transport is stopped, a variation selection applies within one audio
  block. While playing, a manual selection is queued and applied at the next bar
  downbeat. The switch clears future old-variation sequencer events, releases
  Harmonic, Texture and Percussion notes, restarts the new patterns at the bar and
  then resumes scheduling, so notes and queued events cannot survive into the new
  variation.
- Probability mode evaluates once per bar. A seeded, bounded choice selects a
  different variation with the configured chance. The same seed and decision count
  reproduce the same sequence, while chance 0 disables automatic switching.
- The browser exposes A/B/C/D, manual or probability mode, chance, seed and seed
  randomisation. A queued switch is shown beside the currently active variation;
  after the bar, lane editors reload from the newly active bank.

## Generative variation

- The generative overlay is a separate copy of the active A/B/C/D bank. It
  changes permitted steps, notes, velocities, ratchets, microtiming and step
  parameters without modifying the authored base, so clearing the overlay or
  regenerating it cannot destroy edited patterns.
- A 32-bit base seed is independent of the A/B/C/D switching seed. Each domain
  and lane derives its own stream from the seed, generation counter, phrase and
  lane index, so editing one layer does not reshuffle another.
- **Lock seed** freezes the overlay and makes the same seed reproduce the same
  musical decisions. **Evolve** rebuilds the unlocked layers at phrase
  boundaries. **Regenerate** explicitly advances the generation counter and
  rebuilds immediately; it never happens as a side effect of editing.
- Global and per-lane locks preserve the selected lanes. The note range, allowed
  degree mask, density, fill chance and maximum changes per phrase bound every
  generated gesture. Fills are only introduced at phrase boundaries.
- Seed, generation, policy, locks, note range, degrees, density, maximum change,
  fill and phrase length are stored in the Scene seed-policy section, survive
  binary/JSON round trips and autosave, and are exposed as `0x0e00..0x0e0a`
  parameters.

### Historical harmonic profiling (128-frame blocks)

The following are historical early steady-state measurements on the ESP32-C3
fallback at 44.1 kHz with 128-frame render blocks, reported against the 2902 us
(approximately 2.90 ms) block period. They are not current measurements: the
current firmware uses 384-frame I2S/render blocks of approximately 8.71 ms.
Current all-54 S3 serial screening is recorded separately in `RELEASE.md`. The
historical C3 results follow:

- idle: 5.1% CPU, 149 us average, 688 us maximum;
- one Mono voice: 20.6% CPU, 598 us average, 784 us maximum;
- two-voice Poly chord: 34.8% CPU, 1009 us average, 1191 us maximum;
- two voices with notes 96 and 100, saw/square, maximum resonance, filter envelope,
  drift, hard sync, wavefold and drive: 45.9% CPU, 1332 us average, 1542 us maximum,
  with zero underruns, deadline misses or I2S queue overflows;
- two-voice Poly with 7:4 ratio, 100-cent dissonance, maximum resonance, filter
  envelope, hard sync, wavefold, drive and maximum pitch/filter drift: 41.6% CPU,
  1208 us average, 1405 us maximum, with zero underruns and deadline misses;
- one Harmonic lane retriggering a two-note chord every 1/8 step: 17.2% CPU,
  500 us average, 1599 us maximum, with zero underruns and deadline misses;
- one Texture lane at 1/8 with gate, filter, burst and sample-and-hold steps,
  dust and slow AM active: 25.2% CPU, 731 us average, 1155 us maximum, with zero
  underruns and deadline misses;
- all four Percussion lanes at 1/32 and 300 BPM, all four models, alternating
  velocity, tune, decay and dirt step values: 25.7% CPU, 747 us average,
  2412 us maximum, with zero underruns and deadline misses;
- all four Percussion lanes with probability 88, ratchet 2, swing 20 and
  +50-sample microtiming: 40.9% CPU, 1187 us average, 2433 us maximum, with zero
  underruns and deadline misses;
- an active 279 ms delay with 30,000-Q15 feedback and all three sends driven,
  without dense sequencing: 8.8% CPU alone and zero underruns or deadline misses;
- the representative Balanced Space mixed Scene: two Harmonic voices, both
  Texture lanes, all four dense Percussion lanes, eight modulation routes,
  maximum-feedback multi-tap Delay, maximum-size Reverb and all six macros at
  127: **69.5% CPU, 2015 us average, 2472 us maximum**, with zero underruns,
  queue overflows or deadline misses;
- three Harmonic voices with default FX: 2573 us maximum, zero underruns and
  queue overflows. Four voices are not a selectable profile.

## Texture engine

- One stereo Texture processor uses two independent xorshift noise streams. White,
  pink-ish (two cascaded one-pole sections) and brown-ish (leaky integrator with DC
  removal) colours are fixed-point, bounded and DC-protected.
- Two resonant TPT filter paths run per channel in serial or parallel. The paths
  share cutoff/resonance/mode controls while left and right cutoffs spread apart
  with the decorrelation setting.
- Decorrelation blends the two noise streams between mono and fully independent
  stereo, then width scales the mid/side image from mono to 200%.
- Dust/crackle generates bounded short noise impulses with density and level
  controls. A slow random amplitude walk supports wind and surf movement. All
  original four factory Scenes shipped with dust density and level at 0; it
  remains an editable texture control.
- Gate and burst envelopes are smoothed. Burst length follows the step value or
  the global burst control; release decays to silence without a reset discontinuity.
- Texture level, width and FX send are independent. The FX send is stored for the
  shared spatial processor added by the FX tickets.
- Texture lane 0 uses global lane slot 1 and texture lane 1 uses slot 2, so both
  reuse the common rational scheduler, length, division, direction and enable
  controls. Harmonic lane 0 remains slot 0.
- A texture step carries flag bits for gate, burst, filter and sample-and-hold,
  plus velocity, cutoff, resonance, burst and hold values. Gate steps open the
  layer until the next step; empty steps close it. Filter steps set cutoff and
  resonance. S&H steps jump immediately to their hold cutoff.
- Browser editing exposes both 64-step lanes, per-step flags and parameters, gate
  and burst buttons, colour/filter/routing, cutoff/resonance, decorrelation, dust,
  slow AM and level/width/FX send. Lane chunks are 16 steps over Serial and BLE.
- When the layer is silent (zero level, or no gate/burst/dust activity), the
  render path writes zero and skips the noise/filter work. The historical
  128-frame-block idle profile above measured 5.1% with all engines present;
  that is not a current 384-frame-block measurement.
- Stop, All Notes Off and Panic suspend the Texture layer completely, including
  dust/crackle; the next gate or burst resumes it. A stopped transport is
  therefore digital silence rather than a continuing crackle bed.
- No samples, granular engine, convolution or audio input are used.

## Percussion engine

- Four independent Percussion voices default to Pulse/Kick, Noise/Snare,
  Metal/Hat and Modal/Ping. Each has tune, decay, tone, dirt, inharmonicity,
  level, pan, FX send, choke group and MIDI note.
- Pulse combines a sine/triangle body, a fast pitch envelope and a high-passed
  noise click. Tone blends sine and triangle; dirt adds bounded soft saturation.
- Noise runs a velocity-brightened band-pass noise body through a resonant TPT
  filter and adds two short inharmonic tonal partials.
- Metal sums four sine components at inharmonic ratios, adds a filtered noise
  transient, then applies high-pass and tone-controlled low-pass filtering.
  Decay covers short hats through long open metal; inharmonicity spreads the
  partial ratios and dirt adds bounded saturation.
- Modal excites four inharmonic band-pass resonators with a short noise burst.
  Tune sets the fundamental, inharmonicity spreads the partials, decay damps the
  voice and tone shades the upper partials.
- Velocity scales level and increases brightness/drive. Retriggering ramps from
  the current amplitude over 1 ms, preserving oscillator and filter state so
  repeated hits remain click-free.
- Tune ranges are 20-200 Hz Pulse, 80-8000 Hz Noise, 400-12000 Hz Metal and
  40-4000 Hz Modal; the engine clamps per model. Decay is 20-3000 ms, tone and
  dirt are 0-127, and inharmonicity is 0-127.
- Choke groups 1 and 2 cut other voices in the same group over 5 ms. Group 0 is
  off. Metal voice 3 defaults to group 1, giving open/closed hat behaviour when
  another metal voice is assigned the same group.
- Percussion lanes 0-3 use global lane slots 3, 4, 5 and 6. All reuse the common
  rational scheduler, length, division, direction and enable controls.
- A percussion step carries gate and accent flags, velocity, tune offset, decay
  scale, tone offset and dirt offset. Gate fires a one-shot hit; accent adds 24
  velocity.
- Browser editing exposes all four voices, model selection, note/choke mapping,
  audition buttons, four 64-step lanes and the per-step controls. Lane chunks
  are 16 steps over Serial and BLE.
- The default MIDI channel-10 map is 36 Pulse, 38 Noise, 42 Metal and 45 Modal;
  every note number is editable. Note On triggers the matching one-shot, Note Off
  is ignored, and All Notes Off/All Sound Off release all voices over 5 ms.
- FX send routes each Percussion voice into the shared stereo delay.
- When all voices are silent, the render path writes zero and skips DSP work.

## Stereo delay

- One shared stereo delay receives independent Harmonic, Texture and Percussion
  sends. Harmonic send is a dedicated parameter; the existing Texture FX send and
  Percussion voice FX sends feed the same processor, so those controls remain
  authoritative for their layers.
- The delay line is a statically assigned 24,608-byte buffer (12,304 signed
  16-bit samples), giving a 279 ms maximum tap at 44.1 kHz. Nothing is allocated
  in the audio path.
- Ping-pong mode alternates repeats between left and right with smoothed panning.
  Multi-tap mode spreads 1-4 taps across the delay time with alternating stereo
  placement. Feedback passes through a one-pole damping filter, DC blocker and
  bounded soft saturation.
- Delay time, feedback, damping, wet mix and send gains are one-pole smoothed.
  Fractional tap reads are linearly interpolated, and an optional triangle LFO
  moves the read offset continuously, so time changes and modulation glide
  without abrupt read-offset jumps.
- Feedback is capped at 0.915 Q15, and the feedback path saturates before the
  line write, keeping extreme settings bounded.
- Browser editing exposes all three sends, time, taps, mode, feedback, damping,
  wet mix, modulation depth and modulation rate with the same controls over Serial
  and Bluetooth. STATE includes a delay diagnostics block followed by the pattern
  variation block.

## FDN reverb

- A four-line feedback delay network runs at 22.05 kHz. Harmonic, Texture and
  Percussion feed independent Q15 send levels into a mono send sum, which is
  low-pass filtered and decimated before the half-rate network. The wet output is
  interpolated back to 44.1 kHz stereo.
- The network uses exactly 12,288 signed 16-bit samples (24,576 bytes) split into
  four lines with a read margin for modulation. Together with the 24,608-byte
  delay line the static FX budget is 49,184 bytes. Both engines live in static
  storage in the audio task; nothing is allocated in the audio path.
- A normalized four-by-four Hadamard matrix diffuses the lines. Each feedback path
  has a one-pole damping filter, a Q16 DC blocker and bounded soft saturation. The
  size control maps to feedback from 0.305 to 0.946 Q15, hard-capped below
  instability.
- Size, damping, per-layer sends, wet mix, modulation depth (0-10 ms) and
  modulation rate (0-1000 mHz) are smoothed. Line reads and the wet upsample use
  linear interpolation, so modulation and parameter changes stay click-free.
- Short signals decay to silence; the engine reports an idle flag and skips work
  when its sends and lines are quiet.
- Browser editing exposes the three sends, size, damping, wet mix, modulation
  depth and rate over Serial and Bluetooth. STATE includes a reverb block at
  offset 576.

## Master output

- Dry Harmonic, Texture and Percussion, the metronome click, delay wet and reverb
  wet are summed into a static int32 stereo buffer and passed through the master
  stage. No layer bypasses protection.
- Master Volume is Q15 and smoothed. Below a knee at 28000 the stage is linear;
  above it a monotonic rational compressor approaches a fixed ceiling of 29203
  (approximately -1 dBFS) but never exceeds it.
- STATE reports the current volume, the peak of the last processed block, the
  number of saturated samples in that block and an activity flag.

Hard sync resets oscillator B on oscillator A's wrap; wavefolding adds folded
upper harmonics before the filter; drive applies pre-gain and a cubic soft clip.
The optional stages are bypassed by their enable flags, so the no-effect path does
not pay their per-sample cost.

## Build and flash

Run PlatformIO as a module from the repository root:

```powershell
python -m platformio run -d firmware -e esp32s3
python -m platformio run -d firmware -e esp32s3 -t upload
python -m platformio device monitor -d firmware -e esp32s3
```

For a best-effort ESP32-C3 build, use `-e esp32c3`. The C3 environment is pinned
to COM4; the S3 environment uses PlatformIO port auto-detection. C3 is not a
release target for dense factory scenes. Close any other program using the port
before flashing or monitoring.

Paired releases also attach two flashable ESP32-S3 images built from the same
PlatformIO output. The full image writes the bootloader, partition table and
application from offset `0x0`; the application image writes only the application
at its partition offset. The full image covers the NVS range with `0xFF`, so it
clears the eight user Scene slots; the application image preserves them.

```powershell
esptool.py --chip esp32s3 -p COM7 write_flash 0x0 "DRIFT-firmware-0.26.0-esp32s3-full.bin"
esptool.py --chip esp32s3 -p COM7 write_flash 0x90000 "DRIFT-firmware-0.26.0-esp32s3.bin"
```

## Serial control

The USB Serial/JTAG console runs at 115200 baud.

```text
play              start transport from the current audio clock
stop              stop future beats and release Harmonic, Texture and Percussion
note <0..127> [velocity]  trigger a Harmonic note
off <0..127>      release a Harmonic note
notesoff          release every layer without clearing FX tails
panic             release every layer and clear delay/reverb tails with 5 ms ramps
qstress <1..255>  flood the control queue with no-op level updates and report counters
mode <poly|mono|drone>  set Harmonic performance mode
glide <0..5000>   set Mono/Drone glide in milliseconds
tempo <30..300>   set tempo in BPM
level <0..100>    set metronome level
tone <on|off>     diagnostic stereo tone
status            print Harmonic, Texture, Percussion, transport, audio health, heap and stacks
help              list commands
```

The metronome starts stopped and its level defaults to 0, so it is silent until
`level` or the browser control raises it; send `play` after boot. `status` reports:

- `beat`: current musical beat count
- `clicks`: metronome triggers delivered to the click generator
- `pending`: events waiting in the scheduler
- `dropped` / `coalesced`: scheduler overflow handling counters
- `control=dropped/coalesced/overflows`: external control-queue pressure counters
- `deadline_misses`: render blocks whose DSP time exceeded the block period
- `underruns`: failed or short blocking I2S writes
- `queue_overflows`: I2S TX queue overflow callbacks
- `dma_sent`: DMA buffers completed by the I2S peripheral

The audio task never logs, allocates, or reads NVS. Periodic diagnostics run in a
separate idle-priority task, and a storage task owns debounced autosave and
Program Change slot loads.

## Browser control

The surface is written as source modules under `web/src/` and compiled into one
self-contained document, `web/dist/index.html`. Markup and styles stay in
`web/index.html`, which is the document template; the build inlines the compiled
module graph at its `<!-- build:bundle -->` marker. esbuild is the only
development dependency and the artifact has no runtime dependencies. All UI text
is English.

```powershell
npm install
npm run build
```

Serve the built artifact locally. Web Bluetooth and Web Serial require a secure
context; `localhost` qualifies but `file://` does not:

```powershell
npm run serve
```

Then open `http://localhost:8080/`. Opening `web/dist/index.html` directly from
disk does not work, because the browser withholds Bluetooth and Serial from
non-secure origins. `python -m http.server` over `web/dist` works equally well.

Both browser links sit behind the control-transport contract in
`web/src/transport/`. The application asks the host selector for a transport and
never calls Web Bluetooth or Web Serial directly; the same contract is exercised
by `tests/web/transport.test.mjs`.

### Application shell

The page opens as a perform-first instrument with six workspaces selected from
a persistent navigation bar: **Perform** (the opening workspace), **Sequencer**,
**Sound**, **FX & Mod**, **Scenes** and **Diagnostics**. A persistent header
carries the connection status with the Connect Bluetooth, Connect Serial,
Reconnect and Disconnect controls. A sticky transport bar always carries Play,
Stop, Tempo, the metronome level, the A/B/C/D variation state and mode, the
single Master Volume fader with its peak readout, and Panic. Switching
workspaces changes only which task area is visible: it never sends transport,
Scene or connection commands and never interrupts audio. On narrow screens the
transport bar re-flows into a compact sticky layout that keeps Play/Stop,
Tempo, Master Volume and Panic reachable without covering page content.
Workspaces other than the active one are hidden from display and removed from
keyboard and screen-reader navigation.

### Windows desktop application

The same single-file surface ships in a native Tauri v2 window. The shell in
`src-tauri/` embeds `web/dist/index.html` at build time; there is no dev server
and no runtime JavaScript dependency outside the document. The product name,
window title and identifier are fixed as **DRIFT Controller** and
`dev.drift.controller`. The window opens at 1280x800 with a 960x640 minimum and
is resizable.

Prerequisites:

- Rust stable for the MSVC target (`rustup default stable-x86_64-pc-windows-msvc`).
- Visual Studio Build Tools with **Desktop development with C++** (the MSVC
  linker and a Windows SDK). Run the commands below from a **Developer
  PowerShell** so `link.exe` is on `PATH`.
- Node 22 or newer (the repository is developed with Node 24).
- The Microsoft Edge WebView2 Evergreen runtime. The NSIS installer uses
  Tauri's `downloadBootstrapper` mode, so it downloads and installs WebView2
  when the runtime is missing.

```powershell
npm install
npm run tauri:dev     # builds web/dist, then opens the native window
npm run tauri:build   # builds the surface, then the NSIS and MSI installers
```

Installers are written under `src-tauri/target/release/bundle/`:

```text
bundle/nsis/DRIFT Controller_0.1.2_x64-setup.exe
bundle/msi/DRIFT Controller_0.1.2_x64_en-US.msi
```

The NSIS installer is per-user (`currentUser`), needs no administrator rights
and creates a Start menu shortcut. It displays the Apache-2.0 licence before
installation, and About shows the same licence and third-party notices. The MSI
is the standard Tauri per-machine package and may prompt for elevation.
Uninstalling is available from Windows Settings; the application starts no
service, tray icon or background process.

The desktop Rust shell registers no plugins, commands or network clients beyond
the native Bluetooth bridge, and the capability grant is limited to the core
window, webview and event defaults. The Android build adds only the in-repo
permission plugin described under **Android application**. The page makes no
outbound requests and runs entirely from the embedded artifact. The placeholder icon set in
`src-tauri/icons/` is generated reproducibly by `npm run icons`. The desktop
shell exposes native Bluetooth through `src-tauri/src/ble/` and does not expose
Serial, so Bluetooth is the only control transport in the desktop application.
The bridge never starts, stops or reconfigures the instrument's audio by itself.

The Windows binaries are intentionally unsigned, so SmartScreen shows the
standard **Windows protected your PC** prompt on first launch. Choose **More
info** and then **Run anyway** only after verifying the release checksum. Code
signing is not configured in this repository. Release notes publish the
checksums for both installer files.

### Linux desktop application

The same shell builds for Linux with the Tauri v2 bundler. Two package formats
are shipped: an **AppImage** that runs without installation and a **deb** for
Debian-derived distributions. Flatpak and Snap are intentionally absent: there
is no Flatpak manifest and no Snapcraft file in the repository, and neither is
part of the release.

Prerequisites:

- A Debian or Ubuntu desktop. The package build below is validated on
  Ubuntu 24.04; Ubuntu 22.04 also compiles.
- Node 22 or newer (the repository is developed with Node 24) and Rust stable
  with the `rustfmt` and `clippy` components.
- WebKitGTK 4.1 and the Tauri build dependencies:

```bash
sudo apt-get update
sudo apt-get install -y --no-install-recommends \
  build-essential pkg-config patchelf \
  libwebkit2gtk-4.1-dev libgtk-3-dev libsoup-3.0-dev \
  libjavascriptcoregtk-4.1-dev librsvg2-dev libdbus-1-dev
```

- BlueZ 5.x with `bluetoothd` running and the local adapter powered. The
  native bridge talks to BlueZ over the system D-Bus as the desktop user, so it
  needs neither `sudo` nor an extra group on a stock Ubuntu install. Check with
  `systemctl status bluetooth`, `rfkill list bluetooth` (unblock with
  `rfkill unblock bluetooth` when it is soft-blocked) and `bluetoothctl show`
  (`Powered: yes`). The instrument advertises as `DRIFT`; connect from the
  application rather than pairing it in the system settings. Only one
  application instance should hold the link at a time.

Build both packages from the repository root:

```bash
npm ci
npm run tauri:build:linux
```

`tauri:build:linux` rebuilds `web/dist` and passes
`--bundles appimage,deb` to the Tauri CLI, which overrides the Windows target
list only for that command. `npm run tauri:build` still produces the Windows
NSIS and MSI installers from `src-tauri/tauri.conf.json`.

Artifacts are written under `src-tauri/target/release/bundle/`:

```text
bundle/appimage/DRIFT Controller_0.1.2_amd64.AppImage
bundle/deb/DRIFT Controller_0.1.2_amd64.deb
```

Run the AppImage without installing it:

```bash
chmod +x "src-tauri/target/release/bundle/appimage/DRIFT Controller_0.1.2_amd64.AppImage"
"src-tauri/target/release/bundle/appimage/DRIFT Controller_0.1.2_amd64.AppImage"
```

The AppImage mounts itself with FUSE. Ubuntu 24.04 no longer installs the
FUSE 2 runtime by default; install `libfuse2t64`, or run the AppImage with
`--appimage-extract-and-run`, which unpacks it to a temporary directory first.

Install, launch and remove the deb:

```bash
sudo apt install "./src-tauri/target/release/bundle/deb/DRIFT Controller_0.1.2_amd64.deb"
# or: sudo dpkg -i "DRIFT Controller_0.1.2_amd64.deb"
sudo apt remove drift-controller
```

Installing registers **DRIFT Controller** in the application menu. The deb
declares the WebKitGTK 4.1 runtime libraries as dependencies, and removing it
uninstalls the binary, desktop entry and icons. The deb installs `LICENSE`,
`NOTICE` and `THIRD_PARTY_NOTICES.md` under
`/usr/share/doc/drift-controller/`. Tauri's deb bundler does not consume
`bundle.licenseFile` itself, so those files are added through
`bundle.linux.deb.files`; the Windows NSIS installer uses `bundle.licenseFile`
directly. Neither package is signed.

The Linux build embeds the same single-file surface, the same protocol core and
the same `btleplug` crate as the Windows build; on Linux `btleplug` uses its
BlueZ backend. Bluetooth is the only control transport in the desktop
application: Serial is not exposed and the surface makes no outbound network
requests.

### Android application

The same single-file surface ships as an Android APK. The application
identifier is fixed at `dev.drift.controller`, the minimum version is
**Android 8.0 (API 26)**, and the target/compile SDK is **36**. The Android
project source lives in `src-tauri/gen/android` and is committed so a checkout
builds without regenerating it. Only real build output (`.gradle`, `build/`,
`local.properties`, generated Tauri wiring) and signing credentials are
ignored.

Bluetooth is the only control transport in the Android application. Serial is
not offered. There is no foreground service, no background process and no
audio playback in the application; audio always stays on the instrument.

**Install from an APK.** Copy the APK to the phone or tablet, open it, and
allow installation from **unknown sources** for the file manager or browser
that opens it.
Android 8.0 or newer and Bluetooth Low Energy are required
(`android.hardware.bluetooth_le` is a required feature). Because
`dev.drift.controller` does not change between builds, a newer APK installs
over the previous one and keeps its data instead of creating a second
application. Uninstalling removes the application and leaves no service or
background process behind.

**Permissions.** Android 12 and newer ask for **Nearby devices**
(`BLUETOOTH_SCAN` and `BLUETOOTH_CONNECT`). Android 8 through 11 ask for
location, and location is used only for Bluetooth scanning; the legacy
`BLUETOOTH` and `BLUETOOTH_ADMIN` permissions are declared only up to API 30.
The application shows a short rationale before the system dialog. A denial
leaves a persistent English message in the connection area, and a permanent
denial shows **Open app settings**, which opens
Settings > Apps > DRIFT Controller > Permissions. The in-repo Kotlin plugin
`BlePermissionsPlugin` supplies the runtime state and request; the JavaScript
commands are:

```text
android_ble_permission_status
android_ble_request_permissions
android_ble_open_settings
```

**Native Bluetooth link.** Android uses the same `btleplug` bridge as the
desktop builds, through its `droidplug` GATT backend. The Rust manager
initialises the JNI layer lazily, immediately before the first scan or connect,
and retries if the Android runtime has not published its context yet
(`src-tauri/src/ble/init.rs`). The btleplug Android Java classes are vendored
under `src-tauri/gen/android/app/src/main/java/com/nonpolynomial` and are kept
intact by the ProGuard rules in release builds. **Connect Bluetooth** scans for
the DRIFT service, shows the instrument picker when more than one is found, and
carries protocol frames in both directions. Inbound notifications are raw
`ArrayBuffer`s. Windows and Linux also send outbound frames as raw
`Uint8Array` bodies. Android's webview IPC cannot carry a raw request body, so
that adapter sends one base64 `frame` field instead; Rust decodes it to the
same bytes. No JSON byte array is used on any platform, and no protocol byte,
sequence number, CRC or chunk size differs.

**Background and link loss.** When the webview becomes visible again after
being hidden, the application requests one fresh State and refreshes the lane
and Scene information the current workspace uses. It does not reconnect on its
own, does not change the workspace or selected lane, and never sends Stop.
Polling is stopped while hidden. A dropped link produces one disconnected
status and disabled controls; **Reconnect** uses the remembered instrument
without a picker. Manual disconnect also never sends Stop, so audio on the
instrument is unaffected.

**Build prerequisites.** The build is reproducible from this repository with:

- Node 22 or newer (this checkout was verified with Node 24.22.1).
- Rust stable with the Android targets:

  ```powershell
  rustup target add aarch64-linux-android armv7-linux-androideabi `
    i686-linux-android x86_64-linux-android
  ```

- JDK 17 (`JAVA_HOME` pointing at it).
- Android SDK command-line tools, platform `android-36`, build-tools `36.0.0`
  and platform-tools.
- Android NDK **27.3.13750724** (r27d), matching Tauri's NDK 27 requirement.
  The verified build used exactly that revision.
- `ANDROID_HOME` (or `ANDROID_SDK_ROOT`) pointing at the SDK, `NDK_HOME`
  pointing at `.../ndk/27.3.13750724`, and `%ANDROID_HOME%\cmdline-tools\latest\bin`,
  `%ANDROID_HOME%\platform-tools` and `%JAVA_HOME%\bin` on `PATH`.

```powershell
npm ci
npm run tauri:build:android:debug  # debug-signed APK for local verification
npm run tauri:build:android        # release APK; signing is configured below
```

Both commands rebuild `web/dist` first. The APK is written under
`src-tauri/gen/android/app/build/outputs/apk/`. `npm run tauri:build:android`
passes `--apk` to `tauri android build`; use `--aab` only if an app bundle is
needed for a store, which is not part of this release.

**Emulator prerequisites.** Use an x86_64 image with API 36 and hardware
acceleration. On Windows, enable **Windows Hypervisor Platform** (WHPX) or
Intel HAXM, then create or start an AVD:

```powershell
& "$env:ANDROID_HOME\emulator\emulator.exe" -avd Medium_Phone_API_36.1
adb install -r "src-tauri\gen\android\app\build\outputs\apk\universal\debug\app-universal-debug.apk"
adb shell am start -n dev.drift.controller/.MainActivity
```

Installing the same APK a second time with `adb install -r` must update the
existing application rather than create another one.

**Android release signing.** The production key is generated once, backed up
offline and never committed. Generate it interactively (the tool prompts for
the passwords; no password belongs in this repository):

```powershell
keytool -genkeypair -v -keystore drift-release.jks -alias drift `
  -keyalg RSA -keysize 4096 -validity 10000
```

For a local release, copy `src-tauri/gen/android/keystore.properties.example`
to `src-tauri/gen/android/keystore.properties` and fill in `storeFile`,
`storePassword`, `keyAlias` and `keyPassword`. The file is ignored by git.
For CI, use environment variables instead; they take precedence over the
properties file:

| CI secret | Environment variable | Meaning |
|---|---|---|
| `DRIFT_ANDROID_KEYSTORE_BASE64` | `DRIFT_ANDROID_KEYSTORE_PATH` | Decode the secret to a file in the runner workspace and point this variable at it. |
| `DRIFT_ANDROID_KEYSTORE_PASSWORD` | `DRIFT_ANDROID_KEYSTORE_PASSWORD` | Keystore password. |
| `DRIFT_ANDROID_KEY_ALIAS` | `DRIFT_ANDROID_KEY_ALIAS` | Key alias, for example `drift`. |
| `DRIFT_ANDROID_KEY_PASSWORD` | `DRIFT_ANDROID_KEY_PASSWORD` | Key password. |

```bash
echo "$DRIFT_ANDROID_KEYSTORE_BASE64" | base64 -d > "$RUNNER_TEMP/drift-release.jks"
export DRIFT_ANDROID_KEYSTORE_PATH="$RUNNER_TEMP/drift-release.jks"
export DRIFT_ANDROID_KEYSTORE_PASSWORD="$DRIFT_ANDROID_KEYSTORE_PASSWORD"
export DRIFT_ANDROID_KEY_ALIAS="$DRIFT_ANDROID_KEY_ALIAS"
export DRIFT_ANDROID_KEY_PASSWORD="$DRIFT_ANDROID_KEY_PASSWORD"
npm run tauri:build:android
```

Without those inputs the generated release build stays unsigned and is **not**
distributable. Supplying the real keystore and running the signed release
build remains a human/CI step, not something this repository can do for you.
Losing the key means losing the ability to update installed applications.

### Workspaces

- **Perform** holds the six performance macros as large knobs — Density,
  Motion, Tension, Space, Dirt and Chaos, each with a marked neutral centre —
  a Perform mode toggle that bypasses preset macros to neutral 50% until enabled,
  a compact Generative summary
  with an explicit Regenerate action plus an advanced seed/lock/bounds editor,
  the Harmonic note keyboard, Velocity, Glide and Pitch Bend, the Poly/Mono/
  Drone selector, All Notes Off, and a Scene audition shortcut that selects
  without loading and reports the last confirmed Scene operation. Variation
  selection stays in the persistent transport bar.
- **Sequencer** shows one lane at a time. A single lane selector covers both
  Harmonic lanes (0 and 7), both Texture lanes (1 and 2) and the four
  Percussion lanes (3-6); beside it are the common lane controls (enable,
  length, division, direction, position and clear), one Step Grid shown in
  16-step pages for longer patterns, one engine-specific Step Inspector —
  Harmonic four-note chords with octave, velocity and audition; Texture
  gate/burst/filter/S&H flags with their values; Percussion gate/accent,
  velocity and the four offsets — and the selected lane's Rhythm editor with
  probability, velocity variation, ratchets, swing, microtiming, seed and
  Euclidean controls. The selected step is remembered per lane, and Clear
  Lane is deliberately separated from routine editing.
- **Sound** separates Harmonic, Texture and Percussion editing. Harmonic
  follows voice/field, oscillators, amp, filter, character/drift and output
  groups. Texture groups source colour, filter/routing, dust, slow AM and
  output. Percussion selects one of four voices for detailed editing with
  model, tune, decay, tone, dirt, inharmonicity, level, pan and FX send,
  Audition for the selected voice, and a compact note/choke overview.
- **FX & Mod** presents the shared stereo Delay and the Reverb as focused
  processor panels, fader-based Harmonic, Texture and Percussion sends and wet
  mixes, separate movement groups, a compact eight-route modulation matrix,
  collapsible LFO, Random Walk, S&H and MIDI CC source groups, and read-only
  live modulation values.
- **Scenes** separates the 114 read-only Factory scenes (grouped Original 0..3,
  Ambient / Drone 4..23, IDM 24..43, Dub 44..53, Techno 54..73, DnB 74..93 and
  Psy-Trance 94..113, with search and a Copy to slot action that names its
  destination), the eight persistent user slots
  with occupied state and Save/Load, the volatile Scene Save/Recall, the JSON
  Download/Import archive, and the persistent Resume-on-power-on setting.
- **Diagnostics** is the on-demand health and maintenance workspace rather than
  a permanent sidebar: health, CPU/render timing, fault, audio and memory
  summaries come first, the complete diagnostic values sit under an Advanced
  disclosure, and the maintenance controls — Diagnostic Tone, Refresh State
  and the severity-aware log — live here rather than in Perform.

Every capability of the previous single-page layout remains reachable; no
control was removed. The former Perform-panel maintenance controls now live in
Diagnostics, and Master Volume has exactly one editor, in the persistent
transport bar.

### Knob and fader operation

Continuous performance, sound-design, modulation and per-step parameters use
reusable knob and fader controls. Discrete identifiers and counts remain number
fields, steppers, selects, segmented controls or toggles. Knobs and faders
share one interaction model:

- Drag vertically to change a value. Hold Shift while dragging for fine
  adjustment. An engaged drag captures the pointer, so touch and pen drags
  adjust the control instead of scrolling the page.
- Keyboard operation never requires a pointer: arrow keys change by one step,
  Shift plus an arrow is a fine step, and Page Up/Page Down and Home/End reach
  larger jumps and the range ends.
- Click the formatted value to type an exact number. Enter commits, Escape
  cancels, and the entry is validated against the parameter's real range and
  step before any command is sent, so custom controls cannot send invalid
  values.
- Double-click a knob or fader to reset it to its declared default or neutral
  value. The reset value is defined per parameter — macro neutral is the marked
  centre — not guessed from the dial geometry.
- Mouse wheel changes a value only while that control is focused or actively
  engaged; ordinary page scrolling is never hijacked.
- Disabled controls reject pointer, wheel, keyboard and exact-entry input and
  expose the same disabled state visually and programmatically.
- Live STATE updates never overwrite a control you are dragging, focusing or
  typing into.

Knob position never hides the setting: every control shows its formatted value
with units such as percent, milliseconds, hertz, semitones and cents, and
preserves the existing linear, logarithmic and envelope mappings, so the
redesign changes presentation rather than sound. Bipolar controls show a centre
mark and signed values, and macro non-neutral states are visible at a glance.

Bluetooth devices are advertised as `DRIFT`. Connecting, disconnecting or
reconnecting the page never sends Stop, and the firmware never stops audio because
a control link changed. Each BLE connect/disconnect resets the BLE-MIDI parser and
discards stale HELLO state; a lost link aborts any partial Scene transfer. Note
pads trigger on pointer down and release on pointer up in Poly and Mono. In Drone
mode the pads latch; pressing a sounding pad again unlatches it, All notes off
clears the drone, and Panic additionally fades voices and both FX tails.

The browser polls Serial diagnostics at 4 Hz. Bluetooth diagnostics use
notifications limited to 5 Hz; state payloads above the negotiated MTU are sent in
chunks and reassembled by the browser.

### Control protocol

Firmware 0.26.0 uses protocol version 23. STATE remains schema 19 and Scene
snapshots remain schema 1.1. The maximum payload is 1024 bytes. Frames use
little-endian fields:

```text
A5 5A | version u8 | opcode u8 | seq u8 | payload_len u16 | payload | crc8
```

CRC-8 uses polynomial `0x07` and covers the version through the payload. Stable
opcodes:

| Opcode | Direction | Meaning |
|---|---|---|
| `0x01` | client to device | HELLO |
| `0x02` | client to device | GET_STATE |
| `0x10` | client to device | SET_TRANSPORT, payload `0` Stop or `1` Play |
| `0x11` | client to device | SET_PARAM, `u16` parameter id plus `i32` value |
| `0x12` | client to device | NOTE_ON, note and velocity `0..127` |
| `0x13` | client to device | NOTE_OFF, note `0..127` |
| `0x14` | client to device | ALL_NOTES_OFF |
| `0x15` | client to device | PITCH_BEND, `i16` in `-8192..8191` |
| `0x16` | client to device | GET_LANE, lane, start, count |
| `0x17` | client to device | SET_LANE_STEPS, lane, start, count and step bytes |
| `0x18` | client to device | CLEAR_LANE, lane |
| `0x19` | client to device | GET_TEXTURE_LANE, texture lane, start, count |
| `0x1a` | client to device | SET_TEXTURE_STEPS, texture lane, start, count and step bytes |
| `0x1b` | client to device | CLEAR_TEXTURE_LANE, texture lane |
| `0x1c` | client to device | GET_PERCUSSION_LANE, percussion lane, start, count |
| `0x1d` | client to device | SET_PERCUSSION_STEPS, percussion lane, start, count and step bytes |
| `0x1e` | client to device | CLEAR_PERCUSSION_LANE, percussion lane |
| `0x1f` | client to device | PERCUSSION_NOTE_ON, note and velocity `0..127` |
| `0x20` | client to device | SCENE_SAVE, empty payload |
| `0x21` | client to device | SCENE_RECALL, empty payload |
| `0x22` | client to device | GET_SCENE, empty payload; captures the live scene |
| `0x23` | client to device | GET_SCENE_CHUNK, `u16` offset plus `u16` maximum length |
| `0x24` | client to device | SCENE_BEGIN, `u16` total length plus `u32` CRC-32 |
| `0x25` | client to device | SCENE_CHUNK, `u16` offset followed by binary bytes |
| `0x26` | client to device | SCENE_COMMIT, empty payload; validates and applies |
| `0x27` | client to device | SCENE_ABORT, empty payload |
| `0x28` | client to device | SCENE_BASE64_CHUNK, `u16` offset followed by base64 text |
| `0x29` | client to device | SCENE_SLOT_SAVE, `u8` slot `0..7` |
| `0x2a` | client to device | SCENE_SLOT_LOAD, `u8` slot `0..7` |
| `0x2b` | client to device | SCENE_SLOT_INFO, empty payload |
| `0x2c` | client to device | SCENE_FACTORY_LOAD, `u8` factory `0..113` |
| `0x2d` | client to device | SCENE_FACTORY_COPY, `u8` factory `0..113`, `u8` user slot `0..7` |
| `0x2e` | client to device | PANIC, empty payload; releases voices and clears FX tails with 5 ms ramps |
| `0x80` | device to client | HELLO_REPLY |
| `0x81` | device to client | ACK, acked opcode, result and optional `u16` detail |
| `0x82` | device to client | STATE |
| `0x83` | device to client | STATE_CHUNK |
| `0x84` | device to client | LANE_DATA, lane, start, count and step bytes |
| `0x85` | device to client | TEXTURE_LANE_DATA, texture lane, start, count and step bytes |
| `0x86` | device to client | PERCUSSION_LANE_DATA, percussion lane, start, count and step bytes |
| `0x87` | device to client | SCENE_DATA, `u16` total, `u32` CRC-32, `u16` offset and bytes |
| `0x88` | device to client | SCENE_SLOT_DATA, `u8` occupied-slot mask |

Stable parameter ids are `0x0100` tempo BPM, `0x0101` metronome level Q15,
`0x0102` diagnostic tone enable, `0x0200..0x0224` for Harmonic level, pan,
attack, release, oscillator levels, coarse/fine tuning, waveforms, pulse width,
filter cutoff/resonance/mode, filter envelope, drive, wavefold, hard sync, drift,
performance mode (`0x021b`), glide (`0x021c`), oscillator-B ratio (`0x021d`),
dissonance (`0x021e`), root (`0x021f`), scale (`0x0220`), quantize (`0x0221`),
user scale mask (`0x0222`), register low (`0x0223`) and register high (`0x0224`),
`0x0300..0x0303` for lane 0 enabled, length, division and direction, and
`0x0400..0x040f` for Texture level, width, FX send, colour, filter mode, routing,
cutoff, resonance, decorrelation, dust density, dust level, AM depth, AM rate,
gate, burst and burst length, `0x0500..0x053a` for the four Percussion
voices, `0x0600..0x060a` for delay Harmonic send, Texture send, Percussion
send, time in ms, taps, mode, feedback, damping, wet mix, modulation depth in ms
and modulation rate in millihz, `0x0700..0x0703` for variation select,
variation mode, variation switch probability and variation seed,
`0x0800..0x0807` for reverb Harmonic, Texture and Percussion sends, size,
damping, modulation depth in ms, modulation rate in millihz and wet mix,
`0x0900` for Master Volume Q15, `0x0a00..0x0a32` for four LFO rate, shape and
phase settings, `0x0a40..0x0a5f` for two random-walk rates and seeds,
`0x0a60..0x0a7f` for two sample-and-hold seeds, `0x0a80..0x0abf` for four MIDI CC
source numbers, `0x0b00..0x0b73` for eight modulation-slot source,
destination, signed amount and bipolar fields, `0x0c00..0x0c05` for the six
performance macros, `0x0d00`/`0x0d01` for quality profile and Harmonic voice
limit, `0x0e00..0x0e0a` for generative seed, lock mask, policy, phrase length,
density, maximum change, fill chance, note low/high, degree mask and explicit
regenerate, and `0x0f00` for persistent automatic start. Lane parameters use `0x0300 + lane * 0x10 + field`, so the same ids cover
all eight lanes; Texture lanes use slots 1 and 2, Percussion lanes use slots 3
through 6, and the second Harmonic lane uses slot 7. Lane fields are enabled
(`0`), length (`1`), division (`2`), direction (`3`), probability (`4`),
velocity variation (`5`), ratchets (`6`), swing (`7`), signed microtiming
samples (`8`), Euclidean enable (`9`), Euclidean mask low (`10`), Euclidean mask
high (`11`) and seed (`12`). Percussion voice fields are tune (`0`), decay (`1`),
tone (`2`), dirt (`3`), level (`4`), pan (`5`), FX send (`6`), model (`7`), MIDI
note (`8`), choke group (`9`) and inharmonicity (`10`), with the voice base at
`0x0500 + voice * 0x10`. Models are Pulse (`0`), Noise (`1`), Metal (`2`) and
Modal (`3`). Choke groups are Off (`0`), Group 1 (`1`) and Group 2 (`2`).

Harmonic lane step bytes are four notes (`0xff` is an empty slot), velocity and
reserved flags. Texture lane step bytes are flags, velocity, cutoff, resonance,
burst and hold. Percussion lane step bytes are flags, velocity, tune offset,
decay scale, tone offset and dirt offset. A chunk carries at most 16 steps to fit
every supported control link. The 1024-byte schema-19 STATE payload contains transport,
audio clock, render timing, heap, task stack high-water marks, fault counters,
Harmonic voice state, performance mode, active/gate voice counts, capacity,
glide, ratio, dissonance, the harmonic field (root, scale, quantize flag,
register bounds and 12-bit user mask), lane 0 state, Texture parameters and both
Texture lane timing/step state, four 20-byte Percussion voice parameter blocks,
four Percussion lane timing/step state blocks, eight 24-byte lane-rhythm
blocks containing probability, velocity variation, ratchets, swing, signed
microtiming, Euclidean enable and mask, seed, enable, length, division,
direction and current step, a 40-byte delay block containing the three sends,
time, taps, mode, feedback, damping, wet mix, modulation depth/rate, current
sample offset, activity flag and reserved bytes, plus a 24-byte variation block at
offset 552 containing active and requested variation, mode, switch probability,
seed, decision count, switch count and reserved bytes, a 40-byte reverb block at
offset 576 containing the three sends, size, damping, modulation depth/rate, wet
mix, effective feedback, total line samples, activity flag and reserved bytes,
and a 24-byte master block at offset 616 containing volume Q15, last-block peak,
last-block saturated sample count, activity flag and reserved bytes. The modulation
state starts at offset 640: twenty signed source values, four 8-byte LFO records,
two 8-byte random-walk records, two 4-byte sample-and-hold seeds, four CC numbers,
eight 8-byte route records and fourteen signed destination values. Six macro
values and two reserved bytes follow at offset 836; quality profile and active
Harmonic voice limit are at offsets 844 and 845. The 20-byte generative block at
offset 848 carries seed, generation, lock mask, degree mask, policy, phrase length,
density, maximum change, fill, note low/high and reserved bytes. The control
counter block at offset 868 carries `u16` dropped, coalesced and saturated-post
counts for the external control queue. The remaining space is reserved for later
state extensions. Scene snapshots use a separate versioned blob and are not
carried in the 1024-byte STATE payload.

Bluetooth GATT UUIDs:

```text
service  44524946-5403-4a11-8a2b-445249465403
command  44524946-5404-4a11-8a2b-445249465403
state    44524946-5405-4a11-8a2b-445249465403
```

The command characteristic is writable and readable; reading it returns
HELLO_REPLY. The state characteristic is notify-only; request a snapshot with
GET_STATE. Clients must not read the 1024-byte STATE body directly over BLE.

Standard BLE-MIDI input is also exposed on channel 1:

```text
service        03B80E5A-EDE8-4B33-A751-6CE34EC4C700
characteristic 7772E5DB-3868-4112-A1A9-F2669D106BF3
```

The MIDI characteristic accepts write and write-without-response packets with
BLE-MIDI timestamp headers. Channel 1 controls Harmonic. Channel 2 controls
Texture: Note On opens the texture gate with velocity, Note Off closes it, CC7 is
level, CC10 width, CC91 FX send, CC70 colour, CC71 resonance, CC72 dust density,
CC73 dust level, CC74 cutoff, CC75 decorrelation, CC76 AM depth, CC77 AM rate,
CC78 burst length and CC80 triggers a burst. Channel 1 maps sustain (CC64),
resonance (CC71), cutoff (CC74) and All Notes Off (CC123). Channel 10 maps Note On
to the Percussion note map (default 36 Pulse, 38 Noise, 42 Metal and 45 Modal),
ignores Note Off because the voices are one-shot, and maps All Notes Off to a
click-free 5 ms release. All Sound Off (CC120) is global on any channel: it
releases every layer and clears delay/reverb tails with click-free 5 ms ramps.
Global performance CCs are CC20 Density, CC21 Motion, CC22 Tension, CC23 Space,
CC24 Dirt, CC25 Chaos, CC26 Master Volume and CC1 as the Motion alias. Program
Change 0-7 on any channel atomically loads user slot 1-8. Every note number is
editable through the browser and protocol. All messages use the same bounded
control queue as the browser and Serial controls. Harmonic Note On/Off pass
through the harmonic field, so quantization is applied consistently to both
events when enabled. Other channels are ignored.

## Continuous integration

`.github/workflows/ci.yml` runs on every pull request and on pushes to `main`.
It has six jobs:

- **Frontend** installs dependencies with `npm ci`, builds
  `web/dist/index.html`, checks that the artifact is self-contained and runs
  the complete `npm test` suite on Linux and Windows.
- **Licence inventory** installs the Rust toolchain, caches the cargo registry
  and the Rust build output, builds the artifact once and runs
  `npm run check:licenses`. The check regenerates the inventory from
  `package-lock.json` and `cargo metadata --locked` and fails if
  `THIRD_PARTY_NOTICES.md` or the required component lists have drifted.
- **Rust shell** installs the Tauri system libraries on Ubuntu, then checks
  formatting, compilation and clippy with warnings denied for `src-tauri` on
  Linux and Windows.
- **Linux bundles** builds the AppImage and deb on Ubuntu 24.04 with
  `npm run tauri:build:linux` and uploads both packages.
- **Host DSP tests** configures `tests/host` with CMake and Ninja and runs all
  25 C tests with `ctest`, using the same DSP sources as the firmware.
- **Firmware** compiles both `esp32s3` and `esp32c3` in the pinned
  `espressif/idf:v6.1` container with PlatformIO 6.2.0, using the same command
  as the release workflow.

The gate needs no Bluetooth adapter, no instrument and no signing secrets; the
shell is compiled unsigned. The same commands run locally from the repository
root after `npm install`. Build the artifact first, because the shell embeds
it, and on Windows run the Rust checks from a Developer PowerShell so the MSVC
linker is available:

```powershell
npm run build
npm test
npm run check:artifact
npm run check:licenses
npm run check:rust:fmt
npm run check:rust:check
npm run check:rust:clippy
cmake -S tests/host -B build-host -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-host
ctest --test-dir build-host --output-on-failure
```

The licence inventory reads the local cargo registry and the lockfile. On a
warm machine it works offline. A clean container must resolve the lockfile once
with network access (`cargo fetch --locked --manifest-path src-tauri/Cargo.toml`);
the CI job installs Rust and warms the cargo cache before running the check.
Regenerate the committed inventory with `npm run licenses` after an intentional
dependency change.

## Release engineering

`.github/workflows/release.yml` builds and publishes a release from a tag. The
tag is the only release input; there is no manual artifact list and no binary in
version control.

### Release tags

| Tag | Meaning |
|---|---|
| `v<firmware>` | Paired release: build the application, the browser artifact and the firmware image. |
| `v<firmware>-app.<application>` | Application-only release: build the application and browser artifact; firmware is unchanged and is not rebuilt or attached. |

Both parts are semantic versions. The rules are:

- the tag starts with `v`, then `MAJOR.MINOR.PATCH`;
- an optional pre-release suffix is `-id` or several dot-separated `[0-9A-Za-z-]`
  identifiers, for example `v0.26.0-rc.1`;
- build metadata (`+...`) is not accepted in a tag;
- the application-only marker is the final `-app.` followed by a full semantic
  version, for example `v0.26.0-app.0.1.2` or
  `v0.26.0-rc.1-app.0.2.0`;
- a firmware pre-release must not itself begin with `app.`, because that would
  be ambiguous with the application-only marker;
- the firmware part must equal `firmware/CMakeLists.txt` `PROJECT_VER`, and the
  application part (or, on a paired tag, the tree's application version) must
  equal `web/src/app/version.js`. A tag that does not match the checked-out tree
  fails in the `prepare` job before anything is built.

The parser used by the workflow, the assembly script and the tests is
`tools/release/version.mjs`.

### Version sources

| Version | Source of truth | Validated copy |
|---|---|---|
| Application | `web/src/app/version.js` `APP_VERSION` | `package.json` and `src-tauri/tauri.conf.json` must match; the build fails otherwise. |
| Firmware | `firmware/CMakeLists.txt` `PROJECT_VER` | `DRIFT_FW_VERSION_*` in `drift_protocol.h` is the value compiled into HELLO; it must match the core `MAJOR.MINOR.PATCH` (the header has no pre-release field). |
| Control protocol | `firmware/src/control/drift_protocol.h` `DRIFT_PROTOCOL_VERSION` | `web/src/core/protocol.js` `VERSION` must match. |
| STATE schema | `firmware/src/control/drift_protocol.h` `DRIFT_STATE_SCHEMA` | Reported from the firmware source. |
| Scene schema | `firmware/src/audio/scene.h` `SCENE_SCHEMA_MAJOR/MINOR` | `web/src/core/scene.js` must match. |
| Android version | Generated by the Tauri CLI from the application version into `tauri.properties` | `versionCode` is checked against Tauri's `major*1000000 + minor*1000 + patch` value. |

The release notes print all of these values and state that the application and
firmware agree on protocol and Scene schema, or refuse to assemble a release if
they do not.

### What the workflow builds

The `prepare` job resolves the tag. Then:

- **browser** builds `web/dist/index.html`, runs `npm test`, creates
  `DRIFT-Controller-<app>-browser-any.zip` and the Pages site, and uploads both;
- **windows** builds the NSIS installer and MSI;
- **linux** builds the AppImage and deb;
- **android** requires the four `DRIFT_ANDROID_*` secrets, decodes the keystore
  into `DRIFT_ANDROID_KEYSTORE_PATH`, refuses to continue when any is missing,
  and builds the signed universal APK;
- **firmware** runs only for a paired tag, inside the official
  `espressif/idf:v6.1` container. `platformio.ini` pins
  `platformio/framework-espidf@4.60100.0`, which is ESP-IDF 6.1.0; Docker Hub
  has no `v6.1.0` tag, so the 6.1 release-line image is used and PlatformIO
  installs the exact 6.1.0 framework inside it;
- **release** runs only if every required build succeeded and firmware either
  succeeded or was deliberately skipped. It assembles the directory, writes
  `release-notes.md`, `manifest.json` and `SHA256SUMS`, and creates the GitHub
  release with those files and the binaries;
- **pages** deploys the browser site uploaded by the browser job.

Artifact names are:

```text
DRIFT-Controller-<app>-windows-x64-setup.exe
DRIFT-Controller-<app>-windows-x64.msi
DRIFT-Controller-<app>-linux-x86_64.AppImage
DRIFT-Controller-<app>-linux-x86_64.deb
DRIFT-Controller-<app>-android-universal.apk
DRIFT-Controller-<app>-browser-any.zip
DRIFT-firmware-<firmware>-esp32s3.bin
DRIFT-firmware-<firmware>-esp32s3-full.bin
```

The firmware name is stable for a firmware version and does not change when
only the application version changes.

### Reproducing a release locally

Build on each platform with the normal commands, collect the outputs into one
directory, then assemble. This is exactly what the workflow does; it does not
need GitHub.

```powershell
# Windows, from a Developer PowerShell
npm ci
npm run build
npm run check:artifact
npm test
npm run tauri:build
npm run release:collect -- --tag v0.26.0 --kind windows --out artifacts/windows
```

```bash
# Linux, on Ubuntu 24.04 with the Tauri packages from the section above
npm ci
npm run tauri:build:linux
npm run release:collect -- --tag v0.26.0 --kind linux --out artifacts/linux
```

```powershell
# Android, with the release keystore and the DRIFT_ANDROID_* variables set
npm run tauri:build:android
npm run release:collect -- --tag v0.26.0 --kind android --out artifacts/android
```

```powershell
# Firmware, from the repository root
python -m platformio run -d firmware -e esp32s3
npm run release:collect -- --tag v0.26.0 --kind firmware --out artifacts/firmware
```

```powershell
# Browser archive and Pages site
npm run release:collect -- --tag v0.26.0 --kind browser --out artifacts/browser
```

Move the `artifacts` tree to one machine and assemble. `--dry-run` lists what
would be included and writes nothing; `--from-existing` states that the binaries
already exist and must not be rebuilt. `--app-only` rejects a paired tag, so an
application-only release cannot accidentally attach firmware.

```powershell
npm run release:assemble -- --tag v0.26.0 --from-existing --artifacts-dir artifacts --out release/v0.26.0
npm run release:assemble -- --tag v0.26.0 --from-existing --app-only --artifacts-dir artifacts --out release/v0.26.0
```

The assembly script copies the files under their canonical names, merges
`bootloader.bin`, `partitions.bin` and `firmware.bin` from the PlatformIO output
into the full image, and writes `release-notes.md`, `manifest.json` and
`SHA256SUMS`. The full image includes the NVS range as `0xFF` and therefore
clears user Scene slots on a first flash; the application image at offset
`0x90000` updates without touching them. The README "Build and flash" commands
remain the normal development path.

`release/` and `dist-release/` are ignored by git. Binaries exist only in the
assembled directory and as release assets.

### GitHub Pages

The browser build is published at the project Pages site and attached to the
release as a zip archive. Pages is used because Web Bluetooth and Web Serial are
only exposed in a secure context: `https://<owner>.github.io/<repo>/` qualifies,
while opening `web/dist/index.html` from `file://` does not. The site is exactly
the self-contained `index.html` plus `release.json` (and an empty `.nojekyll`
marker), which names the application,
firmware, protocol, STATE and Scene-schema versions. There are no external CDN
references; the page makes no outbound network requests of its own.

A maintainer must enable **Settings > Pages > Build and deployment > GitHub
Actions** once, and allow tag deployments in the `github-pages` environment
(**Settings > Environments > github-pages > Deployment branches and tags**).
Those are repository settings, not workflow inputs. The four Android signing
secrets are the only secrets the release workflow uses.

## Host verification

The host harness compiles the same tone generator, Harmonic voice and performer,
harmonic field, sequencer, Texture and Percussion engines, stereo delay, FDN reverb, master stage, resonant filter, event queue, beat
clock, transport, metronome, audio clock, scene snapshot, BLE-MIDI parser and
control protocol used by the firmware.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tests/host/run.ps1
npm install
node --test tests/web/*.test.mjs
```

The current host/browser suite covers:

- shared audio constants, including the 384-frame / 768-interleaved-stereo-sample
  block configuration, and bounded deterministic stereo rendering;
- left/right separation and transport/level ramps;
- event ordering and intra-block sample offsets;
- control-queue coalescing, Note Off/panic retention, saturation accounting and
  strict capacity bounds;
- exact beat timestamps at 120 BPM over 60 seconds;
- 10,000 fractional-tempo beats at 130 BPM with zero accumulated drift;
- tempo changes and cancellation on Stop;
- metronome click bounds and natural decay;
- Harmonic oscillator tuning, semitone and exact-ratio intervals, fine detune,
  dissonance bounds and extreme-pitch safety;
- all supported scale masks, root rotation, optional quantization, tie-breaking,
  register bounds, user-scale normalization and allowed-note enumeration;
- band-limited saw/square alias rejection;
- filter LP/BP/HP spectral response, extreme stability and high-Q ringing;
- long attack/release behavior, filter envelope, click-free transitions and note stacking;
- Poly chords, Mono last-note priority and glide, Drone latching, sustain,
  quiet/old voice stealing, short allocation fades and release completion;
- stereo pan, bounded output and low DC;
- BLE-MIDI note, running-status, pitch-bend, sustain, CC71/CC74, CC123 and CC120
  parsing;
- panic fades a Harmonic voice to silence and clears delay/reverb buffers without
  residual DC or feedback;
- every sequencer lane length, forward/reverse/ping-pong order, direction changes,
  chord allocation, field-quantized chord deduplication and rest release;
- Euclidean mask density and rotation, probability bounds, bounded velocity
  variation, seeded repeatability, ratchet sample offsets, swing, signed
  microtiming and eight independently divided/directed lanes;
- 10,000 non-integer 1/16T steps at 137 BPM with bounded rounding error;
- 5,000 1/16T ratchet steps with signed microtiming and stable sample offsets;
- eight 300 BPM 1/32 lanes at eight ratchets with no queue drops or timing collapse;
- sample-offset sequencer ticks, live pattern replacement and disable/enable;
- Texture white/pink/brown noise bounds and DC behaviour, stereo decorrelation,
  gate/burst release, lane-step gate/filter/S&H effects and common lane timing;
- all four percussion models, per-model tuning, modal inharmonicity, velocity
  level/brightness response, choke groups, click-free dense retriggering, note
  mapping, one-shot release and output bounds;
- delay storage budget, single-tap timing, ping-pong and multi-tap stereo
  routing, feedback filtering, modulated time continuity, independent layer
  sends and extreme-feedback decay bounds;
- reverb 24,576-byte storage budget, decaying stereo impulse tail, damping
  brightness/energy change, modulation continuity, extreme-feedback and DC
  bounds, DC decay, silence/idle output and parameter clamps;
- master ceiling under extreme sums, monotonic compression, volume scaling,
  volume-zero behaviour, smoothed volume changes, saturation counting and state
  reporting;
- complete A/B/C/D variation copies, manual and seeded probabilistic bar-boundary
  switching, queued-event cleanup, independent edits and bounded repeatable choices;
- deterministic non-destructive generative overlays, global/per-lane locks,
  note-range/degree bounds, maximum per-phrase change, phrase fills, independent
  domain streams and seed/policy Scene round trips;
- modulation destinations, bipolar/unipolar mapping, smoothing, independent
  source seeds, invalid/nested routes and LFO configuration;
- macro curves, base-parameter preservation, 384-frame/remainder-preserving
  smoothing, deterministic Chaos and extreme settings, plus MIDI CC20-26 and CC1
  target mapping; a regression proves
  `process(256)` equals two successive `process(128)` control-processing calls;
- complete Scene binary round trips, stable sections, missing/unknown field
  handling, corrupted length/CRC/schema rejection, invalid-range rejection,
  atomic failed recall and full engine/pattern application;
- Scene transfer assembly: chunked binary and base64 transfers, in-order offset
  enforcement, incomplete/reordered/corrupted/version-mismatch rejection with
  the destination scene left untouched, abort/restart, BLE-link loss and stale
  transfer timeout recovery;
- browser JSON codec round trips against firmware-generated fixtures, schema and
  range diagnostics, chunk retry while the device captures the scene, corrupted
  download rejection, binary and base64 upload, and interrupted-upload recovery;
- NVS container round trips for all eight user slots and autosave, simulated
  restart recovery, latest-debounced-edit persistence, corrupt/truncated/
  wrong-slot/version rejection, failed-write preservation and slot isolation;
- all 114 factory scenes validate, have unique names/slugs and musical
  fingerprints, contain reachable enabled-lane events, build deterministically
  and round-trip through user-slot containers; rebuilding after a copy proves
  every factory source stays unchanged;
- browser factory grouping covers Original 0..3, Ambient / Drone 4..23,
  IDM 24..43, Dub 44..53, Techno 54..73, DnB 74..93 and Psy-Trance 94..113;
- texture and percussion protocol step chunks, lane settings, delay, reverb,
  master, modulation, macro, quality, generative and autostart parameter ranges,
  control counters and schema-19 state encoding;
- protocol framing, CRC rejection, resynchronization and stable command ids;
- lane chunk encoding, transport, Harmonic parameter and diagnostics state encoding;
- chunked state reassembly, fault formatting and reconnect without Stop.

Firmware 0.26.0 / protocol 23 passes 25/25 host tests and 258/258 browser/app
tests with the 114-scene catalog. Protocol and browser factory tests accept ID
113 and reject ID 114 for both load and copy.

The browser tests use a mock control transport and load the built artifact
`web/dist/index.html` in happy-dom, with a mocked Web Bluetooth transport for the
full-page suite. happy-dom and esbuild are test-and-build-only development
dependencies; the served application remains a single dependency-free HTML
document.

Render deterministic WAV files for listening:

```powershell
.\build-host\drift_tone_render.exe build-host\drift-tone.wav 2 25
.\build-host\drift_drone_render.exe build-host\drift-drone.wav 8 45 2500 4000
.\build-host\drift_texture_render.exe build-host\drift-texture.wav 8 1
.\build-host\drift_percussion_render.exe build-host\drift-percussion.wav 8
.\build-host\drift_scene_render.exe tests\web\fixtures\scene-default.bin tests\web\fixtures\scene-a.bin
.\build-host\drift_factory_render.exe build-host\factory-wavs 30
```

The tone renderer arguments are output file, duration in seconds and level in
percent. The drone renderer arguments are output file, duration, MIDI note, attack
milliseconds and release milliseconds. The texture renderer arguments are output
file, duration and colour (`0` white, `1` pink, `2` brown). The percussion
renderer arguments are output file and duration and render Pulse, Noise, Metal and
Modal voices across four lanes. The host suite includes deterministic renderer
checks. `drift_factory_render` writes one
30-second WAV per read-only factory Scene through the same Harmonic, Texture,
Percussion, modulation, Delay, Reverb and Master engines, including Texture and
Percussion ratchets; see `RELEASE.md` for current objective measurements and
open hardware/listening gates.

The current host checks prove the shared audio, timing, protocol and
browser-control paths. Historical connected ESP32-S3 checks passed repeated BLE
reconnect while playing, interrupted Scene transfer followed by a clean restart,
CC123/CC120 release, a 255-event control-queue stress burst and a
zero-underrun/deadline health check. The original 30-minute BLE/UI soak on
Falling Orbits used:

```powershell
python tools/release/soak_ble.py --minutes 30 --factory 3
```

It reported zero underruns, zero post-warm-up I2S overflows and a stable heap.
Those connected-hardware and soak results remain historical 128-frame-block
evidence for the original four-scene baseline. Historical S3 serial screening
covers the original 54 and Techno groups. The new DnB/Psy-Trance groups now also
pass short S3 serial screening: all 40 loaded, final/clean CPU measurements were
59.0-81.6%, and underruns and I2S overflows were zero. The final 114-scene WAV
gate passes: the full post-optimization render contains 114 unique payloads and
114 byte-identical repeat pairs, all files are non-silent and clip-free, and the
changed Amen Signal and Sonic Mandala renders have zero clipped samples. Both
embedded builds pass, and the Windows NSIS/MSI packages and Android universal
debug APK were rebuilt successfully with the 114-scene catalog. A long
current-catalog BLE/MIDI soak remains open.
`RELEASE.md` contains the recorded CPU/WAV evidence and preserves historical
128-frame results separately. Physical PCM5102A listening, Bluetooth radio-range
review and subjective listening remain open.

## Known limitations

- The Windows installers are intentionally **unsigned**. SmartScreen shows a
  warning until the binary earns reputation; verify the release checksums
  rather than assuming the warning is a defect. No code-signing certificate is
  part of this project.
- The desktop and Android applications control the instrument over **Bluetooth
  Low Energy only**. Serial remains available in the browser build but is not
  exposed by the application.
- There are **no automatic updates**. Download a newer release and install it
  over the previous version; Android keeps the update path because the
  application identifier is fixed, provided the APK is signed with the same
  key.
- There are **no macOS or iOS builds**. Supported application platforms are
  Windows, Linux and Android.
- Android is distributed as an **APK from the project releases**, not through
  Google Play.
- The application contains no telemetry, analytics, crash reporting or
  outbound network client.
