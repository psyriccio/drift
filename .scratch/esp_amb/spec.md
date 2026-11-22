# DRIFT — autonomous ambient/noise/drone/IDM/Dub/Techno/DnB/Psy-Trance instrument

Status: in-progress - tickets 01-24 complete; ticket 25 release-candidate verification in progress

## Implementation Progress

Last updated: 2026-11-22. Firmware `0.26.0`, control protocol `23`, state schema `19` (1024 bytes), Scene schema `1.1`. Factory catalog: 114 scenes in seven groups. The 20-scene Techno group occupies IDs 54-73, DnB occupies 74-93 and Psy-Trance occupies 94-113. Host tests pass 25/25 and browser/app tests pass 256/256 after the final Mono Harmonic recipe changes; protocol load/copy tests accept 113 and reject 114. Both embedded builds and the final 114-scene objective WAV gate pass. Short S3 serial screening passes for all 40 new scenes at 59.0–81.6% CPU in final/clean measurements, with zero underruns and I2S overflows; Crystal Trance (ID 106) is highest at 81.6%. Long BLE/MIDI soak, physical listening and subjective stereo review remain open.

| Ticket | Status | Evidence |
|---|---|---|
| 01 Stereo audio foundation | Done | Pinned ESP-IDF 6.1.0 build/flash, deterministic stereo tone, Serial control, telemetry, offline WAV |
| 02 Sample-accurate transport | Done | Rational beat clock, 256-event scheduler, metronome; hardware 120→240 BPM, zero underruns |
| 03 Browser control and diagnostics | Done | `web/index.html`, binary protocol v4, BLE GATT, Web Serial, rate-limited state, mock tests |
| 04 First playable Harmonic drone | Done | Two-oscillator voice, 1 ms–20 s envelopes, pan, last-note stack, BLE-MIDI ch 1 |
| 05 Harmonic timbre and resonant filtering | Done | PolyBLEP saw/square, TPT LP/BP/HP filter, filter ADSR, drift, sync/fold/drive, CC71/CC74 |
| 06 Poly, Mono and Drone performance modes | Done | Two-voice allocation, last-note glide, drone latch, sustain, quiet/old stealing, 8 ms fades, browser mode/glide; worst 2-voice 45.9% CPU |
| 07 Harmonic field: scales, ratios and dissonance | Done | Root/scale/user mask, optional quantization, register bounds, exact ratios, dissonance, browser field editor; 41.6% worst field case |
| 08 First editable Harmonic sequencer lane | Done | 64-step lane, chords, rational divisions, directions, sample-offset scheduler; 17.2% CPU with two-note 1/8 retrigger |
| 09 Stereo Texture engine and sequencer lanes | Done | Two noise colours, dual resonant paths, decorrelation, dust, slow AM, two texture lanes, MIDI ch 2 and browser editor; 25.2% CPU / 1155 us max |
| 10 Pulse and Noise percussion | Done | Pulse/Kick and Noise/Snare voices, note map, two scheduler lanes, MIDI ch 10 and browser editors; 23.2% CPU / 1102 us max |
| 11 Metal and Modal percussion | Done | Four assignable Pulse/Noise/Metal/Modal voices, inharmonicity, two choke groups, four scheduler lanes, MIDI ch 10 and browser editors; 25.7% CPU / 2412 us max |
| 12 IDM rhythm vocabulary | Done | Second Harmonic lane, Euclidean masks, probability, bounded velocity, ratchets, swing, signed microtiming, seeded streams and eight-lane browser rhythm editor; protocol v10, schema 10/512 |
| 13 Four pattern variations | Done | Four independent A/B/C/D banks covering all eight sequencer lanes plus Texture and Percussion step data, bar-aligned manual switching, seeded probabilistic switching, browser selector and independent lane editing; protocol v12, schema 12/576 |
| 14 Layer sends and modulated stereo delay | Done | Independent Harmonic/Texture/Percussion sends, 24,608-byte full-rate delay up to 279 ms, ping-pong/multi-tap stereo repeats, damping/DC/saturation feedback, interpolated time modulation, browser controls; introduced in protocol v11 |
| 15 Half-rate FDN reverb and protected master | Done | Four-line 22.05 kHz FDN using exactly 24,576 bytes, mono send sum to modulated stereo tail, damping/DC/saturation feedback, protected int32 master summation with soft saturation, Master Volume and a 29,203 ceiling, browser controls; protocol v13, schema 13/640 |
| 16 Modulation sources and eight-slot matrix | Done | Four LFOs, two smooth random walks, two triggered sample-and-holds, eight sequencer-value sources and four MIDI CC sources; eight signed bipolar/unipolar routes to fourteen engine/FX destinations, 16-sample control processing, destination smoothing, browser matrix; protocol v14, schema 14/1024 |
| 17 Six-macro Perform page | Done | Density, Motion, Tension, Space, Dirt and Chaos at 0..127 with neutral 64, base-parameter preservation, deterministic Chaos and bounded extreme curves; CC20-25, CC1 Motion alias and CC26 Master Volume; browser macro panel; protocol v15, schema 15/1024 |
| 18 Benchmark and quality profiles | Done | Representative Balanced Space mixed-scene benchmark at 69.5% CPU / 2472 us max with zero underruns; explicit Balanced Space 2 / Wide Harmony 3 profiles, click-free limit reduction, four voices disabled; protocol v16, schema 16/1024 |
| 19 Versioned Scene snapshot | Done | Complete volatile Scene over engine, harmony, four pattern banks, Texture, Percussion, FX, modulation, macros, quality and seed policy; versioned sectioned binary with length and CRC-32, unknown/missing section rules, atomic validated recall and browser Save/Recall; protocol v17, schema 16/1024 |
| 20 Scene transfer and JSON archive | Done | Chunked binary Scene export/import with total length, byte offset and end-to-end CRC-32, base64 chunks over Web Serial, browser lossless binary/JSON codec, schema/range diagnostics, in-order assembly with atomic validated recall, abort and interrupted-transfer safety; protocol v18 |
| 21 Eight NVS scenes, autosave and Program Change | Done | Eight validated user Scene blobs in a 512 KB NVS partition with container magic/version/slot/length/CRC-32, browser slot save/load and occupied-slot mask, MIDI Program Change 0-7 on any channel, 1.5 s debounced working-state autosave outside the audio path, boot-time autosave recall; protocol v18, schema 16/1024 |
| 22 Seeded generative variation and locks | Done | Deterministic non-destructive overlay over the active A/B/C/D bank; global and eight-lane locks; independent domain streams; editable base seed and generation; explicit Randomize Seed, Lock Seed and Regenerate; bounded note range, degree mask, density, fill and per-phrase change; phrase-boundary fills; browser controls and state; seed policy in Scene binary, JSON, autosave and restart; protocol v19, schema 17/1024 |
| 23 Factory scenes and autonomous boot | Done | Delivered the initial four read-only firmware factory scenes (Slow Field, Shortwave Garden, Rust Mechanics, Falling Orbits) with load and direct copy-to-user-slot; the current `0.26.0` catalog expands this to 114 scenes across Original, Ambient/Drone, IDM, Dub, Techno, DnB and Psy-Trance. Persistent autostart restores the autosaved Scene and resumes only a previously playing Scene when enabled; seed policy and locks persist through the same Scene; short-press BOOT button toggles Play/Stop on GPIO0 (S3) or GPIO9 (C3); protocol v20, schema 18/1024 at delivery, current catalog protocol 23/schema 19/Scene 1.1 |
| 24 Control, reconnect and panic hardening | Done | BLE connect/disconnect resets the MIDI parser and aborts partial Scene transfers; transfers also expire after 15 s without progress. A bounded 64-entry control queue coalesces repeated controls, preserves Note On/Off order and never displaces panic/All Notes Off/transport, reporting drops, coalescing and every saturated post. CC123 releases layers; CC120 is a global panic that steals Harmonic voices over 5 ms and fades/clears delay and reverb tails. Protocol v21/schema 19 adds PANIC `0x2e` and control counters at STATE offset 868 |
| 25 DRIFT release candidate | In progress | Current `0.26.0` host 25/25 and browser/app 256/256 pass with all 114 scenes; both embedded builds pass. The final WAV gate passes with 114 non-silent, clip-free unique payloads and 114 byte-identical repeat pairs. Short S3 serial screening passes for new IDs 74-113 at 59.0–81.6% CPU in final/clean measurements, with zero underruns and I2S overflows. Amen Signal and Sonic Mandala required Mono Harmonic optimization and clean 5-second repeats; Urban Frequency also passed a clean 5-second repeat. Windows NSIS/MSI and Android universal debug APK rebuilds pass. Open: current-catalog long BLE/MIDI soak, physical S3/PCM5102A listening, subjective stereo/artifact review, BOOT-button feel, power-cycle autostart and BLE range. C3 is build-only and not a release gate. See `RELEASE.md` |

