# 23: Factory scenes and configurable autonomous boot

**What to build:** A new user can explore four contrasting read-only Factory scenes, copy them for editing, and use DRIFT as an autonomous instrument that restores and optionally starts its last active Scene after power-on.

**Blocked by:** 22 — Seeded generative variation and locks.

**Status:** done

- [x] Slow Field demonstrates tonal drone, long envelopes, airy Texture and sparse harmonic movement.
- [x] Shortwave Garden demonstrates resonant noise, radio/static, modal pings and controlled instability.
- [x] Rust Mechanics demonstrates broken IDM rhythm, metallic/noise percussion, ratchets, microtiming and higher Dirt/Tension.
- [x] Falling Orbits demonstrates harmonic ratios, polyrhythm, tonal Modal percussion, generative fills and large spatial tails.
- [x] Factory content is read-only and can be copied into any user slot without consuming factory storage or altering the original.
- [x] Power-on restores the last active Scene and resumes transport only when it had been playing and automatic start is enabled.
- [x] The BOOT button provides reliable short-press Play/Stop, while seed lock behaviour and autonomous settings persist across restarts.

**Evidence:** four factory builders in `firmware/src/audio/factory_scenes.c` cover drone, noise, IDM and polyrhythmic modal styles; all validate and round-trip through `scene_store_pack`/`unpack`, and rebuilding after a copy leaves the source unchanged. Protocol v20 adds `0x2c` SCENE_FACTORY_LOAD, `0x2d` SCENE_FACTORY_COPY, `0x0f00` AUTOSTART and state flag `0x40`. Autosave still restores the last active Scene; when autostart is disabled the restored Scene is forced stopped. The setting survives NVS. GPIO0 (S3) / GPIO9 (C3) short presses queue Play or Stop after a 30-1000 ms debounce. Host `factory_scenes` passes; browser factory and autostart tests pass; ESP32-S3 and ESP32-C3 builds succeed. Physical button feel and power-cycle confirmation remain ticket 25 bench work.
