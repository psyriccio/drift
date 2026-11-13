# 18: Representative benchmark and explicit quality profiles

**What to build:** A user can see what the complete instrument costs on the C3 and select a confirmed musical quality profile, while maintainers receive a defensible two/three/four-voice decision based on the full audio path.

**Blocked by:** 17 — Six-macro Perform page.

**Status:** done

- [x] A representative mixed Scene exercises Harmonic, Texture, four Percussion voices, dense sequencing, modulation, delay and reverb together.
- [x] Profiling covers the complete audio path and reports average, worst-case, active voices, heap, stacks and underruns rather than generation time alone.
- [x] Two Harmonic voices are guaranteed within budget; four are enabled only if measurements satisfy the agreed average/worst-case targets.
- [x] The user can select supported voice limits and quality profiles through explicit configuration and browser controls.
- [x] Lowering the active limit transitions excess voices through click-free release rather than abruptly changing the sound.
- [x] No silent sample-rate, FX allocation or voice-limit adaptation occurs under transient load.
- [x] The selected Balanced Space limit and any Wide Harmony/Deep Space options are documented with their measured resource trade-offs.

**Evidence:** Balanced Space two-voice representative mixed Scene (Harmonic, both Texture lanes, four dense Percussion lanes, eight modulation routes, maximum-feedback multi-tap delay, maximum-size reverb and all macros at 127) measured 69.5% average CPU / 2472 us maximum with zero underruns, queue overflows or deadline misses. Wide Harmony exposes three voices for lighter scenes; a three-voice smoke check measured 2573 us maximum with zero underruns. Four voices are implemented in the pool but disabled by measurement. Protocol v16/schema 16 adds explicit profile and voice-limit parameters (0x0d00/0x0d01) and state bytes at 844/845; browser controls expose Balanced Space/Wide Harmony and 2/3 voices. Lowering the limit releases excess voices through their normal envelopes; hardware verified three active voices releasing to two. Host suite 18/18, browser 20/20.
