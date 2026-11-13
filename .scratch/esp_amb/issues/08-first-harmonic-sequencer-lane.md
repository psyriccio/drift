# 08: First editable Harmonic sequencer lane

**What to build:** A user can edit and play a Harmonic pattern with single notes or chords, independent lane length and musical timing, while the browser provides a clear step-editing workflow.

**Blocked by:** 07 — Harmonic field: scales, ratios and dissonance.

**Status:** done

- [x] One Harmonic lane plays single-note and chord events through the existing voice allocator.
- [x] The lane supports lengths from 1 to 64 steps, independent tempo division and playback direction.
- [x] The browser can create, edit, audition and clear steps and chords without requiring firmware-specific manual data handling.
- [x] Live edits apply at defined musical boundaries without corrupting queued events or resetting the global audio-clock phase.
- [x] Pattern events retain sample-offset timing and interact correctly with Poly, Mono and Drone modes.
- [x] Host tests cover every lane length, chord allocation, direction changes, live edits and long-running non-integer tempo divisions.
- [x] The pattern representation is extensible to independent Texture and Percussion lanes and later A/B/C/D variations.

## Implementation

- Added `sequencer.c/.h`: eight lane slots, 64 steps per pattern, four-note chords, rational 1/1 through 1/32 divisions including triplets, forward/reverse/ping-pong order, velocity, enable and step editing.
- The audio task plans neutral sequencer ticks two blocks ahead. Each tick is applied at its sample offset by splitting the Harmonic render, then the current pattern step is read. Note/chord and length/direction edits therefore apply at the next tick without rewinding the audio clock or touching queued non-sequencer events.
- Lane steps pass through the harmonic field and existing Poly/Mono/Drone allocator. Quantized chords are deduplicated; Poly excess follows the voice-stealing rule. Drone steps replace the previous latched set; Stop, lane disable, All Notes Off and field changes clear lane ownership.
- Protocol v6 adds lane parameters, GET_LANE, SET_LANE_STEPS, CLEAR_LANE and LANE_DATA. STATE schema 6 is 168 bytes and adds lane enabled, length, division, direction, current step and chord-note count.
- Browser adds a 64-step grid, chord editor with four voices, velocity, audition, clear step/lane, length, division, direction and enable controls. Reconnect reads the complete pattern in four 16-step chunks over Serial or Bluetooth.
- Verification: firmware 0.8.0, protocol v6, schema 6 built at 7.4% RAM and 45.8% flash. Flashed on COM4. Hardware confirmed HELLO v6, lane settings and four steps round-tripping, the step cycle `0,1,2,3`, a two-note chord allocating two gate voices, a rest releasing to zero, and zero deadline misses. Measured one lane retriggering a two-note chord every 1/8 step: 17.2% CPU, 500 us average, 1599 us maximum, with zero underruns and deadline misses.
- Tests: 9 host test executables and 10 browser tests pass, including every lane length, all directions, chord allocation, live pattern replacement, disabling and 10,000 non-integer 1/16T steps at 137 BPM.
