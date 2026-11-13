# 06: Poly, Mono and Drone performance modes

**What to build:** A performer can use two guaranteed Harmonic voices for chords, expressive mono lines or a held drone, with predictable allocation, glide, sustain and release behaviour.

**Blocked by:** 05 — Harmonic timbre and resonant filtering.

**Status:** ready-for-agent

- [ ] Poly mode allocates two independent voices with click-free Note On/Off and release.
- [ ] Mono/Legato mode uses last-note priority and configurable glide up to approximately five seconds.
- [ ] Drone mode holds selected notes or a harmonic set and transitions smoothly when pitches change.
- [ ] Voice stealing prefers releasing voices, then quiet or old voices, and uses short fades rather than abrupt cuts.
- [ ] CC64 sustain works in Poly and Mono without unlimited voice accumulation; CC123 releases active notes.
- [ ] Browser controls expose performance mode and glide, while capacity configuration permits a later three/four-voice profile without changing the public model.
- [ ] Host tests cover chords, note-order edge cases, stealing, sustain, release completion and click-free allocation.
