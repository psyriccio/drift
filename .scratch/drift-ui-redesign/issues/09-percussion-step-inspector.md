# 09: Percussion Step Inspector

**What to build:** A rhythm composer edits P1–P4 through the unified Sequencer's shared Step Grid and one Percussion Step Inspector. Gate, accent, velocity and per-step offsets retain their complete behaviour while four separate lane editors disappear, leaving one consistent eight-lane editing model across all engines.

**Blocked by:** 07 — Unified Sequencer shell and Harmonic lanes.

**Status:** done

- [x] P1–P4 use the shared lane selection, common lane controls, Step Grid, Rhythm binding and retained per-lane selected step.
- [x] The Percussion Step Inspector exposes Gate, Accent, Velocity, Tune Offset, Decay Scale, Tone Offset and Dirt Offset for the selected step.
- [x] Compact shared controls preserve existing step ranges, default centre values and outgoing step-byte encoding.
- [x] One-shot Gate and Accent behaviour remains unchanged and is not confused with the selected voice Audition action in Sound.
- [x] Clear Step and Clear Lane operate only on the selected Percussion lane and step with deliberate destructive-action separation.
- [x] Existing normalization, 16-step chunks, active A/B/C/D variation targeting and scheduling behaviour remain unchanged.
- [x] Superseded independent Percussion lane editors and duplicate step selectors are removed after equivalent shared-editor behaviour is proven.
- [x] All eight lanes now share one selection model with the appropriate Harmonic, Texture or Percussion inspector and no legacy parallel Rhythm selection.
- [x] Full-page tests cover all four Percussion lanes, every flag/offset, retained selection, paging, clear operations and exact lane/step wire operations at the mock transport boundary.

## Comments

2026-11-20 (closeout): implementation shipped in `921a50c` ("Add shared
Percussion step inspector"). The acceptance criteria above are covered by the
automated suite (`node --test tests/web/*.test.mjs`, 122/122) and by the
decisions and evidence recorded in
[../wiki/2026-11-20-percussion-step-inspector.md](../wiki/2026-11-20-percussion-step-inspector.md).
Closed during the DRIFT UI redesign tracker closeout; the criteria keep their
original wording.
