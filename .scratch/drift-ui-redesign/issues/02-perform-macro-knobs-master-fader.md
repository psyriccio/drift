# 02: Perform macro knobs and Master fader

**What to build:** A performer shapes Density, Motion, Tension, Space, Dirt and Chaos through six large instrument knobs and controls output through one Master Volume fader in the persistent transport. The shared Knob and Fader primitives established by this workflow provide precise pointer, touch, keyboard and exact-entry interaction for later workspaces without changing any firmware value or parameter mapping.

**Blocked by:** 01 — Full-page UI test seam and workspace shell.

**Status:** done

- [x] Reusable Knob and Fader controls expose consistent large, medium and compact presentations, accessible names, ranges, current values, formatted value text and disabled state.
- [x] All six performance macros use large knobs with visible values and an unambiguous neutral midpoint; neutral and non-neutral summary states remain accurate.
- [x] Master Volume has one authoritative fader in the persistent transport, and the former duplicate Master editors and their independent edit state are removed.
- [x] Existing Master peak diagnostics drive a visible peak indication without adding a protocol field or implying unsupported loudness measurements.
- [x] Vertical pointer drag, fine-adjust drag, ordinary/fine keyboard changes and standard range-extreme navigation work for representative knobs and the fader.
- [x] Activating a displayed value opens exact numeric entry; Enter commits validated input, Escape cancels and invalid/out-of-range values produce no device command.
- [x] Reset restores each macro's declared neutral value and Master Volume's declared default rather than assuming every default is geometric centre.
- [x] Mouse-wheel adjustment is limited to focused or actively engaged controls and does not hijack ordinary page scrolling.
- [x] Pointer capture, touch drag suppression, pointer cancellation and lost-pointer handling cannot leave a control stuck in a drag state.
- [x] Incoming STATE updates do not overwrite focused, dragging or exact-entry sessions, and external updates render correctly once editing ends.
- [x] Disabled controls reject pointer, touch, wheel, keyboard and exact-entry interaction both visually and programmatically.
- [x] Full-page tests exercise the public controls and assert displayed values plus outgoing macro and Master parameter operations at the mocked transport boundary.
- [x] Existing macro ranges, neutral mapping, Master mapping and protocol semantics remain unchanged.

## Comments

2026-11-20 (closeout): implementation shipped in `dd71517` ("Add Perform macro
knobs and master fader"). The acceptance criteria above are covered by the
automated suite (`node --test tests/web/*.test.mjs`, 122/122) and by the
decisions and evidence recorded in
[../wiki/2026-11-20-shell-and-control-primitives.md](../wiki/2026-11-20-shell-and-control-primitives.md).
Closed during the DRIFT UI redesign tracker closeout; the criteria keep their
original wording.