Recorded working-tree verification after the Techno expansion, before DnB/Psy-Trance: host 25/25 and browser/app 255/255; the primary ESP32-S3 build used 65.8% RAM (215616 / 327680) and 55.1% flash (578161 / 1048576), while the best-effort ESP32-C3 build used 63.5% RAM (208060 / 327680) and 58.2% flash (610278 / 1048576). All 74 factory scenes validated, round-tripped through the user-slot container, and produced non-silent, clipped-sample-free 30 s stereo WAVs; each run contained 74 unique payloads and corresponding repeated files were byte-identical. Archived all-54 S3 serial screening measured 29.3–70.5% CPU with zero deadline deltas, underruns and I2S overflows. Historical Techno screening measured 58.8–80.7% CPU with zero underruns and I2S overflows; Acid Meridian's single 2-second deadline delta disappeared in a clean 5-second repeat. See `RELEASE.md` for the full evidence and gates.

The working tree now adds DnB 74-93 and Psy-Trance 94-113. DnB uses two-step/breakbeat kicks, syncopated sub/reese bass, ghost snares, hats and A/B/C/D variations; Psy-Trance uses four-on-the-floor kicks, offbeat bass steps 2/6/10/14, 16th-note arps, hats and A/B/C/D variations. Final embedded sizes are S3 RAM 215616/327680 (65.8%) and flash 580085/1048576 (55.3%), and C3 RAM 208060/327680 (63.5%) and flash 612566/1048576 (58.4%). Windows NSIS/MSI and Android universal debug APK artifacts rebuilt successfully with the 114-scene catalog. The final full WAV render has 114 unique payloads and 114 byte-identical pairs; Amen Signal measures peak 19405/RMS 6140.4 and Sonic Mandala peak 19931/RMS 5992.3, both with zero clipped samples, while the other 112 files are unchanged and retain their non-silent/clip-free analysis. Initial deadline deltas at IDs 77, 90 and 102 were cleared by clean 5-second repeats; IDs 77 and 102 required Mono Harmonic optimization. Final new-group hardware screening passes at 59.0–81.6% CPU with zero underruns and I2S overflows. A current-catalog BLE/MIDI soak, S3/PCM5102A listening, subjective audio review, BOOT-button feel, power-cycle autostart resume and BLE range remain open.

Detailed hardening verification on the connected ESP32-S3 was recorded at firmware `0.23.0` / protocol 21 / schema 19; the current `0.26.0` / protocol 23 / schema 19 tree retains the same reconnect, panic and bounded-queue code paths and passes the corresponding host/browser tests. The recorded run answered HELLO and STATE correctly. Three BLE disconnect/reconnect cycles while playing preserved transport, Scene state and audio-clock progress (beat 31→42→53→64). A Scene BEGIN + one chunk followed by link loss left the live Scene untouched and a reconnect accepted a fresh BEGIN immediately (`result 0`). CC123 cleared the Harmonic gate; CC120 left zero active/gated voices. `qstress 255` reported 255/255 accepted with 185 dropped/saturated control posts and zero coalesced, and the subsequent status showed zero underruns, I2S queue overflows and deadline misses. Host tests additionally prove full-buffer coalescing, Note Off/panic retention, panic fade/clear of delay and reverb storage.

