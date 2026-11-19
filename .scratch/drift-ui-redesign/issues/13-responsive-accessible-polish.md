# 13: Responsive and accessible instrument polish

**What to build:** A user receives a coherent dark DRIFT instrument across wide desktop, tablet and phone screens, with predictable spacing, usable touch targets, accessible custom controls and no clipped or hidden primary workflows. This final integration pass verifies the complete application after all content migrations and removes any remaining superseded UI contracts.

**Blocked by:** 03 — Complete Perform experience; 04 — Harmonic Sound editor; 05 — Texture Sound editor; 06 — Percussion voice editor; 08 — Texture Step Inspector; 09 — Percussion Step Inspector; 10 — FX & Modulation workspace; 11 — Scene browser and archive workflows; 12 — Diagnostics and maintenance workspace.

**Status:** ready-for-agent

- [ ] The desktop application uses a wide workspace up to the agreed 1440–1600 px editing range without squeezing primary content into the former narrow column.
- [ ] Parameter layouts use predictable grid tracks and named control sizes rather than arbitrary mixed-control wrapping.
- [ ] Typography, 8 px-based spacing, labels, values, borders, shadows and restrained engine/group accents form a consistent visual hierarchy across all workspaces.
- [ ] Wide desktop, 1024 px, 768 px and approximately 390 px layouts have no page-level horizontal overflow, clipped values, overlapping controls or sticky-transport obstruction.
- [ ] Narrow layouts provide compact navigation, usable sticky transport, one primary content column and Step Inspectors below their grids.
- [ ] Vertical faders adapt to horizontal presentation where needed without changing values or keyboard/pointer semantics.
- [ ] Interactive hit areas are approximately 40–44 px where practical, including compact knobs, faders, step buttons, disclosures and navigation.
- [ ] Keyboard focus is visible, tab order follows the visual task, inactive workspaces are unfocusable and navigation exposes its selected state programmatically.
- [ ] Semantic headings and accessible names/value/range metadata cover every workspace and representative custom control variants.
- [ ] Reduced-motion preference is respected, and active, pending, neutral, warning, error and disabled states never rely on colour alone.
- [ ] Long-form help is consistently disclosed while critical errors, connection state and safety actions remain visible.
- [ ] A contract audit confirms every pre-redesign capability is reachable, Master Volume has one editor, all eight lanes use one selection model and no obsolete duplicate lane/Rhythm selectors remain.
- [ ] Automated full-page checks cover responsive overflow and accessibility behaviour, and reviewed screenshots cover every workspace and inspector type at desktop and narrow widths without brittle pixel-perfect goldens.
