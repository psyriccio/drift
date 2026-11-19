# 14: Documentation and DRIFT hardware acceptance

**What to build:** A user and maintainer receive updated English browser guidance and verified evidence that the redesigned UI works with the actual DRIFT instrument over both supported control links. Automated regression gates and real hardware smoke checks establish that the complete UI redesign changed presentation and interaction without changing audio, Scene or protocol behaviour.

**Blocked by:** 13 — Responsive and accessible instrument polish.

**Status:** ready-for-agent

- [ ] English browser documentation describes Perform, Sequencer, Sound, FX & Mod, Scenes and Diagnostics and identifies where former maintenance controls now live.
- [ ] Documentation explains knob/fader drag, fine adjustment, keyboard operation, exact entry, reset, wheel gating, touch behaviour and responsive transport without promising unsupported gestures.
- [ ] Existing protocol, firmware, STATE/Scene version and parameter-range documentation remains accurate and receives no unwarranted version bump.
- [ ] The complete existing browser/core suite passes, including literal DriftCore extraction, protocol framing, STATE, Scene codecs, Factory operations and transfer recovery.
- [ ] The complete new full-page UI suite passes across navigation, custom controls, all engine/inspector families, Scene workflows, diagnostics, responsive and accessibility acceptance criteria.
- [ ] The existing host regression suite passes; any unrelated failure is reported transparently rather than attributed to or hidden by the UI work.
- [ ] A real-browser smoke test reports no console/startup errors and confirms that VM-only core tests were not treated as DOM evidence.
- [ ] Physical DRIFT Web Bluetooth smoke covers connect, STATE, Play/Stop, macro/Master edits, note play/release, each lane inspector type, Factory load, User save/load and disconnect/reconnect.
- [ ] Physical DRIFT Web Serial smoke covers the equivalent core transport, state, performance, lane, Scene and reconnect workflows.
- [ ] Navigation and connection changes never stop audio, custom controls never send invalid values and the UI remains responsive while diagnostics update.
- [ ] Verification results and any hardware/browser limitations are recorded without marking unrelated release-candidate listening, subjective audio or long-soak gates as complete.
- [ ] The parent specification is not closed or rewritten as part of ticket publication or completion evidence.
