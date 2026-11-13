# 17: Six-macro Perform page

**What to build:** A performer can shape the complete instrument from one English Perform page using Density, Motion, Tension, Space, Dirt, Chaos and Master Volume, with equivalent global MIDI control.

**Blocked by:** 12 - IDM rhythm vocabulary; 16 - Modulation sources and eight-slot matrix.

**Status:** done

- [x] Density changes event activity without changing the hardware voice limit; Motion changes modulation/spatial movement without changing tempo.
- [x] Tension changes dissonance, drift, resonance and instability; Space changes sends, size, feedback and width without reallocating buffers.
- [x] Dirt changes drive, folding and roughness without changing the output ceiling; Chaos changes deviations rather than mean density.
- [x] Macros offset stored base parameters through musical curves, compose correctly with modulation and remain clamped to safe ranges.
- [x] Chaos at zero produces deterministic playback, and extreme combinations of every macro remain stable.
- [x] CC20-26 and the CC1 Motion alias match browser behaviour; the Perform workflow does not require downloading an entire Scene.
- [x] Browser and host tests verify macro semantics, MIDI parity, smoothing, base-parameter preservation and extreme settings.

**Evidence:** Six 0..127 macros with neutral 64, block-rate smoothing and stored-base preservation. Density deterministically gates events and adds bounded ratchets; Motion scales matrix depth and delay/reverb movement; Tension adds dissonance, pitch/filter drift, resonance and inharmonicity; Space opens sends, tail size, feedback, wet mix and width; Dirt adds drive, fold and Percussion dirt; Chaos scales probability deviations and suppresses autonomous variation at zero. Protocol v15/schema 15/1024 exposes `0x0c00..0x0c05` and six macro values at state offset 836. Browser Perform macro panel and CC20-25/CC1/CC26 mapping added. Host suite 17/17, browser 19/19, firmware RAM 31.6% / flash 50.9%. Hardware HELLO `(15,15,0,17,0,1024)`, defaults and high/low/neutral curves verified; all macros at 127 with a sustained Harmonic note ran at 61.3% CPU, 2465 us maximum, zero underruns and deadline misses.
