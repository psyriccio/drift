# 06: Percussion voice editor

**What to build:** A percussion designer selects one of P1–P4 in Sound and edits that voice's complete model and mix without four expanded twelve-control cards. Audition follows the selected voice, and a compact mapping overview keeps external MIDI triggering and choke relationships understandable.

**Blocked by:** 02 — Perform macro knobs and Master fader.

**Status:** ready-for-agent

- [ ] Sound provides a Percussion subview with a four-voice selector and one detailed editor for the selected voice.
- [ ] Pulse, Noise, Metal and Modal model selection remains available with existing model values and defaults.
- [ ] Tune, Decay, Tone, Dirt, Inharmonicity, Level, Pan and FX Send are editable independently for every voice with suitable knobs, bipolar controls and faders.
- [ ] Tune and Decay preserve model-specific safe ranges and existing conversion behaviour.
- [ ] Audition targets the selected voice's configured MIDI note and existing Percussion note-on operation without changing one-shot semantics.
- [ ] A compact overview exposes all four editable MIDI note assignments and Off/Group 1/Group 2 choke settings.
- [ ] Voice activity indicators remain visible without requiring all detailed editors to be expanded.
- [ ] Switching voices preserves independent values, active-edit state and selected voice context without altering the selected Sequencer lane.
- [ ] Full-page tests cover all four voices, model-specific values, note/choke edits, Audition targeting and STATE rendering through the public UI and mock transport.
