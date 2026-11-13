# 06: Poly, Mono and Drone performance modes

**What to build:** A performer can use two guaranteed Harmonic voices for chords, expressive mono lines or a held drone, with predictable allocation, glide, sustain and release behaviour.

**Blocked by:** 05 — Harmonic timbre and resonant filtering.

**Status:** done

- [x] Poly mode allocates two independent voices with click-free Note On/Off and release.
- [x] Mono/Legato mode uses last-note priority and configurable glide up to approximately five seconds.
- [x] Drone mode holds selected notes or a harmonic set and transitions smoothly when pitches change.
- [x] Voice stealing prefers releasing voices, then quiet or old voices, and uses short fades rather than abrupt cuts.
- [x] CC64 sustain works in Poly and Mono without unlimited voice accumulation; CC123 releases active notes.
- [x] Browser controls expose performance mode and glide, while capacity configuration permits a later three/four-voice profile without changing the public model.
- [x] Host tests cover chords, note-order edge cases, stealing, sustain, release completion and click-free allocation.

**Implementation note (2026-11-13):** Complete in firmware 0.6.0 / protocol v4. Added a two-voice `harmonic_performer` layer with Poly, Mono/Legato and Drone modes, compile-time `HARMONIC_PERFORMER_CAPACITY`, last-note priority, 0–5000 ms pitch glide, latched drone notes with smooth replacement, CC64 sustain, CC123/CC120 panic, and voice stealing ordered by releasing, quiet, then old with an 8 ms fade before retrigger. STATE keeps its 160-byte size and adds performance mode, active/gate voice counts, capacity and glide. Browser and Serial expose mode/glide. Verification: 7 host test executables and 9 browser tests pass. Hardware steady-state: idle 3.8%, one Mono voice 20.6%, two-voice Poly 34.8%, worst two-voice effect combination 45.9% CPU with 1542 us maximum and zero underruns/deadline misses.