Scene transfer round-trips 22,963-byte firmware fixtures through binary and base64 chunks, rejects incomplete/reordered/corrupted/version-mismatched transfers without changing the live Scene, and both browser directions (download capture and JSON import) recover from an interrupted upload. The host scene-store test saves and reloads all eight user slots and the autosave blob byte-exactly, including the generative seed, generation, policy and bounds, rejects corrupted, truncated, wrong-slot, version-mismatched and failed-write cases without disturbing other slots, and simulates restart recovery from the autosaved working state. The generative test proves a deterministic non-destructive overlay, independent domain streams, global and lane locks, note-range/degree bounds, maximum per-phrase change, phrase fills and seed-sensitive variation. A saved volatile Scene restored tempo 150, root 3, lane length 12, macro Density 100, Wide Harmony with a two-voice limit and all pattern metadata after those values were changed; Save and Recall both kept zero deadline misses and underruns, with Recall peaking at 2362 us; recalling while playing continued the transport at the restored tempo. Steady-state hardware profile: idle 5.1% CPU, Mono 20.6%, two-voice Poly 34.8%, worst two-voice effect combination 45.9% with 1542 us maximum, one Texture lane with gate/filter/burst/S&H steps at 25.2% CPU with 1155 us maximum, all four Percussion lanes at 1/32 and 300 BPM at 25.7% CPU with 2412 us maximum, four Percussion lanes with ratchet/probability/swing/microtiming at 40.9% CPU with 2433 us maximum, an active 279 ms/high-feedback delay at 8.8% CPU alone, manual/probabilistic variation switching at 1949-1978 us maximum, and maximum-feedback reverb plus maximum-feedback 279 ms multi-tap delay with a sustained Harmonic note at 37.4-39.8% CPU with 2101 us maximum, eight active LFO/random/sequencer modulation routes driving pitch, filter, delay, reverb, percussion and master parameters with a sustained Harmonic note at 56.6% CPU with 2425 us maximum, and all six macros at 127 with a sustained Harmonic note at 61.3% CPU with 2465 us maximum, all with zero underruns and deadline misses. The representative Balanced Space mixed Scene with two Harmonic voices, both Texture lanes, four dense Percussion lanes, eight modulation routes, maximum-feedback multi-tap delay, maximum-size reverb and all macros at 127 measured 69.5% CPU with 2472 us maximum, zero underruns, queue overflows or deadline misses; a three-voice smoke check measured 2573 us maximum with zero underruns. Four voices are not selectable. Listening WAVs are generated by `drift_drone_render`, `drift_texture_render` and `drift_percussion_render`; subjective listening review remains a user step.

## Problem Statement

The user needs a new standalone instrument for ambient, noise, drone and IDM, built on ESP32-S3 and PCM5102A with an optional best-effort ESP32-C3 fallback. The sibling ESP-303 project proves the hardware, audio transport and browser-control approach, but its architecture is intentionally centred on one acid bass voice and eight fixed drum tracks. That model does not support the desired combination of evolving harmony, synthesized noise, modal percussion, deep modulation and generative performance.

The user does not need another generic groovebox or a MIDI-only sound module. The instrument must be satisfying when switched on by itself, remain controllable during a performance, preserve the user's creative edits, and produce musically coherent variation rather than unconstrained randomness. It must also remain honest about resource limits: the S3 is the primary target, while the C3 fallback has no guaranteed headroom for dense scenes.

The repository was empty when this specification was written. There were no existing domain docs, ADRs, application modules or persistent tests to preserve. The new design therefore needs explicit boundaries, deterministic behaviour, resource telemetry and reproducible verification from the beginning rather than inheriting the tightly coupled DSP, sequencer and storage model of ESP-303. Tickets 01–24 now provide that foundation, transport, control/browser layer, Harmonic voice/performance modes, harmonic field, two Harmonic sequencer lanes, stereo Texture engine with two lanes, four-voice Pulse/Noise/Metal/Modal percussion with four lanes, an eight-lane IDM rhythm vocabulary, four pattern variations, a shared modulated stereo delay, a half-rate FDN reverb with protected master output, an eight-slot modulation matrix, six performance macros, explicit Balanced Space/Wide Harmony quality profiles, a complete versioned volatile Scene snapshot with atomic recall, lossless binary/JSON Scene transfer with chunked integrity checks over BLE and Web Serial, eight NVS user slots with autosave, a seeded non-destructive generative overlay with locks, a 114-scene read-only factory catalog, persistent autostart with a BOOT-button transport toggle, reconnect-safe Scene transfer, a bounded coalescing control queue, and distinct All Notes Off/Panic recovery.

## Solution

Build **DRIFT**, an autonomous and externally controllable hybrid instrument with three synthesized sound layers: **Harmonic**, **Texture** and **Percussion**. Its central experience is an evolving musical scene whose harmony, timbre, rhythm and space can be shaped through six clear performance macros or edited in depth through an English-language browser UI.

DRIFT will combine:

- polyphonic, mono/legato and held-drone harmonic performance;
- synthesized stereo noise, resonant textures and crackle events;
- four assignable pulse, noise, metal and modal percussion voices;
- independent probabilistic and Euclidean sequencer lanes with sample-accurate internal timing;
- a non-destructive generative variation layer with editable, lockable seeds;
- a compact modulation matrix and six musically meaningful macros;
- full-rate stereo delay and a memory-efficient half-rate FDN reverb;
- eight user scenes, a 114-scene read-only factory catalog, autosave and browser JSON export;
- BLE-MIDI, custom BLE control and Web Serial control through a single-file web application;
- deterministic offline rendering, diagnostics and on-device acceptance tests.

The hardware target is ESP32-S3-DevKitC-1 N16R8 with PCM5102A; ESP32-C3 Super Mini is a best-effort fallback, not a guarantee for dense scenes. The design uses a **Balanced Space** resource profile with two guaranteed Harmonic voices, a selectable three-voice **Wide Harmony** profile for lighter scenes, four voices disabled by benchmark, one stereo Texture processor, four Percussion voices and approximately 48 KiB of shared FX memory. Quality limits will be explicit and musical; the firmware will not silently reduce sample rate or destabilize the audio path under load.

## User Stories

