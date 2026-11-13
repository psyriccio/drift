# 08: First editable Harmonic sequencer lane

**What to build:** A user can edit and play a Harmonic pattern with single notes or chords, independent lane length and musical timing, while the browser provides a clear step-editing workflow.

**Blocked by:** 07 — Harmonic field: scales, ratios and dissonance.

**Status:** ready-for-agent

- [ ] One Harmonic lane plays single-note and chord events through the existing voice allocator.
- [ ] The lane supports lengths from 1 to 64 steps, independent tempo division and playback direction.
- [ ] The browser can create, edit, audition and clear steps and chords without requiring firmware-specific manual data handling.
- [ ] Live edits apply at defined musical boundaries without corrupting queued events or resetting the global audio-clock phase.
- [ ] Pattern events retain sample-offset timing and interact correctly with Poly, Mono and Drone modes.
- [ ] Host tests cover every lane length, chord allocation, direction changes, live edits and long-running non-integer tempo divisions.
- [ ] The pattern representation is extensible to independent Texture and Percussion lanes and later A/B/C/D variations.
