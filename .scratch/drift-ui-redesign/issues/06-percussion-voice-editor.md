# 06: Percussion voice editor

**What to build:** A percussion designer selects one of P1–P4 in Sound and edits that voice's complete model and mix without four expanded twelve-control cards. Audition follows the selected voice, and a compact mapping overview keeps external MIDI triggering and choke relationships understandable.

**Blocked by:** 02 — Perform macro knobs and Master fader.

**Status:** done

- [x] Sound provides a Percussion subview with a four-voice selector and one detailed editor for the selected voice.
- [x] Pulse, Noise, Metal and Modal model selection remains available with existing model values and defaults.
- [x] Tune, Decay, Tone, Dirt, Inharmonicity, Level, Pan and FX Send are editable independently for every voice with suitable knobs, bipolar controls and faders.
- [x] Tune and Decay preserve model-specific safe ranges and existing conversion behaviour.
- [x] Audition targets the selected voice's configured MIDI note and existing Percussion note-on operation without changing one-shot semantics.
- [x] A compact overview exposes all four editable MIDI note assignments and Off/Group 1/Group 2 choke settings.
- [x] Voice activity indicators remain visible without requiring all detailed editors to be expanded.
- [x] Switching voices preserves independent values, active-edit state and selected voice context without altering the selected Sequencer lane.
- [x] Full-page tests cover all four voices, model-specific values, note/choke edits, Audition targeting and STATE rendering through the public UI and mock transport.

## Comments

2026-11-20 (closeout): implementation shipped in `15a5348` ("Add Percussion
Sound editor with voice selector and note map"). The acceptance criteria above
are covered by the automated suite (`node --test tests/web/*.test.mjs`,
122/122) and by the decisions and evidence recorded in
[../wiki/2026-11-20-percussion-sound-editor.md](../wiki/2026-11-20-percussion-sound-editor.md).
Closed during the DRIFT UI redesign tracker closeout; the criteria keep their
original wording.
