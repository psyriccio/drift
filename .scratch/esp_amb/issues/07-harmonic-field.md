# 07: Harmonic field: scales, ratios and dissonance

**What to build:** A composer can define the harmonic world of DRIFT through root, scale, harmonic ratios and controlled instability, then hear MIDI and sequencer note choices follow that same field.

**Blocked by:** 06 — Poly, Mono and Drone performance modes.

**Status:** done

- [x] Root and scale selection includes minor pentatonic, Dorian, Phrygian, major, minor, whole tone and a user-defined scale.
- [x] MIDI input can be explicitly quantized to the harmonic field or left chromatic.
- [x] Harmonic voices support ratio-based intervals alongside conventional note pitches.
- [x] Detune, drift and dissonance controls move from consonant intervals toward clusters and controlled beating without invalid pitch values.
- [x] The browser exposes the harmonic field and provides usable user-scale editing.
- [x] A public bounded note-selection contract gives the future generative overlay access to allowed scale degrees and registers.
- [x] Deterministic tests cover quantization, ratio conversion, register bounds and all supported scale definitions.

## Implementation
- Firmware 0.7.0 / protocol v5 / STATE schema 5. New `harmonic_field` module supplies scale masks, root rotation, a 12-bit user scale, register bounds and bounded allowed-note enumeration.
- Parameters `0x021d..0x0224` expose OSC2 ratio, dissonance, root, scale, quantize, user-scale mask and range low/high. STATE offsets 134..142 carry the same fields.
- OSC2 supports semitone intervals or 1:1, 2:1, 3:2, 4:3, 5:4, 6:5, 7:4 and 9:8 ratios. Dissonance spreads OSC A/B by up to 100 cents.
- Browser adds Root, Scale, Quantize, Low/High, a 12-degree user-scale editor, ratio selection and a Dissonance slider. Field changes release held notes to prevent stale note-off mappings.
- Verification: 8 host test executables and 9 browser tests pass; firmware flashed on COM4. Hardware confirmed protocol v5, note 60 quantizing to 59 in D major with register 48..72, and ratio/dissonance state. Worst field profile 41.6% CPU, 1208 us average, 1405 us maximum, zero underruns/deadline misses.