1. As a listener, I want the instrument to begin an evolving scene when powered on, so that I can use it without a computer or controller.
2. As a performer, I want configurable automatic transport start, so that I can choose between immediate playback and a silent boot.
3. As a performer, I want a reliable Play/Stop control on the device, so that I can control transport without opening the UI.
4. As a listener, I want musical variation on several time scales, so that the sound does not resemble a short repeating loop.
5. As a performer, I want a Density macro, so that I can move between sparse events and dense activity without editing individual lanes.
6. As a performer, I want a Motion macro, so that I can control modulation and spatial movement independently of tempo.
7. As a performer, I want a Tension macro, so that I can introduce dissonance, resonance and instability without merely increasing volume.
8. As a performer, I want a Space macro, so that I can move between a focused dry sound and a large stereo environment.
9. As a performer, I want a Dirt macro, so that I can add drive, folding and roughness while retaining output protection.
10. As a performer, I want a Chaos macro, so that I can control deviation from my pattern independently of average event density.
11. As a performer, I want Chaos at zero to produce deterministic playback, so that I can perform an exact arrangement.
12. As a performer, I want global and per-layer locks, so that autonomous evolution does not change the parts I want to preserve.
13. As a performer, I want an explicit Regenerate command, so that I can request a new base pattern without random regeneration happening unexpectedly.
14. As a harmonic performer, I want polyphonic note input, so that I can play pads and chords.
15. As a harmonic performer, I want mono/legato mode with long glide, so that I can perform expressive melodic lines.
16. As a drone performer, I want notes or harmonic sets to remain held, so that the instrument can sustain a drone without continuous MIDI input.
17. As a composer, I want root and scale controls, so that autonomous note choices remain within my intended harmony.
18. As a composer, I want harmonic ratio intervals and controlled dissonance, so that I can move between consonant drones and microtonal clusters.
19. As a sound designer, I want two oscillators per Harmonic voice, so that I can create sub-octaves, intervals and beating detuned textures.
20. As a sound designer, I want band-limited saw and square waveforms, so that bright harmonic sounds do not acquire uncontrolled aliasing.
21. As a sound designer, I want optional sync and wavefolding, so that I can trade CPU for more aggressive timbres when desired.
22. As a sound designer, I want long attack and release envelopes, so that the same voice can produce plucks, pads and slowly emerging drones.
23. As a sound designer, I want resonant LP, BP and HP filtering, so that harmonic material can be shaped across ambient and noise contexts.
24. As a performer, I want click-free voice allocation and stealing, so that dense chords do not create disruptive artefacts.
25. As a texture designer, I want independent white, pink-ish and brown-ish noise colours, so that I can create air, ocean, static and mechanical textures.
26. As a texture designer, I want decorrelated stereo noise and resonant filters, so that the texture occupies a wide and animated sound field.
27. As a texture designer, I want dust and crackle impulses, so that I can add sparse glitch and surface detail.
28. As a texture performer, I want gates and bursts, so that noise can behave rhythmically as well as continuously.
29. As a rhythm performer, I want four independently assignable percussion voices, so that a scene is not restricted to fixed drum-track roles.
30. As a rhythm performer, I want pulse, noise, metal and modal percussion models, so that one engine covers drums and tonal percussion.
31. As a rhythm performer, I want velocity to affect timbre as well as level, so that accents feel physical rather than merely louder.
32. As a rhythm performer, I want choke groups, so that related percussion such as open and closed metal voices interacts naturally.
33. As a composer, I want eight independent event lanes, so that harmonic, texture and percussion layers can have their own rhythmic behaviour.
34. As a composer, I want independent lane lengths and divisions, so that I can create polyrhythms and slowly changing phase relationships.
35. As an IDM composer, I want Euclidean masks and event probability, so that I can create structured but evolving rhythms.
36. As an IDM composer, I want ratchets, swing and microtiming, so that rhythms can be intricate without becoming mechanically rigid.
37. As an IDM composer, I want internal events scheduled at sample offsets, so that timing is not quantized to a multi-millisecond audio block.
38. As a composer, I want four pattern variations per scene, so that I can switch or generate related arrangements without a song-mode framework.
39. As a pattern editor, I want a non-destructive variation overlay, so that autonomous variation never silently overwrites my stored base pattern.
40. As a generative composer, I want bounded note ranges, scale degrees and per-cycle change limits, so that evolution remains musically intentional.
41. As a modulation designer, I want slow LFOs and smooth random sources, so that the timbre evolves over long periods.
42. As a modulation designer, I want triggered sample-and-hold sources, so that events can introduce discrete changes.
43. As a modulation designer, I want eight freely assignable modulation routes, so that I can create custom relationships beyond the built-in voice modulation.
44. As a performer, I want smoothed parameter changes, so that macro, modulation and UI movements do not click or zipper.
45. As a spatial sound designer, I want filtered ping-pong and multi-tap delay, so that rhythmic repeats remain clear and animated.
46. As an ambient performer, I want a modulated FDN reverb with damping, so that the instrument can produce long, dark or bright spatial tails.
47. As a mixer, I want separate Harmonic, Texture and Percussion sends, so that each layer occupies an appropriate amount of space.
48. As a live performer, I want bounded feedback and output protection, so that extreme macro settings cannot create uncontrolled runaway audio.
49. As a MIDI performer, I want Harmonic, Texture and Percussion assigned to clear MIDI channels, so that external control is predictable.
50. As a MIDI performer, I want global macro CCs and standard performance controls, so that common controllers work without complex setup.
51. As a MIDI performer, I want pitch bend and sustain for Harmonic voices, so that melodic performance remains expressive.
52. As a live performer, I want Program Change scene selection, so that I can recall all eight user scenes from external equipment.
53. As a live performer, I want distinct all-notes-off and panic behaviour, so that stuck notes and unsafe FX states can be resolved reliably.
54. As a preset user, I want eight onboard user scenes, so that I can keep performance material on the instrument.
55. As a preset user, I want autosaved working state, so that ordinary parameter edits survive a restart.
56. As a preset designer, I want JSON import and export, so that I can archive, inspect and share scenes outside the device.
57. As a generative performer, I want an editable base seed, so that I can reproduce a favourite autonomous performance.
58. As a generative performer, I want seed randomization and locking, so that I can choose between repeatability and fresh variation.
59. As a scene designer, I want independent random streams, so that editing one layer does not reshuffle every other layer.
60. As a browser user, I want a single-file English UI over Web Bluetooth and Web Serial, so that I can control DRIFT without installing an application or building a frontend.
61. As a browser user, I want atomic scene transfer with integrity checks, so that an interrupted upload cannot damage the playing patch.
62. As a browser user, I want access to performance, sound, modulation, sequencing and diagnostics pages, so that simple performance and deep editing coexist.
63. As a new user, I want a broad factory catalog demonstrating different styles, so that I can understand the instrument through playable examples.
64. As a hardware user, I want true stereo PCM5102A output and click-free transport transitions, so that the physical output matches the intended sound.
65. As a hardware user, I want stable audio during BLE or Serial reconnects, so that control connections do not interrupt a performance.
66. As a maintainer, I want CPU, active voice, memory, stack and underrun telemetry, so that resource problems are observable rather than guessed.
67. As a maintainer, I want deterministic offline audio rendering, so that DSP changes can be heard and compared without repeated flashing.
68. As a maintainer, I want reproducible host-side behavioural tests, so that timing, scene and DSP regressions are caught before hardware testing.
69. As a maintainer, I want a pinned and documented toolchain, so that builds do not depend on whichever framework version happens to be installed.
70. As a future hardware maintainer, I want board-specific code isolated from DSP and scene formats, so that an ESP32-S3 profile can increase capacity without redesigning the instrument.
71. As a quality-conscious performer, I want explicit voice-limit and FX profiles, so that resource compromises are visible and selectable rather than silent.
72. As a release tester, I want a documented long-running soak with active control traffic, so that stability is demonstrated under realistic use.

## Implementation Decisions

### 1. Product and scope boundary

