# 04: First playable Harmonic drone

**What to build:** A performer can play a two-oscillator Harmonic drone from BLE-MIDI channel 1 or browser note controls, shape its attack and release, and place it in the stereo field.

**Blocked by:** 03 — Browser connection and live diagnostics.

**Status:** done

- [x] One instance-based Harmonic voice provides two oscillators with sine/triangle waves, ratio or coarse interval, fine detune and independent levels.
- [x] A long-range amplitude envelope supports both responsive note triggering and slowly emerging drone playback.
- [x] BLE-MIDI channel 1 and equivalent browser controls produce matching Note On/Off, velocity and pitch-bend behaviour.
- [x] Browser controls expose oscillator balance, envelope, level and stereo pan.
- [x] Note transitions, retriggering and transport stops are click-free and do not access shared static state from control tasks.
- [x] The offline harness renders the same voice through public note and parameter events with bounded stereo output.
- [x] Automated and listening checks cover long attack/release, ratio/detune, MIDI routing and DC/click behaviour.


**Implementation note (2026-11-13):** Complete in firmware 0.4.0. Two-oscillator sine/triangle voice, 1 ms-20 s attack/release, last-note stack, sustain, pan, browser note pads and BLE-MIDI channel 1 are implemented. Hardware check: Note On/Off, pitch bend, panic and channel filtering, with zero underruns/queue overflows/deadline misses. Covered by `tests/host/test_harmonic.c`, `test_ble_midi.c`, `test_protocol.c` and 9 browser tests. An offline listening render is produced by `drift_drone_render`.
