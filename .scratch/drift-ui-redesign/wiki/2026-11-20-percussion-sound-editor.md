# Percussion Sound editor

Date: 2026-11-20. Durable decisions from ticket 06 of the DRIFT UI
redesign (spec: [../spec.md](../spec.md)). Production remains a
dependency-free single HTML document (`web/index.html`), no build step,
English UI, no firmware/protocol/schema/parameter-id/range changes.

## Ticket 06 — Percussion subview in Sound (this commit)

- **Subview structure.** The Sound workspace gained its third subview:
  one container `.control.sound-subview` with id `sound-percussion`,
  holding two `.sound-group` sections — Voices (four-voice selector +
  one detailed editor) and Note map / choke (the compact overview). The
  shell move map now moves the whole subview by a single anchor
  (`sound-percussion`); the old `percActivity` anchor is gone from the
  moves map but the output itself stays in the subview head. `#percVoices`
  remains the detailed-editor host id, now inside the subview.
- **One editor, four voices.** The four expanded twelve-control voice
  cards are replaced by a P1–P4 selector (`#percVoiceSelector` buttons,
  `aria-pressed` for selection) and exactly one detailed editor that is
  rebuilt for the selected voice. Per-voice values live in a
  `percussionVoiceCache` initialized from `Core.PERCUSSION_DEFAULTS` and
  updated by every STATE render, so switching voices preserves
  independent values and the selected-voice context; switching sends no
  transport, lane or connection command and cannot alter the Sequencer
  lane selection. Voice activity is shown on the selector buttons
  (text "idle"/"active" plus a class), so all four indicators stay
  visible without expanding any editor.
- **Model-specific safe ranges.** The Tune knob's range adapts to the
  selected voice's model using the firmware's own per-model clamps
  (`firmware/src/audio/percussion.c`): Pulse 20–200 Hz, Noise 80–8000,
  Metal 400–12000, Modal 40–4000. Changing the Model select rebuilds
  the editor so the new range (and the clamped display of the current
  tune) applies immediately; STATE-triggered external model changes
  rebuild too. The device clamps identically, so wire behaviour is
  unchanged — the UI just can no longer offer values the device would
  clamp away. Decay keeps the uniform 20–3000 ms safe range. Both knobs
  use step 1 so the device's arbitrary u16 hertz/millisecond STATE
  values display exactly (the old inputs' step 10 was presentation only
  and never rounded the sent value).
- **Control choices.** Knobs: Tune (Hz), Decay (ms), Tone, Dirt,
  Inharmonicity, Pan (bipolar, "Center"/"L n%"/"R n%", neutral mark).
  Faders: Level and FX send. Selects: Model (Pulse/Noise/Metal/Modal)
  and per-voice Choke. Number fields: the four MIDI notes. Button:
  Audition. Double-click reset restores each voice's factory default
  (level reset is the default's percent form).
- **Wire conversions unchanged.** Tune/decay send real units verbatim,
  level/fx/pan keep the `Math.round(percent * 32767 / 100)` mapping,
  note/choke/model send their raw values, all on the existing
  `Core.percussionParam(voice, field)` identifiers. Continuous knob
  sends use the standard debounced `sendParam` with per-voice keys
  (`percTune0`…) so drags do not flood the transport and a pending send
  survives a voice switch; the emitted operations are identical to the
  old immediate change handlers.
- **Audition.** The old per-card "Hit" button became one Audition
  button beside the selected voice. It keeps the existing one-shot
  `PERCUSSION_NOTE_ON` operation with velocity 110 and targets the
  selected voice's configured note (STATE- or user-edited). The old
  `|| 36` empty-input fallback is gone because the cached note is
  always a valid 0–127 integer.
- **Compact overview.** Note map / choke shows all four voices at once:
  per-voice MIDI note number fields (`percNote0..3`) and Off/Group 1/
  Group 2 choke selects (`percChoke0..3`), wired immediately as before,
  so external MIDI triggering and choke relationships stay readable
  without selecting each voice.
- **Session protection.** STATE renders every editor control through
  `setValueExternal` (focused/dragging/exact-entry protected) and the
  overview through `setIfIdle`; the per-voice caches behind
  non-selected voices update silently. An open exact entry or drag is
  discarded only when the editor is deliberately rebuilt by a voice or
  model switch, which is the same intent as clicking away.
- **Tests.** Eight new full-page tests cover the subview/selector/
  single-editor structure and control kinds, model defaults and model
  changes with the resulting Pulse range, all four model-specific tune
  ranges plus decay range, entry rejections, wire conversions for tone/
  dirt/inharmonicity/level/pan/fx (including signed pan formatting),
  overview note/choke edits and STATE updates, audition targeting and
  one-shot note-on plus selector activity, voice-switch independence
  with untouched lane/transport, and STATE session protection.
