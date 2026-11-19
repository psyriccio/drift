# 08: Texture Step Inspector

**What to build:** A texture composer edits T1 and T2 through the unified Sequencer's shared Step Grid and one Texture Step Inspector. Every flag and step value remains available, while the duplicate independent Texture editors are retired only after equivalent behaviour and protocol encoding are proven.

**Blocked by:** 07 — Unified Sequencer shell and Harmonic lanes.

**Status:** ready-for-agent

- [ ] T1 and T2 use the shared lane selection, common lane controls, Step Grid, Rhythm binding and retained per-lane selected step.
- [ ] The Texture Step Inspector exposes Gate, Burst, Filter and S&H flags for the selected step.
- [ ] Velocity, Cutoff, Resonance, Burst and Hold remain editable with suitable compact shared controls and their existing 0/1–127 ranges.
- [ ] Flag-dependent values remain understandable and operable without changing the stored step model or hiding unrelated existing values destructively.
- [ ] Empty steps, gate continuation, bursts, filter events and immediate sample-and-hold behaviour preserve their existing semantics.
- [ ] Clear Step and Clear Lane operate on the selected Texture lane and step only.
- [ ] Existing normalization, 16-step chunks, active A/B/C/D variation targeting and next-scheduled-step behaviour remain unchanged.
- [ ] Superseded independent Texture step editors and duplicate selectors are removed after the shared inspector covers their complete behaviour.
- [ ] Full-page tests cover both Texture lanes, every flag/value, retained selection, paging, clear operations and exact lane/step wire operations at the mock transport boundary.