- The product name is **DRIFT**, the firmware project remains **esp_amb**, and the BLE device name is **DRIFT** across supported boards.
- The instrument is an autonomous hybrid, not a MIDI-only module, a general-purpose groovebox or an expanded ESP-303.
- Harmonic, Texture and Percussion are the only primary sound layers in the MVP.
- Autonomous operation, manual macro performance, internal sequencing and external MIDI control operate on one shared scene state.
- All user-facing UI text is English. Code identifiers, parameter IDs, JSON fields and MIDI labels are English.

### 2. Hardware and portability

- The primary and release target is ESP32-S3-DevKitC-1 N16R8 with PCM5102A, using the established I2S pin assignment and no mandatory additional controls. ESP32-C3 Super Mini remains buildable as a best-effort fallback for lighter scenes only.
- Output is 44.1 kHz, 16-bit stereo. Both PCM5102A channels are part of the required hardware verification.
- No display, encoder, potentiometer, ADC, audio input or CV interface is required by the MVP.
- Board setup, peripheral configuration and pin assignments are isolated behind a small platform boundary.
- DSP, sequencing, modulation and scene logic must not depend on NimBLE, NVS or board-specific types.
- The S3 profile enables 16 MB flash, 8 MB octal PSRAM and 240 MHz, and pins the audio task to core 1. PSRAM is enabled for future capacity work; DSP buffers remain in internal RAM until measured.

### 3. Module boundaries

- The application is divided into platform, audio, engines, FX, modulation, sequencer, control and scenes responsibilities.
- Voices and effects own explicit instance state. Hidden cross-module mutable globals are not part of the design.
- The audio configuration owns the single definitions of sample rate, block size, channel count and capacity limits.
- Control tasks communicate through events or versioned parameter snapshots rather than modifying live voice state directly.
- The audio path performs no dynamic allocation, NVS access, BLE calls or blocking logging.
- Reusable ESP-303 ideas are limited to proven infrastructure, fixed-point techniques, lookup tables, noise recipes and transport/UI patterns. The bass-plus-fixed-drums application architecture is not inherited.

### 4. Resource contract

- The default resource profile is **Balanced Space**.
- Harmonic supports an explicit active limit of two or three voices. Two are the guaranteed release baseline in Balanced Space; Wide Harmony exposes three. The four-voice pool exists but is not selectable because the complete mixed path did not meet the release budget.
- Texture is one stereo processor with two internal noise sources.
- Percussion has four independent voices.
- Delay and reverb share approximately 48 KiB of statically assigned storage.
- The default render block is 128 frames. Internal events carry sample offsets within the block.
- The target full-path audio budget is at most 70% average and 85% in the worst measured supported case, with zero underruns.
- Quality limits are selected in advance. The firmware does not unpredictably change sample rate, FX allocation or musical voice limits in response to transient CPU pressure.

### 5. Audio clock and scheduling

- A 64-bit sample counter is the authoritative musical time source.
- The internal sequencer schedules at least two render blocks ahead.
- Each scheduled event has a sample timestamp, event type, lane or voice destination and payload.
- Tempo and divisions use a rational phase accumulator so that long-running playback does not accumulate floating-point tempo drift.
- The metronome level defaults to 0, so transport runs silently until the user raises the metronome level.
- Ratchets, microtiming and internal note events execute at sample offsets rather than only on block boundaries.
- External BLE events without usable timing information are queued at the next safe processing point; no sample-accuracy claim is made for BLE delivery.
- The scheduler event queue is statically sized at approximately 256 entries.
- External Serial, BLE, MIDI and browser controls use a separate bounded 64-entry queue. Repeated controls coalesce before they consume capacity; Note On/Off order is preserved; panic, All Notes Off and transport are never displaced by ordinary controls; drops, coalescing and every saturated post are counted.
- Scheduler overflow coalesces or drops intermediate CC and low-priority modulation events first. Note Off and panic events have high priority, and every drop is counted in diagnostics.
- Parameter targets are interpolated per sample where necessary to avoid clicks and zipper noise.

### 6. Harmonic engine

- Each Harmonic voice contains two oscillators, an oscillator mixer, optional wavefold/drive, one two-pole resonant filter, an amplitude VCA and stereo panning.
- Oscillator waveforms are sine, triangle, band-limited saw and band-limited square/PWM.
- The second oscillator supports coarse ratio or interval selection, fine detune and independent level, including sub-octave use.
- Hard sync and wavefolding are optional quality-and-cost features rather than unconditional per-sample work.
- The filter supports LP, BP and HP modes with controlled resonance and optional self-oscillation.
- Amp and filter envelopes are built in and do not consume modulation-matrix slots. Long attack and release times are required.
- Pitch drift, stereo pan and dedicated filter modulation are part of the voice design.
- Harmonic lanes can allocate multiple voices for chord events.

### 7. Harmonic performance and harmony

- Poly mode provides independent Note On/Off and release behaviour up to the active voice limit.
- Mono/Legato uses last-note priority and configurable glide up to approximately five seconds.
- Drone mode holds notes or a harmonic set and transitions smoothly when pitches change.
- The harmonic system combines root, scale/mode, scale-degree selection, harmonic ratios, detune, drift and dissonance.
- Built-in scale choices include minor pentatonic, Dorian, Phrygian, major, minor and whole tone, plus a user-defined scale.
- MIDI note handling can be quantized or chromatic.
- Voice stealing prefers releasing voices, then quiet or old voices, with a short click-free fade.
- Excess chord notes are dropped or allocated according to the same stealing rule; a chord must not indiscriminately silence the previous chord.
- Sustain affects Poly and Mono modes but cannot create unlimited voice accumulation.

### 8. Texture engine

- Texture uses two independent noise PRNG sources and fixed-point approximations of white, pink-ish and brown-ish noise.
- Independent random streams and stereo filter offsets provide controllable decorrelation.
- Two resonant filter paths support LP, BP and HP behaviour and serial/parallel mixing.
- A dust/crackle generator produces bounded short impulses with density and amplitude controls.
- Built-in slow random amplitude modulation supports wind and surf behaviours.
- Texture lanes can trigger gates, bursts, filter events and sample-and-hold changes.
- Texture has independent level, stereo width or pan and FX send controls.
- No sample storage, granular engine, audio input or convolution is involved.

### 9. Percussion engine

- Four independent voices are assigned to four percussion lanes rather than hard-coded instrument tracks.
- Each lane selects Pulse/Kick, Noise/Snare, Metal/Hat or Modal/Ping.
- Pulse combines a sine or triangle body, pitch envelope, noise click, drive and decay.
- Noise combines filtered noise, one or two short tonal components, filtering and dirt.
- Metal uses inharmonic square components or an appropriate band-limited mixture with filtering and short/long envelopes.
- Modal uses a short excitation burst and three or four inharmonic resonant partials with tuning, inharmonicity, damping and brightness.
- Common controls include tune, decay, tone, dirt, level, pan and FX send.
- Velocity affects level and brightness/drive.
- Retriggering uses click-free state transitions. At least two choke groups are supported.
- ESP-303 drum recipes are prior art only; its static voice and fixed-track architecture are not reused as the public model.

