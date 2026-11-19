# 07: Unified Sequencer shell and Harmonic lanes

**What to build:** A composer selects any of the eight DRIFT lanes in one Sequencer workspace and sees only that lane instead of eight simultaneous Step Grids. H1 and H2 immediately gain a shared Harmonic Step Grid, chord inspector and colocated Rhythm/Euclidean editor; not-yet-migrated engines remain usable inside the same single-lane presentation.

**Blocked by:** 02 — Perform macro knobs and Master fader.

**Status:** ready-for-agent

- [ ] One lane selector exposes Harmonic slots 0 and 7, Texture slots 1 and 2 and Percussion slots 3–6 with stable engine names and enabled/activity/position summaries.
- [ ] Only the selected lane's editor is visible, and hidden lane controls cannot receive keyboard focus.
- [ ] Common Enabled, Length, Division, Direction, playback Position and Clear Lane controls form one consistent lane shell.
- [ ] H1 and H2 use one shared Harmonic Step Grid and one four-note chord Step Inspector with octave, velocity, audition, rest and Clear Step behaviour.
- [ ] Selected step is retained independently per lane, and switching lanes does not alter transport or the active A/B/C/D variation.
- [ ] Rhythm follows the same selected-lane state as the grid and inspector; no independent Rhythm lane selector can become out of sync.
- [ ] Probability, velocity variation, ratchets, swing, signed microtiming, seed and seed randomization remain available for the selected lane.
- [ ] Euclidean enable, mask and steps/pulses/rotation generation remain available in a progressive-disclosure group.
- [ ] Harmonic note sorting/deduplication, rests, next-boundary editing, active-variation targeting and existing 16-step transfer chunks remain unchanged.
- [ ] Patterns longer than 16 steps use deliberate 16-step pages or an equivalent contained overview without page-level horizontal overflow.
- [ ] Texture and Percussion remain fully editable during migration through their existing engine-specific editors presented only for the selected lane.
- [ ] Clear Lane is separated from routine edits and requires confirmation or an equally deliberate interaction.
- [ ] Full-page tests verify all eight selections, H1/H2 wire identity, chord/rest editing, audition, Rhythm binding, retained steps, 16/64-step access, variation reloads and no stale-lane commands.
