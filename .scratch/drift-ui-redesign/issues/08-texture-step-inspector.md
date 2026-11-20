# 08: Texture Step Inspector

**What to build:** A texture composer edits T1 and T2 through the unified Sequencer's shared Step Grid and one Texture Step Inspector. Every flag and step value remains available, while the duplicate independent Texture editors are retired only after equivalent behaviour and protocol encoding are proven.

**Blocked by:** 07 — Unified Sequencer shell and Harmonic lanes.

**Status:** done

- [x] T1 and T2 use the shared lane selection, common lane controls, Step Grid, Rhythm binding and retained per-lane selected step.
- [x] The Texture Step Inspector exposes Gate, Burst, Filter and S&H flags for the selected step.
- [x] Velocity, Cutoff, Resonance, Burst and Hold remain editable with suitable compact shared controls and their existing 0/1–127 ranges.
- [x] Flag-dependent values remain understandable and operable without changing the stored step model or hiding unrelated existing values destructively.
- [x] Empty steps, gate continuation, bursts, filter events and immediate sample-and-hold behaviour preserve their existing semantics.
- [x] Clear Step and Clear Lane operate on the selected Texture lane and step only.
- [x] Existing normalization, 16-step chunks, active A/B/C/D variation targeting and next-scheduled-step behaviour remain unchanged.
- [x] Superseded independent Texture step editors and duplicate selectors are removed after the shared inspector covers their complete behaviour.
- [x] Full-page tests cover both Texture lanes, every flag/value, retained selection, paging, clear operations and exact lane/step wire operations at the mock transport boundary.

## Comments

2026-11-20 (closeout): implementation shipped in `120179f` ("Add shared
Texture step inspector"). The acceptance criteria above are covered by the
automated suite (`node --test tests/web/*.test.mjs`, 122/122) and by the
decisions and evidence recorded in
[../wiki/2026-11-20-texture-step-inspector.md](../wiki/2026-11-20-texture-step-inspector.md).
Closed during the DRIFT UI redesign tracker closeout; the criteria keep their
original wording.
