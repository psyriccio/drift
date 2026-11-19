# 02: Perform macro knobs and Master fader

**What to build:** A performer shapes Density, Motion, Tension, Space, Dirt and Chaos through six large instrument knobs and controls output through one Master Volume fader in the persistent transport. The shared Knob and Fader primitives established by this workflow provide precise pointer, touch, keyboard and exact-entry interaction for later workspaces without changing any firmware value or parameter mapping.

**Blocked by:** 01 — Full-page UI test seam and workspace shell.

**Status:** ready-for-agent

- [ ] Reusable Knob and Fader controls expose consistent large, medium and compact presentations, accessible names, ranges, current values, formatted value text and disabled state.
- [ ] All six performance macros use large knobs with visible values and an unambiguous neutral midpoint; neutral and non-neutral summary states remain accurate.
- [ ] Master Volume has one authoritative fader in the persistent transport, and the former duplicate Master editors and their independent edit state are removed.
- [ ] Existing Master peak diagnostics drive a visible peak indication without adding a protocol field or implying unsupported loudness measurements.
- [ ] Vertical pointer drag, fine-adjust drag, ordinary/fine keyboard changes and standard range-extreme navigation work for representative knobs and the fader.
- [ ] Activating a displayed value opens exact numeric entry; Enter commits validated input, Escape cancels and invalid/out-of-range values produce no device command.
- [ ] Reset restores each macro's declared neutral value and Master Volume's declared default rather than assuming every default is geometric centre.
- [ ] Mouse-wheel adjustment is limited to focused or actively engaged controls and does not hijack ordinary page scrolling.
- [ ] Pointer capture, touch drag suppression, pointer cancellation and lost-pointer handling cannot leave a control stuck in a drag state.
- [ ] Incoming STATE updates do not overwrite focused, dragging or exact-entry sessions, and external updates render correctly once editing ends.
- [ ] Disabled controls reject pointer, touch, wheel, keyboard and exact-entry interaction both visually and programmatically.
- [ ] Full-page tests exercise the public controls and assert displayed values plus outgoing macro and Master parameter operations at the mocked transport boundary.
- [ ] Existing macro ranges, neutral mapping, Master mapping and protocol semantics remain unchanged.
