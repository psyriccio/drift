# 09: Stereo Texture engine and sequencer lanes

**What to build:** A performer can add evolving stereo noise, resonant air, radio-like textures and crackle events to the Harmonic pattern, controlled from two dedicated lanes, MIDI channel 2 and the browser.

**Blocked by:** 08 — First editable Harmonic sequencer lane.

**Status:** done

- [x] Two independent noise sources provide white and fixed-point pink-ish/brown-ish colours with bounded state and DC protection.
- [x] Two resonant filter paths provide LP/BP/HP behaviour, serial/parallel mixing and controllable stereo decorrelation.
- [x] Dust/crackle generation and slow random amplitude movement support sparse impulses, wind and surf textures.
- [x] Two independent Texture lanes trigger gates, bursts, filter events and sample-and-hold changes through the common scheduler.
- [x] MIDI channel 2 and browser controls expose equivalent gates and texture parameters, including level, width and FX send.
- [x] Offline tests cover noise bounds, colour behaviour, stereo decorrelation, gate timing and click-free bursts.
- [x] The implementation uses synthesis only, with no sample buffers, granular subsystem or audio-input dependency.

**Implementation note:** Firmware `0.9.0`, protocol `v7`, state schema 7 (208 bytes). Added `audio/texture.c/.h`, two xorshift noise streams, fixed-point white/pink/brown colours with DC removal, two serial/parallel TPT filter paths per channel, stereo decorrelation and width, smoothed gate/burst envelopes, dust/crackle and slow random AM. Texture lanes reuse global lane slots 1 and 2 and the common rational scheduler. Added texture lane opcodes `0x19`/`0x1a`/`0x1b`/`0x85`, texture parameters `0x0400..0x040f`, BLE-MIDI channel 2, browser texture controls and two 64-step editors. Hardware: gate/filter/burst/S&H lane cycled steps 0–3 with texture gate/burst flags and zero deadline misses; 25.2% CPU, 731 us average, 1155 us maximum. Host: 10 test executables including `test_texture`; browser: 11 tests. Audio task stack increased to 8 KiB after the new engine and pattern storage exposed a 4 KiB overflow at boot. FX send is stored for the later spatial processor; no FX is applied yet.
