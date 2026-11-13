# 10: Pulse and Noise percussion

**What to build:** A rhythm performer can add Pulse/Kick and Noise/Snare parts to the current pattern through two editable percussion lanes, MIDI channel 10 and browser sound controls.

**Blocked by:** 08 — First editable Harmonic sequencer lane.

**Status:** done

- [x] Two independent percussion instances provide Pulse/Kick and Noise/Snare models without fixed global voice state.
- [x] Pulse combines a sine/triangle body, pitch envelope and noise click; Noise combines filtered noise and short tonal components.
- [x] Tune, decay, tone, dirt, level, pan and FX send are editable and produce smooth, bounded results.
- [x] Velocity affects both level and brightness/drive, while repeated triggers use click-free retrigger behaviour.
- [x] Two percussion lanes play patterns through the common sample-based scheduler and browser step editor.
- [x] MIDI channel 10 triggers both models with documented editable note mappings.
- [x] Host and listening tests cover pitch/decay ranges, velocity response, dense retriggering and output bounds.

**Implementation note:** Firmware `0.10.0`, protocol `v8`, state schema 8 (256 bytes). Added `audio/percussion.c/.h` with independent Pulse and Noise voices: pulse body pitch envelope plus filtered click, noise body through a resonant band-pass with short tonal partials, velocity-scaled level and drive, and 1 ms click-free retrigger ramps. Added percussion parameters `0x0500..0x0518`, lane opcodes `0x1c`/`0x1d`/`0x1e`/`0x86`, direct audition opcode `0x1f`, two scheduler lanes on global slots 3 and 4, MIDI channel 10 note mapping (default 36 Pulse, 38 Noise), browser voice controls and two 64-step editors. Hardware: both lanes at 1/32 and 300 BPM with alternating step values ran at 23.2% CPU, 672 us average and 1102 us maximum, with zero deadline misses; dense retriggering and state schema 8 were verified. Host: 11 test executables including `test_percussion`; browser: 12 tests. FX send is stored for the later spatial processor; no FX is applied yet.
