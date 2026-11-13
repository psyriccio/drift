# 13: Four pattern variations

**What to build:** A performer can create and switch among four related A/B/C/D pattern variations, preserving independent lane content and enabling controlled changes during playback.

**Blocked by:** 12 — IDM rhythm vocabulary.

**Status:** done

- [x] Four variations store all eight lanes, including chords, rhythm settings, probability and modulation-lane data.
- [x] A user can select, edit and audition A/B/C/D independently in the browser.
- [x] Manual and externally triggered variation changes occur at defined musical boundaries without stuck notes or duplicate queued events.
- [x] Optional probabilistic switching uses bounded, explicitly seeded choices.
- [x] Editing one variation does not mutate another or the unrelated engine settings.
- [x] Host tests cover round-trip variation data, boundary switching, queued-event cleanup and deterministic probability.
- [x] The complete variation state is available through the public Scene snapshot contract required later.

## Implementation notes

- `firmware/src/audio/pattern_variation.*` owns four `pattern_variation_t` banks. Each bank stores all eight `sequencer_pattern_t` values, both `texture_pattern_t` values and all four `percussion_pattern_t` values. Chords, lengths, divisions, directions, probability, velocity variation, ratchets, swing, microtiming, Euclidean masks, seeds and every authored step travel with the variation. The public bank is the integration point for the later modulation-lane and complete Scene snapshot work.
- The active bank is the live pattern source. Lane parameters, step reads/writes, clears, Texture and Percussion data all address the active bank, so editing one variation cannot mutate another. Engine parameters, macros and FX remain outside the bank and are not changed by variation switching.
- Variation parameters are `0x0700` select, `0x0701` mode, `0x0702` switch probability and `0x0703` seed. The STATE payload keeps 576 bytes: the 40-byte delay block ends at 551 and a 24-byte variation block starts at offset 552 with active, requested, mode, probability, seed, decision count and switch count.
- While stopped, selection applies within one audio block. While playing, manual selection waits for the next bar downbeat. At the switch the firmware clears future old-variation `EVENT_SEQ_TICK` and `EVENT_SEQ_RATCHET` events, releases Harmonic lane notes, releases Texture lanes and Percussion voices, activates the new bank, restarts enabled patterns at the boundary and reloads Texture/Percussion step data. No stale notes or duplicate queued events survive into the new variation.
- Probability mode uses a seeded bounded choice once per bar. It always selects a variation different from the active one, chance 0 disables switching, and chance 100 switches every evaluated bar. Resetting the same seed and decision history reproduces the same target sequence.
- Host verification: 13 test executables pass. `test_variation.c` covers complete memcpy round trips, independent bank edits, manual boundary decisions, queued tick/ratchet cleanup and repeatable bounded probability. Protocol tests cover the new parameter ranges and schema-12 state block. Browser tests cover variation ids and decoded state.
- Hardware verification: HELLO reports protocol 12, firmware 0.14.0, schema 12 and 576 bytes. Stopped selection switched banks and preserved independent lane content; playing selection reported a pending target and applied it at the next bar. Probability 100 switched at a bar; manual mode and chance restored afterwards. Manual and probabilistic switching measured 1949-1978 us maximum with zero deadline misses and underruns. Firmware uses 23.5% RAM and 49.2% flash.
