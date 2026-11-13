# 11: Metal and Modal percussion

**What to build:** The percussion palette expands to four simultaneous assignable voices with metallic hats and tonal modal pings, allowing a complete drum and melodic-percussion pattern in one scene.

**Blocked by:** 10 — Pulse and Noise percussion.

**Status:** done

- [x] Metal/Hat provides inharmonic components, HP/LP filtering, short/long envelopes and controlled dirt.
- [x] Modal/Ping uses a short excitation and three or four inharmonic resonant partials with tune, inharmonicity, damping and brightness.
- [x] The remaining two percussion lanes and voices bring the total to four independently assignable instances.
- [x] At least two choke groups support natural open/closed interactions and user-defined choking.
- [x] All four models share consistent velocity, pan, send and click-free retrigger semantics.
- [x] Browser and MIDI channel 10 expose every model with editable GM-like default note assignments.
- [x] Tests and listening cover mixed four-voice patterns, modal tuning, choke behaviour and worst-case dense triggers.

**Implementation note:** Firmware `0.11.0`, protocol `v9`, state schema 9 (320 bytes). The percussion engine now has four voices and models Pulse, Noise, Metal and Modal. Metal sums four inharmonic sine partials, adds a filtered noise transient and applies high-pass plus tone-controlled low-pass filtering. Modal excites four inharmonic band-pass resonators with a short noise burst. Both share tune, decay, tone and dirt plus new inharmonicity and choke-group fields. Choke groups 1 and 2 cut other voices in the same group over 5 ms; Metal voice 3 defaults to group 1. Four scheduler lanes use global slots 3-6. Default MIDI notes are 36 Pulse, 38 Noise, 42 Metal and 45 Modal. The browser exposes four voice cards with model/choke controls and four lane editors. Hardware: Metal note 42 and Modal note 45 trigger independently, a shared choke group silences the earlier voice, all four lanes at 1/32 and 300 BPM ran at 25.7% CPU, 747 us average and 2412 us maximum with zero deadline misses and underruns. Host: 11 test executables including expanded percussion coverage; browser: 12 tests. The four-model listening render is uild-host/percussion-preview.wav; subjective review remains a user step.
