# 02: Sample-accurate transport and event scheduler

**What to build:** A Serial user can start and stop an audible metronome and set its tempo. Musical events are scheduled against the audio sample clock with offsets inside render blocks, providing the timing foundation for later sequencer lanes and IDM events.

**Blocked by:** 01 — Stereo audio foundation.

**Status:** done

- [x] Play, Stop and tempo changes control an audible metronome through the public transport contract.
- [x] Internal events execute at sample offsets rather than being quantized to 128-frame block boundaries.
- [x] A rational tempo/phase accumulator preserves long-term timing without accumulating floating-point drift.
- [x] The sequencer schedules at least two render blocks ahead using a statically allocated event queue of approximately 256 entries.
- [x] Queue overflow coalesces or drops intermediate control events before high-priority musical events and is visible in diagnostics.
- [x] Host tests verify exact event timestamps, long-running tempo stability, queue bounds and representative intra-block offsets.
- [x] On-device listening confirms clean metronome clicks and click-free transport transitions.


**Implementation note (2026-11-13):** Complete. Verified 120 -> 240 BPM, stable Stop, clean metronome clicks and zero underruns/deadline misses on hardware. Covered by `tests/host/test_scheduler.c`.
