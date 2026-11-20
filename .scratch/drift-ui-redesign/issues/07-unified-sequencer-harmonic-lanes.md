# 07: Unified Sequencer shell and Harmonic lanes

**What to build:** A composer selects any of the eight DRIFT lanes in one Sequencer workspace and sees only that lane instead of eight simultaneous Step Grids. H1 and H2 immediately gain a shared Harmonic Step Grid, chord inspector and colocated Rhythm/Euclidean editor; not-yet-migrated engines remain usable inside the same single-lane presentation.

**Blocked by:** 02 — Perform macro knobs and Master fader.

**Status:** done

- [x] One lane selector exposes Harmonic slots 0 and 7, Texture slots 1 and 2 and Percussion slots 3–6 with stable engine names and enabled/activity/position summaries.
- [x] Only the selected lane's editor is visible, and hidden lane controls cannot receive keyboard focus.
- [x] Common Enabled, Length, Division, Direction, playback Position and Clear Lane controls form one consistent lane shell.
- [x] H1 and H2 use one shared Harmonic Step Grid and one four-note chord Step Inspector with octave, velocity, audition, rest and Clear Step behaviour.
- [x] Selected step is retained independently per lane, and switching lanes does not alter transport or the active A/B/C/D variation.
- [x] Rhythm follows the same selected-lane state as the grid and inspector; no independent Rhythm lane selector can become out of sync.
- [x] Probability, velocity variation, ratchets, swing, signed microtiming, seed and seed randomization remain available for the selected lane.
- [x] Euclidean enable, mask and steps/pulses/rotation generation remain available in a progressive-disclosure group.
- [x] Harmonic note sorting/deduplication, rests, next-boundary editing, active-variation targeting and existing 16-step transfer chunks remain unchanged.
- [x] Patterns longer than 16 steps use deliberate 16-step pages or an equivalent contained overview without page-level horizontal overflow.
- [x] Texture and Percussion remain fully editable during migration through their existing engine-specific editors presented only for the selected lane.
- [x] Clear Lane is separated from routine edits and requires confirmation or an equally deliberate interaction.
- [x] Full-page tests verify all eight selections, H1/H2 wire identity, chord/rest editing, audition, Rhythm binding, retained steps, 16/64-step access, variation reloads and no stale-lane commands.

## Comments

2026-11-20 (closeout): implementation shipped in `ce3b103` ("Unify Sequencer
lane selection with shared Harmonic editor"). The acceptance criteria above
are covered by the automated suite (`node --test tests/web/*.test.mjs`,
122/122) and by the decisions and evidence recorded in
[../wiki/2026-11-20-unified-sequencer.md](../wiki/2026-11-20-unified-sequencer.md).
Closed during the DRIFT UI redesign tracker closeout; the criteria keep their
original wording.
