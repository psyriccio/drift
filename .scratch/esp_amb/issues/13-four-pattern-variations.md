# 13: Four pattern variations

**What to build:** A performer can create and switch among four related A/B/C/D pattern variations, preserving independent lane content and enabling controlled changes during playback.

**Blocked by:** 12 — IDM rhythm vocabulary.

**Status:** ready-for-agent

- [ ] Four variations store all eight lanes, including chords, rhythm settings, probability and modulation-lane data.
- [ ] A user can select, edit and audition A/B/C/D independently in the browser.
- [ ] Manual and externally triggered variation changes occur at defined musical boundaries without stuck notes or duplicate queued events.
- [ ] Optional probabilistic switching uses bounded, explicitly seeded choices.
- [ ] Editing one variation does not mutate another or the unrelated engine settings.
- [ ] Host tests cover round-trip variation data, boundary switching, queued-event cleanup and deterministic probability.
- [ ] The complete variation state is available through the public Scene snapshot contract required later.
