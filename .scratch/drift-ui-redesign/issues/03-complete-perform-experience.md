# 03: Complete Perform experience

**What to build:** A performer can use Perform as the complete live surface: shape macros, switch variations, control Generative variation, play Harmonic notes with expressive controls, audition an explicitly selected Scene and operate transport/metronome without entering deep editors. Advanced variation and generation settings remain available through progressive disclosure instead of crowding the default view.

**Blocked by:** 02 — Perform macro knobs and Master fader.

**Status:** done

- [x] A/B/C/D selection is available in Perform with visually and programmatically distinct active and queued states.
- [x] Manual and Probability modes, switch chance, variation seed and Randomize Seed remain available in an advanced disclosure and retain bar-aligned switching semantics.
- [x] Generative variation shows an accurate compact seed/lock/evolve summary and an explicit Regenerate action without hiding the fact that regeneration is user-initiated.
- [x] Base seed, Lock Seed, note bounds, degree mask, density, maximum change, phrase bars, fill and global/per-lane locks remain available in the advanced Generative editor.
- [x] Harmonic note controls form a wide playable keyboard and preserve pointer-down/up release in Poly and Mono plus latch/unlatch behaviour in Drone.
- [x] Velocity, Glide and Pitch Bend are colocated with the keyboard, use appropriate shared controls and preserve all current ranges and behavioural semantics, including no new automatic bend return.
- [x] Poly/Mono/Drone selection and All Notes Off are available in Perform; All Notes Off remains clearly distinct from persistent Panic.
- [x] Tempo and Metronome controls are associated with transport rather than stranded at the bottom of the editor, and no duplicate competing Tempo editor remains.
- [x] Perform offers an explicit Factory/User Scene selection and load/audition shortcut with confirmed operation status and no unintended recall on selection alone.
- [x] The UI does not claim an authoritative current device-side Scene name when STATE has not supplied one.
- [x] Long macro, variation, Generative and Scene explanations become concise summaries with detailed help behind disclosures while errors and safety-critical statuses remain visible.
- [x] Full-page tests cover variation commands/status, every advanced Generative setting, note semantics, expressive controls, Scene audition, transport and metronome through visible UI and mock transport operations.

## Comments

2026-11-20 (closeout): implementation shipped in `277d6dc` ("Complete Perform
experience with keyboard, generative and scene controls"). The acceptance
criteria above are covered by the automated suite (`node --test
tests/web/*.test.mjs`, 122/122) and by the decisions and evidence recorded in
[../wiki/2026-11-20-perform-completion.md](../wiki/2026-11-20-perform-completion.md).
Closed during the DRIFT UI redesign tracker closeout; the criteria keep their
original wording.