### 10. FX topology and memory

- Harmonic, Texture and Percussion have independent sends into a shared spatial processor.
- The default memory split is approximately 24 KiB for delay and 24 KiB for reverb.
- Delay storage is full-rate signed 16-bit with higher-precision processing where needed. Its single-tap range is approximately 279 ms.
- Delay supports ping-pong and multi-tap behaviour, feedback filtering and interpolated modulation.
- Reverb is a four-line FDN running at 22.05 kHz with careful decimation and interpolation.
- Reverb storage contains approximately 12,288 half-rate samples across its lines; long tails come from stable feedback rather than a very long single buffer.
- Reverb accepts a mono send sum and produces a stereo output.
- Damping and saturation are included in feedback paths.
- Implemented memory is exactly 24,576 bytes: four lines of 2,381, 2,767, 3,121 and 4,019 signed 16-bit samples with a 256-sample read margin for modulation.
- Size maps to feedback `10000..31000` Q15; damping, sends, wet mix, modulation depth (`0..10 ms`) and rate (`0..1000 mHz`) are smoothed. Line reads and the wet upsample are linearly interpolated.
- Longer ambient space is created by feedback and diffusion, not hidden additional allocations.
- Alternative Echo and Space partitions may be added later, but memory repartitioning requires a safe stopped or transitioned audio state.
- Shimmer, freeze and pitch-shifted feedback are not baseline features.

### 11. Sequencer and patterns

- A scene contains eight lanes: two Harmonic, two Texture and four Percussion.
- Harmonic events may represent single notes or small chords.
- Each lane has an independent length from 1 to 64 steps, division, direction, probability and Euclidean mask.
- Ratchets, swing, microtiming and bounded velocity variation are supported.
- Four variations, A/B/C/D, are stored per scene and may be selected manually, by external control or probabilistically.
- There is no song mode or long pattern-chain requirement.
- Pattern editing remains available through the browser UI.
- Autonomous generation uses the same lanes and constraints as manual playback rather than bypassing the sequencer.

### 12. Generative variation and seeds

- The base pattern is stored user data and is changed only by explicit editing or Regenerate.
- A deterministic variation overlay controls probability, velocity, microtiming, ratchets, fills and permitted parameter movement without overwriting the base pattern.
- Global and per-layer locks stop autonomous variation for the selected scope.
- Each layer has bounded density, note range, allowed scale degrees and maximum change per cycle.
- Fills occur on musically meaningful phrase boundaries.
- Generative changes cannot make unbounded jumps in cutoff, feedback or output level.
- The base seed is an editable 32-bit value exposed in the UI and JSON.
- Randomize Seed and Lock Seed are explicit commands. Seed changes do not modify patch parameters.
- Harmonic, Texture, Percussion, modulation and generative sequencing use independently derived random streams so that edits in one domain do not reshuffle another.
- A locked seed reproduces the same event evolution. An unlocked seed creates a new variation of the same patch.
- Implemented outcome: a separate overlay is rebuilt from the active A/B/C/D bank and mutates only unlocked harmonic, texture and percussion lanes. Per-domain streams derive from a persisted 32-bit base seed, generation counter, phrase and lane, so layer edits stay isolated. Lock Seed freezes repeat policy, Evolving rebuilds at phrase boundaries, Regenerate is explicit, and global/per-lane mask bits preserve selected scopes. Note range, degree mask, density, fill chance and maximum per-phrase change bound every mutation; fills appear only at phrase boundaries. The expanded seed-policy section and state block survive Scene binary, JSON, NVS autosave and restart. Host `test_generative` proves deterministic, non-destructive and bounded behaviour.

### 13. Modulation and macros

- Global modulation sources include four LFOs, two smooth random-walk generators, two triggered sample-and-hold generators, sequencer modulation lanes and MIDI CC.
- LFOs cover very slow modulation through approximately 40 Hz with shape and phase controls.
- Eight free routing slots provide source, destination, signed amount and unipolar/bipolar behaviour.
- Built-in envelopes and basic pitch/filter/amplitude routing do not consume free slots.
- The matrix runs at control rate with per-sample interpolation where needed. Click-sensitive VCAs and fast envelopes remain sample-rate processes.
- Nested modulation of modulation amounts is excluded from the MVP.
- The six macros are Density, Motion, Tension, Space, Dirt and Chaos; Master Volume is separate.
- Density changes event activity, not the hardware voice limit.
- Motion changes modulation and spatial movement, not transport tempo.
- Tension changes dissonance, detune/drift, resonance and harmonic instability, not primarily loudness.
- Space changes sends, size, feedback and width, not allocated buffer sizes.
- Dirt changes drive, folding, roughness and feedback saturation, not output ceiling.
- Chaos changes probabilistic deviation, timing/velocity variation and fills rather than directly setting mean density.
- Macros offset stored base parameters through musically appropriate curves. Macro results are combined with modulation and clamped to safe ranges.

### 14. MIDI contract

- MIDI channel 1 controls Harmonic, channel 2 controls Texture and channel 10 controls Percussion.
- Channels 1, 2 and 10 have note behaviours appropriate to their layer; pitch bend applies to Harmonic with configurable range.
- CC20 through CC25 map globally to Density, Motion, Tension, Space, Dirt and Chaos; CC26 is Master Volume.
- CC1 aliases Motion. CC7 controls the addressed layer volume. CC64 is Harmonic sustain. CC71 and CC74 address resonance and cutoff where applicable.
- Program Change values 0–7 select the eight user scenes.
- CC123 releases notes. CC120 additionally silences voices and clears unsafe FX state.
- Other CC values may be used as modulation sources.
- MIDI input uses the common event queue. MPE, aftertouch, USB-MIDI and MIDI output are not required.
- Internal Start/Stop/Continue semantics use the same scheduler. External MIDI Clock support is deferred but must fit the sample-based clock model through period estimation and jitter smoothing.

### 15. Scenes and persistence

