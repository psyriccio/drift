# 16: Modulation sources and eight-slot matrix

**What to build:** A modulation designer can route slow LFOs, smooth random sources, triggered randomness, sequencer modulation and MIDI CC into engine and FX parameters through eight editable routes.

**Blocked by:** 15 - Half-rate FDN reverb and protected master output.

**Status:** done

- [x] Four LFOs provide shape, phase and rates from very slow movement through approximately 40 Hz.
- [x] Two smooth random-walk and two triggered sample-and-hold sources operate with explicit independent random streams.
- [x] MIDI CC and sequencer modulation lanes are available as modulation sources.
- [x] Eight slots provide source, destination, signed amount and unipolar/bipolar behaviour without consuming built-in envelope routes.
- [x] The browser matrix allows complete route editing and immediate audition.
- [x] Control-rate values are interpolated to sample-level targets, while click-sensitive envelopes and VCAs retain appropriate sample-rate behaviour.
- [x] Tests cover every destination class, bipolar ranges, smoothing, independent seeds and the explicit absence of nested modulation-of-modulation.

## Evidence

- `firmware/src/audio/modulation.*` provides four LFO shapes, two independent smooth random walks, two independent triggered sample-and-hold streams, eight sequencer-value sources, four configurable MIDI CC sources and eight matrix slots.
- The audio task evaluates the matrix every 16 samples, smooths destination values and applies Harmonic pitch/cutoff at the sub-block boundary. Texture, Percussion, Delay, Reverb and Master destinations use the engines' existing smoothing.
- Fourteen destination classes are implemented: Harmonic pitch/cutoff, Texture cutoff/resonance, Percussion tune/decay/dirt, Delay time/feedback/wet, Reverb size/damping/wet and Master Volume.
- Browser editing exposes LFO rate/shape/phase, walk rate/seed, S&H seed, CC controller numbers, route source/destination/amount/bipolar and live source/destination values.
- Firmware is `0.16.0`, protocol `v14`, schema `14`, state payload `1024` bytes. Serial and BLE task stacks were raised to 16 KiB to hold the larger state and command structures.
- Host tests are 16/16, browser tests 18/18; firmware build uses 31.6% RAM and 50.4% flash.
- Hardware acceptance: HELLO `(14,14,0,16,0,1024)`; LFO state changes continuously; eight active routes drove pitch, cutoff, delay wet, percussion tune, texture cutoff, reverb wet, reverb size and master volume; sustained Harmonic note at 56.6% CPU, 2425 us maximum, zero underruns/deadline misses; reset returns all routes to Off and all destination values to zero.
- Subjective listening of modulation depth and smoothing remains a user step.
