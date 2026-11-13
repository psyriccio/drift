# 18: Representative benchmark and explicit quality profiles

**What to build:** A user can see what the complete instrument costs on the C3 and select a confirmed musical quality profile, while maintainers receive a defensible two/three/four-voice decision based on the full audio path.

**Blocked by:** 17 — Six-macro Perform page.

**Status:** ready-for-agent

- [ ] A representative mixed Scene exercises Harmonic, Texture, four Percussion voices, dense sequencing, modulation, delay and reverb together.
- [ ] Profiling covers the complete audio path and reports average, worst-case, active voices, heap, stacks and underruns rather than generation time alone.
- [ ] Two Harmonic voices are guaranteed within budget; four are enabled only if measurements satisfy the agreed average/worst-case targets.
- [ ] The user can select supported voice limits and quality profiles through explicit configuration and browser controls.
- [ ] Lowering the active limit transitions excess voices through click-free release rather than abruptly changing the sound.
- [ ] No silent sample-rate, FX allocation or voice-limit adaptation occurs under transient load.
- [ ] The selected Balanced Space limit and any Wide Harmony/Deep Space options are documented with their measured resource trade-offs.