- A Scene is the unit of performance and storage, containing engine parameters, harmony, patterns, modulation, macros, FX, random policy and relevant quality settings.
- Eight user scenes are stored in NVS, with a separate autosaved working state.
- Autosave is debounced and occurs outside the audio task.
- The 114 factory scenes are read-only firmware content and may be copied into user slots.
- The default power-on behaviour restores the last active scene and resumes transport if it was playing; automatic start can be disabled.
- Scene loading restores patch data exactly, while seed policy determines whether evolution is repeated or varied.
- NVS uses a compact versioned binary representation with declared length and integrity checking.
- Parameters have stable IDs independent of C structure layout.
- Binary payloads are range-checked before becoming live state.
- JSON uses the same schema version and stable names. Unknown fields are ignored and missing fields receive documented defaults where compatibility permits.
- Incompatible major versions fail clearly rather than silently producing a different sound.
- No binary preset or GATT compatibility with ESP-303 is promised.
- Implemented outcome: one volatile Scene captures all live musical state, serializes as a schema-versioned sectioned binary with declared length and CRC-32, ignores unknown sections, defaults missing sections and rejects incompatible major versions. Recall validates before applying, releases held notes and applies engine plus all four pattern banks atomically before scheduling resumes. Save/Recall are protocol opcodes `0x20`/`0x21` and browser controls. The seed-policy section now carries the generative seed, generation, policy, lock mask and bounds. JSON transfer was completed in ticket 20, the eight NVS slots plus autosave in ticket 21, and the generative overlay and locks in ticket 22.

### 16. Browser and control protocol

- The browser application is one dependency-free HTML document with English UI text.
- Web Bluetooth and Web Serial expose the same logical control operations.
- The Perform page provides macros, transport, root/scale, scene selection and regenerate/lock controls without requiring a full scene download.
- Sound, Mod/FX, Sequence and System pages provide deeper editing and diagnostics.
- Realtime control uses compact versioned binary parameter messages.
- Scene data is transferred in checked chunks. BLE carries binary chunks; Serial carries base64-encoded chunks.
- Browser code converts between the binary scene representation and JSON; firmware does not need a general JSON parser.
- Notifications are coalesced and rate-limited.
- An incomplete transfer never changes live audio. A complete scene is validated and applied atomically.
- An active transfer is aborted on BLE disconnect and after 15 seconds without progress, so reconnect or recovery never leaves the storage/protocol path permanently locked.
- The NimBLE component bundled with pinned ESP-IDF 6.1.0 is used through public GAP/GATT APIs. No manual framework patch is applied or required.

### 17. Gain, stability and recovery

- Every layer has bounded level and send ranges before the master section.
- Master processing is summation, soft saturation, master volume and a fixed ceiling near −1 dBFS. The implemented stage sums into an int32 buffer, applies smoothed Q15 Master Volume, is linear to a knee at 28000 and uses monotonic rational compression toward a ceiling of 29203.
- No look-ahead limiter is required.
- Delay and reverb feedback remain below unstable limits even at extreme macro settings.
- Damping, saturation and DC protection are present in feedback paths.
- Resonant self-oscillation is gain-compensated and bounded.
- Integrating noise processes include leakage or DC blocking.
- Scene changes, transport stops, voice stealing and panic use click-free ramps. CC123 releases layers normally; CC120 steals Harmonic voices over 5 ms and fades delay/reverb wet output to zero before clearing those buffers.
- Fixed-point boundaries saturate deliberately, and host-side checks cover invalid or out-of-range values.
- BLE and Serial connection lifecycle operations must not block or reset the audio engine.

### 18. Quality fallback and release gates

- If Balanced Space exceeds the resource budget, optimize hot DSP paths without changing intended behaviour first.
- The next fallback is an explicit Harmonic limit reduction from four to three to two voices.
- Wide Harmony, Balanced and Deep Space profiles may then expose different voice/FX trade-offs.
- FX topology, sample rate or target-board changes require a new design decision and are not silent implementation substitutions.
- The confirmed Harmonic limit is a release gate after representative voices, sequencer activity, modulation and FX are running together.
- Implemented outcome: Balanced Space uses two voices and measured 69.5% average CPU / 2472 us maximum on the representative mixed Scene with zero underruns, queue overflows or deadline misses. Wide Harmony exposes three voices for lighter scenes and measured 2573 us maximum in a three-voice smoke check. Four voices are disabled.
- Quality profile (`0x0d00`) and Harmonic voice limit (`0x0d01`) are explicit parameters and browser controls. A limit reduction releases excess voices through their configured release envelopes; no silent adaptation changes sample rate, FX memory or the active limit under transient load.

### 19. Delivery order

- [x] **Foundation:** pinned toolchain, platform configuration, stereo I2S, audio clock, scheduler, telemetry and the host audio/application harness, ending with an on-device test tone. Tickets 01–03 complete.
- [x] **First Drone:** Harmonic engine, envelopes, filtering, voice allocation, basic MIDI and a minimal Perform UI, ending with a playable drone and preliminary CPU measurements. Tickets 04–07 complete (two-oscillator voices, envelopes, BLE-MIDI, filter, drive/fold/sync, Poly/Mono/Drone allocation, browser mode/glide controls, harmonic field and ratio/dissonance controls, 45.9% worst two-voice CPU).
- **Rhythm and Texture:** Texture and Percussion engines, both Harmonic lanes and the eight-lane sequencer with its IDM timing features. Texture engine, two Texture lanes, all four Percussion models, four Percussion lanes, two Harmonic lanes and Euclidean/probability/velocity/ratchet/swing/microtiming vocabulary complete.
- [x] **Space and Modulation:** shared stereo delay, protected FDN reverb, the modulation matrix, six macros, the representative resource benchmark and explicit quality profiles are complete. Balanced Space two voices is the confirmed dense-scene limit; Wide Harmony three voices is selectable; four voices are disabled by measurement.
- **Scenes and Autonomy:** the versioned volatile Scene snapshot, atomic recall, browser Save/Recall, JSON transfer, eight NVS user slots, debounced working-state autosave and Program Change selection are complete. Seeds, locks and the variation overlay are complete; the 114-scene factory catalog, factory copy-to-slot, persistent autostart and the short-press BOOT transport toggle are complete.
- **Hardening:** behaviour-preserving optimization, reconnect and panic coverage, full tests, listening review, soak testing and user/build/MIDI documentation.

## Testing Decisions

### 1. Primary test seam

- The primary new seam is the **top-level offline DRIFT audio/application harness**. It drives the same public control operations used by MIDI, transport and the browser, advances the audio clock, renders stereo PCM and exposes scene state, musical event traces and diagnostics.
- This seam tests externally meaningful behaviour rather than private oscillator, filter or allocator functions.
- New narrow DSP test hooks are not introduced by default. A lower-level test is justified only when an externally observable contract cannot be exercised reliably through the application harness.
- Hardware acceptance uses the same scenes and control operations, supplemented by physical stereo listening and device telemetry rather than a separate DSP-specific test API.

### 2. What makes a good test

- Tests describe what a performer, controller, scene file or listener can observe.
- Deterministic tests use explicit seeds and fixed input events.
- Timing tests compare musical event timestamps and rendered trigger behaviour, not scheduler implementation details.
- DSP tests check audible and numerical contracts such as bounded output, click-free transitions, envelope duration, filter response, stereo behaviour and release completion.
- Tests avoid golden internal state snapshots and do not require bit-identical WAV output across unrelated compilers or future hardware.
- Host renders must be deterministic for a fixed host build and seed; cross-platform comparison uses tolerances and musical event equivalence where appropriate.
- Performance tests measure the complete audio path and report average, worst case and underruns rather than relying on an isolated generation-only metric.

### 3. Coverage through the main seam

- **Harmonic:** Poly, Mono/Legato and Drone behaviour; chords, scale/ratio quantization, long envelopes, glide, sustain and voice stealing.
- **Texture:** noise colour bounds, stereo decorrelation, resonant modes, gates, bursts and dust-density behaviour.
- **Percussion:** all four models, velocity response, choke groups, retriggering and modal tuning.
- **Sequencer:** independent lengths and divisions, Euclidean/probability bounds, ratchets, swing, microtiming and sample-offset scheduling over long runs.
- **Generative control:** locked-seed repeatability, independent streams, non-destructive overlays, locks and bounded evolution.
- **Modulation and macros:** routing, bipolar behaviour, smoothing, safe ranges and the distinct meanings of Density and Chaos.
- **FX:** delay timing, stereo repeats, FDN stability, damping, modulation continuity and extreme-feedback safety.
- **Scenes:** versioned binary round trips, version handling, unknown/missing fields, integrity rejection, atomic application, JSON round trips, all eight NVS slots, autosave persistence and simulated restart recovery are covered by host tests; physical power-cycle confirmation remains part of the bench pass.
- **Control:** MIDI mapping, Program Change, panic, reconnects, event-queue overflow policy and notification rate limiting.

### 4. Hardware and listening verification

- The 114 factory scenes span Original 0–3, Ambient/Drone 4–23, IDM 24–43, Dub 44–53, Techno 54–73, DnB 74–93 and Psy-Trance 94–113. The original four (Slow Field, Shortwave Garden, Rust Mechanics, Falling Orbits) remain acceptance anchors; the full catalog exercises tonal drone, noise, modal percussion, IDM timing, dub delay/offbeat vocabulary, techno kick/bass/stab patterns, DnB two-step/breakbeat and sub/reese-bass vocabulary, psy-trance offbeat bass and 16th-note arps, macros, generative variation and large spatial tails. Host/browser suites, embedded builds, the final objective WAV gate and short S3 serial screening pass for the expanded catalog; long soak and listening review remain open.
- Every factory scene must run on the physical primary S3 and PCM5102A in stereo and support autonomous, macro and MIDI control. The C3 fallback is not required to carry dense factory scenes.
- A 30-minute soak uses the most demanding supported scene with active BLE/UI traffic. Acceptance requires zero underruns, zero watchdog resets and no progressive heap loss.
- The worst supported scene must satisfy the agreed CPU budget or use an explicitly documented lower quality profile.
- Listening checks cover clicks, DC/rumble, uncontrolled resonant buildup, abrupt scene changes, stereo correctness and delay/reverb modulation artefacts.
- BLE and Serial reconnect tests must demonstrate uninterrupted audio and intact scene state.
- Locked-seed event traces must repeat exactly; browser binary/JSON round trips must preserve all scene parameters.

### 5. Prior art and repository status

- At design time the repository contained no existing test suite or prior test seams. The implementation now has a host harness, BLE-MIDI parser tests, protocol tests and mock-browser tests.
- ESP-303 provides relevant but incomplete prior art: an offline oscillator harness, browser syntax and mock-device checks, text diagnostics, resource measurements and long-running hardware soaks.
- ESP-303's historical scripts are not consistently preserved, its latest configuration lacks a complete current soak, and its generation-time metric omits part of the audio path. DRIFT must make the equivalent checks reproducible and keep them in the repository.
- The browser's external protocol behaviour may be exercised with a mock device, but this uses the public control contract rather than introducing another DSP seam.

## Out of Scope

- Samplers, sample playback, granular synthesis and convolution.
- Audio input, microphone/line processing, CV/Gate and hardware clock inputs.
- Additional mandatory physical controls, displays, encoders or potentiometers.
- Shimmer, freeze and pitch-shifted feedback in the baseline release profile.
- A full song mode, long pattern chains, arranger or DAW-style clip launcher.
- MPE, polyphonic aftertouch, USB-MIDI, DIN/TRS-MIDI and MIDI output.
- External MIDI Clock in the first implementation milestone; the architecture must not preclude its later addition.
- OTA updates and a multi-partition upgrade scheme.
- A general audio-rate virtual modular environment or nested modulation-of-modulation.
- Automatic sample-rate reduction, live FX-memory reallocation or hidden musical quality changes under CPU load.
- A look-ahead mastering limiter.
- Firmware-side general JSON parsing.
- ESP-303 binary preset, bank, chain or GATT compatibility.
- An ESP32-S3 release, PSRAM support or S3-specific DSP optimization in the MVP, while preserving portability.
- A localization framework; the initial UI is English only.
- Cloud services, accounts, mobile applications and dependency-heavy frontend tooling.

## Further Notes

- The measurement-dependent Harmonic limit is now fixed: two voices are the confirmed Balanced Space dense-scene limit, three are available through Wide Harmony for lighter scenes, and four are disabled. The fallback policy required no further product redesign.
- The 114 factory scenes are both musical content and acceptance fixtures, not disposable demos.
- The most important architectural differences from ESP-303 are instance-based voices, one sample-based event scheduler, non-destructive generative variation, stable scene IDs, independent random streams and reproducible application-level testing.
- The main implementation risks are S3 CPU headroom for dense factory scenes, C3 fallback limits, FX memory, fixed-point filter/reverb stability, BLE control jitter and reproducibility of the NimBLE framework setup. Each has an explicit measurement or containment strategy above.
- This specification has been decomposed into tracer-bullet implementation tickets following the agreed delivery order. Tickets 01–24 are complete; ticket 25 release-candidate verification is in progress pending a current-catalog long BLE/MIDI soak, physical S3/PCM5102A listening and subjective stereo review, BOOT-button feel, power-cycle autostart resume and BLE range. Host/browser suites, both embedded builds, the final 114-scene WAV gate and short S3 serial screening pass. The archived original-54 worst case was 70.5% (ID 37), archived Techno screening reached 80.7% (ID 63), and final/clean DnB/Psy-Trance screening reached 81.6% (ID 106). The C3 fallback is build-only and not a release gate for dense scenes.
