# DRIFT Perform-first browser UI redesign

Status: ready-for-agent

## Problem Statement

The DRIFT browser UI exposes almost the whole instrument in one long Perform panel while Live diagnostics permanently consumes a large share of the page width. A performer must scroll through Scene management, macros, variations, generative controls, eight lane editors, sound engines, FX, modulation, rhythm, transport details and logs instead of seeing a small set of performance controls. The main editor is consequently narrow, controls wrap unpredictably, related functions are far apart, and the page can contain hundreds of interactive elements at once.

The problem is structural rather than merely visual. Play and Stop are separated from Tempo and Metronome; Rhythm is separated from the lane it edits; eight Step Grids compete for attention even though only one lane is normally being edited; four Percussion voice editors are expanded simultaneously; long technical explanations remain visible; and Master Volume is duplicated. Most sound parameters are presented as number inputs or generic horizontal ranges, which makes the UI feel like a data-entry form rather than a musical instrument.

The user wants a complete redesign, not a small restyling. Perform must be the opening and primary experience, desktop must receive a spacious layout, touch and narrow screens must remain usable, and continuous parameters should use well-designed knobs and faders where appropriate. All existing DRIFT capabilities, connection behaviour, Scene safety and control-protocol semantics must remain intact.

## Solution

Reorganize the browser application into a Perform-first instrument with six clear workspaces: **Perform**, **Sequencer**, **Sound**, **FX & Mod**, **Scenes** and **Diagnostics**. A persistent application shell provides connection status, Play/Stop, Tempo, A/B/C/D variation state, one Master Volume fader and Panic. Workspace navigation changes the visible task area without replaying transport commands, reconnecting the device or rebuilding the control protocol.

Perform opens by default and contains the six performance macros as large knobs, variation controls, a compact Generative variation summary, the Harmonic note keyboard and expressive performance controls. Deep settings move into contextual editors rather than remaining permanently expanded.

Sequencer presents one selected lane at a time across the existing eight-lane model, with one Step Grid, one engine-specific Step Inspector and colocated Rhythm/Euclidean controls. Sound separates Harmonic, Texture and Percussion editing and shows one selected Percussion voice instead of four full editors. FX & Mod provides fader-based sends and mixes plus a compact modulation matrix. Scenes separates Factory, User, volatile Scene and archive operations. Diagnostics becomes an on-demand health and maintenance workspace rather than a permanent sidebar.

A reusable knob and fader system replaces suitable number and generic range inputs. Knobs support drag, fine adjustment, keyboard operation, exact value entry and reset to a defined default or neutral position. Faders represent levels, sends and mixes. Discrete identifiers and counts remain numeric fields, steppers, selects or segmented controls. Existing ranges, nonlinear mappings, parameter identifiers, Scene schemas and firmware behaviour do not change.

The visual system uses a wide adaptive workspace, consistent control grids, restrained dark instrument styling, clear typography, progressive help and accessible focus states. Desktop is the primary design target, with intentional tablet and phone adaptations rather than a single collapsed-column breakpoint.

## User Stories

1. As a performer, I want DRIFT to open directly into Perform, so that I can begin playing without navigating through technical editors.
2. As a performer, I want Play, Stop and Tempo available together, so that transport adjustments do not require a long scroll.
3. As a performer, I want the transport to remain visible while I work, so that I can stop playback from any workspace.
4. As a performer, I want one obvious Master Volume fader, so that I can control output without finding duplicate controls.
5. As a performer, I want Panic always accessible and visually distinct, so that I can recover quickly from unsafe sound or stuck voices.
6. As a performer, I want connection status visible without a large connection console, so that I know whether DRIFT is controllable without sacrificing workspace.
7. As a browser user, I want clear workspace navigation, so that performance, sequencing, sound design and maintenance do not compete on one page.
8. As a browser user, I want the active workspace clearly identified, so that I always know where I am.
9. As a performer, I want workspace changes to leave audio and transport untouched, so that navigation never interrupts a performance.
10. As a performer, I want six large knobs for Density, Motion, Tension, Space, Dirt and Chaos, so that the main musical controls are immediate and satisfying to use.
11. As a performer, I want macro neutral positions clearly marked, so that I can return to the authored Scene balance.
12. As a performer, I want macro values and non-neutral states visible at a glance, so that I can understand how the performance has been shaped.
13. As a performer, I want A/B/C/D variation selection in Perform, so that I can change arrangements without opening the sequencer.
14. As a performer, I want active and queued variation states visually distinct, so that I know what is playing and what will happen at the next bar.
15. As a composer, I want probability-based variation settings tucked into an expandable editor, so that advanced setup does not clutter normal performance.
16. As a generative performer, I want a compact seed/lock/evolve summary and an explicit Regenerate action, so that I can control variation without exposing every bound at once.
17. As a generative composer, I want note bounds, degree masks, density, fill, phrase and per-lane locks in a dedicated editor, so that deep configuration remains available when needed.
18. As a harmonic performer, I want a wide note keyboard in Perform, so that notes are easy to find and play.
19. As a harmonic performer, I want existing Poly, Mono/Legato and Drone note behaviour preserved, so that the redesign does not change how the instrument responds.
20. As a harmonic performer, I want Velocity, Glide and Pitch Bend near the keyboard, so that expressive controls form one coherent playing area.
21. As a performer, I want All Notes Off to remain distinct from Panic, so that I can choose normal release or full recovery deliberately.
22. As a preset user, I want an explicit Scene selection and load shortcut in Perform, so that I can audition material without accidentally recalling it.
23. As a performer, I want confirmed Scene operation status near the relevant action, so that I know whether a load or save succeeded.
24. As a sound designer, I want continuous timbre parameters presented as knobs, so that editing resembles operating an instrument rather than filling in a form.
25. As a sound designer, I want Cutoff, Resonance, Pulse Width, Drive, Fold, Dissonance and Drift available as knobs, so that related sound-shaping controls have consistent interaction.
26. As a sound designer, I want envelope stages grouped as compact knobs, so that amplitude and filter contours can be compared visually.
27. As a sound designer, I want oscillator tuning controls with appropriate coarse, fine and discrete behaviour, so that interval editing remains precise.
28. As a modulation designer, I want signed Amount, Pan and Filter Envelope Amount to use bipolar knobs with a clear centre, so that polarity and zero are unambiguous.
29. As a rhythm composer, I want Probability, Swing and other suitable continuous rhythm parameters available as knobs, so that musical adjustments do not require typing every value.
30. As a step editor, I want suitable per-step continuous values available through compact knobs, so that detailed editing retains the same control language as sound design.
31. As a mixer, I want Master, layer levels, sends and wet mixes represented as faders, so that gain relationships are visually obvious.
32. As a mixer, I want vertical faders on spacious desktop layouts and horizontal faders where narrow layouts require them, so that the same values remain usable at every size.
33. As a performer, I want a Master peak indication driven by existing diagnostics, so that output activity is visible without adding a new metering protocol.
34. As a knob user, I want vertical drag to change values predictably, so that I can make smooth adjustments.
35. As a knob user, I want a fine-adjust modifier, so that I can make small changes within wide frequency and time ranges.
36. As a keyboard user, I want arrow keys and a fine-adjust modifier to operate knobs and faders, so that pointer input is never mandatory.
37. As a precise editor, I want to activate the displayed value for exact numeric entry, so that I can enter a known value without abandoning the knob or fader workflow.
38. As a precise editor, I want exact entry validated against the existing parameter range and step, so that custom controls cannot send invalid values.
39. As a sound designer, I want a deliberate reset gesture for a documented default or neutral value, so that I can recover a useful starting point quickly.
40. As a browser user, I want mouse-wheel adjustment only when the control is focused or actively engaged, so that ordinary page scrolling is not hijacked.
41. As a touch user, I want vertical knob and fader drags that do not accidentally scroll the page, so that touch adjustment is reliable.
42. As a touch user, I want sufficiently large hit targets around compact controls, so that dense editors remain operable.
43. As a user, I want visible values and units such as milliseconds, hertz, semitones, cents and percent, so that knob position never hides the actual setting.
44. As a user, I want logarithmic or nonlinear controls to preserve their existing musical mappings, so that the redesign changes presentation rather than sound.
45. As a user, I want disabled, focused, hovered, dragged and externally updated states to be visually distinct, so that control state is never ambiguous.
46. As a user, I want live state updates not to overwrite a control while I am editing it, so that diagnostics polling does not fight my input.
47. As a composer, I want one lane selector for both Harmonic lanes, both Texture lanes and four Percussion lanes, so that the complete eight-lane instrument is easy to navigate.
48. As a composer, I want only the selected lane's Step Grid visible, so that seven unrelated grids do not consume the screen.
49. As a composer, I want lane enable, length, division, direction, position and clear actions grouped together, so that lane-level editing has one consistent home.
50. As a composer, I want each lane's enabled/activity and playback position summarized in the selector, so that I can find active material quickly.
51. As a pattern editor, I want 64-step patterns divided into readable 16-step pages or an equivalent deliberate overview, so that long patterns do not produce accidental page-wide overflow.
52. As a pattern editor, I want my selected step retained per lane when switching lanes, so that comparisons do not lose editing context.
53. As a Harmonic pattern editor, I want a Step Inspector with four-note chord editing, octave, velocity and audition, so that all chord operations stay together.
54. As a Texture pattern editor, I want Gate, Burst, Filter and S&H flags with their associated step values in one Step Inspector, so that texture events are readable and editable.
55. As a Percussion pattern editor, I want Gate, Accent, velocity and the four offsets in one Step Inspector, so that one-shot editing does not require separate screens.
56. As a rhythm composer, I want Rhythm controls to follow the selected lane, so that there is no second lane selector that can become out of sync.
57. As an IDM composer, I want probability, velocity variation, ratchets, swing, microtiming and seed beside the selected lane, so that rhythm editing is contextual.
58. As an IDM composer, I want Euclidean controls in a progressive-disclosure group, so that mask generation is available without dominating every lane.
59. As a pattern editor, I want destructive Clear Lane and clearing actions separated from routine edits, so that accidental pattern loss is less likely.
60. As a variation editor, I want lane edits to continue targeting the active A/B/C/D variation, so that the redesign preserves arrangement semantics.
61. As a sound designer, I want Harmonic, Texture and Percussion subviews within Sound, so that each engine receives adequate space.
62. As a harmonic sound designer, I want Voice/Field, Oscillators, Amp, Filter, Character/Drift and Output grouped logically, so that I can follow the signal path.
63. As a texture designer, I want source colour, filtering/routing, dust, slow AM and output controls grouped logically, so that texture design no longer competes with lane editing.
64. As a percussion designer, I want to select one of four voices for detailed editing, so that forty-eight voice controls are not expanded at once.
65. As a percussion designer, I want model, tune, decay, tone, dirt, inharmonicity, level, pan and FX send for the selected voice, so that no existing sound parameter is lost.
66. As a percussion designer, I want Audition beside the selected voice, so that I can hear edits immediately.
67. As a MIDI user, I want a compact overview of Percussion note mappings and choke groups, so that external triggering remains understandable.
68. As a spatial sound designer, I want Delay and Reverb presented as focused processor panels, so that their parameters are easy to compare.
69. As a mixer, I want Harmonic, Texture and Percussion sends plus wet mixes presented as faders, so that spatial balance is fast to adjust.
70. As a modulation designer, I want Delay/Reverb movement settings grouped separately from core time, size, feedback, damping and mix, so that advanced modulation is discoverable but not dominant.
71. As a modulation designer, I want eight routes shown as compact source-to-destination rows with signed amount and polarity, so that the matrix is scannable.
72. As a modulation designer, I want LFO, Random Walk, S&H and MIDI CC sources grouped into collapsible sections, so that source setup does not overwhelm routing.
73. As a modulation designer, I want current source values shown as read-only feedback rather than editable fields, so that live modulation remains observable without implying the wrong action.
74. As a preset user, I want the 54 Factory scenes grouped as Original, Ambient/Drone, IDM and Dub with search, so that I can find suitable material quickly.
75. As a preset user, I want eight User slots with occupied state and explicit Save/Load actions, so that persistent Scene management is clear.
76. As a preset designer, I want volatile Save/Recall separated from persistent slots and Factory scenes, so that RAM, flash and read-only sources are not confused.
77. As a preset designer, I want JSON Download/Import in an archive area, so that file operations do not clutter performance controls.
78. As a preset user, I want Copy to Slot to show its destination explicitly, so that a Factory scene cannot be copied to an unintended slot.
79. As a hardware user, I want Resume last scene on power-on grouped with Scene/startup settings, so that this persistent option is easy to locate.
80. As a preset user, I want success, failure and interrupted-transfer messages beside the relevant Scene operation, so that existing atomic safety is understandable.
81. As a maintainer, I want Diagnostics to open with health, CPU/render timing, fault counters, audio and memory summaries, so that urgent information is visible first.
82. As a maintainer, I want the complete diagnostic values available under an advanced disclosure, so that deep inspection does not permanently narrow the instrument editor.
83. As a maintainer, I want Diagnostic Tone, Refresh State and the log in Diagnostics, so that maintenance functions have one consistent home.
84. As a desktop user, I want the application to use the available wide display, so that the main workspace is not squeezed into a narrow column.
85. As a tablet or phone user, I want an intentional compact navigation and transport layout, so that mobile use is more than a collapsed desktop grid.
86. As a responsive browser user, I want no page-level horizontal overflow, so that wide editors do not make the whole interface difficult to pan.
87. As a keyboard user, I want visible focus, logical tab order and hidden workspaces removed from keyboard navigation, so that the whole UI remains operable without a pointer.
88. As a screen-reader user, I want semantic headings, named workspaces and controls exposing their current values and ranges, so that custom knobs and faders remain understandable.
89. As a user with visual sensitivity, I want readable contrast and restrained motion with reduced-motion support, so that the instrument styling does not impair usability.
90. As a new user, I want concise labels with longer technical help behind information disclosures, so that I can learn without permanent walls of text.
91. As a user, I want all UI text to remain English, so that terminology stays consistent with the existing DRIFT documentation and protocol reference.
92. As a maintainer, I want reusable knob, fader, field, stepper and disclosure primitives, so that future parameters do not introduce new one-off interaction code.
93. As a maintainer, I want the browser application to remain dependency-free at runtime and require no frontend build, so that the existing simple serving workflow remains valid.
94. As a maintainer, I want the existing DriftCore extraction and protocol test contract preserved, so that the UI redesign cannot silently break the established browser/core suite.
95. As a release tester, I want automated full-page UI tests backed by a mock control transport plus real BLE/Serial smoke checks, so that visual refactoring and actual device workflows are both verified.

## Implementation Decisions

### 1. Scope and compatibility

- This is a complete browser UI redesign with no firmware, DSP, control protocol, STATE schema, Scene schema, opcode, parameter identifier or parameter-range changes.
- Every existing browser capability remains reachable: Web Bluetooth, Web Serial, reconnect/disconnect, transport, notes, both Harmonic lanes, both Texture lanes, four Percussion voices/lanes, all rhythm fields, A/B/C/D variations, Generative variation, all engine parameters, Delay, Reverb, modulation, macros, quality profile, volatile Scene, User slots, Factory scenes, JSON archive, autostart, diagnostics, tone and log.
- Existing connection lifecycle guarantees remain unchanged: navigation, connection, disconnection and reconnection never implicitly send Stop.
- Existing Scene validation, atomic recall, chunked transfer, integrity checking, failure reporting and occupied-slot behaviour remain unchanged.
- All user-facing copy remains English. The application remains a dependency-free, single-document runtime with no framework or build step. Test-only tooling does not change that deployment contract.
- The existing dependency-free DriftCore block and its literal extraction identity remain intact. DOM-dependent code stays outside that block so the existing VM-based core tests require no browser globals.

### 2. Application shell and navigation

- Perform is the initial workspace. The other top-level workspaces are Sequencer, Sound, FX & Mod, Scenes and Diagnostics.
- A persistent header contains DRIFT identity and compact connection controls/status. A persistent transport bar contains Play, Stop, Tempo, A/B/C/D state, the single Master Volume editor and Panic.
- The transport bar is sticky on desktop and compact/sticky on narrow screens. Its responsive variant prioritizes Play/Stop, Tempo, Master and Panic without covering page content.
- Workspace navigation changes visibility only. It does not send transport, Scene or connection commands and does not download a Scene.
- Existing control nodes are moved rather than cloned during shell construction. Once references and listeners are installed, nodes are not replaced merely to change layout.
- Inactive workspaces are hidden from both display and keyboard/accessibility navigation. Navigation never moves focus unexpectedly; when navigation itself has focus, the selected workspace has a clear accessible current state.
- View selection is local UI state and is not added to the Scene or firmware. Deep links, route history and persisted last-workspace state are not required.

### 3. Workspace composition

- **Perform:** large six-macro knob grid; active/queued variations; compact Generative status with Regenerate and an advanced editor; Harmonic keyboard; Velocity, Glide and Pitch Bend; Poly/Mono/Drone; All Notes Off; explicit Scene audition shortcut and confirmed operation status. Tempo and Metronome are associated with transport rather than the bottom of the editor.
- **Sequencer:** one eight-lane selector, common lane controls, one Step Grid, one engine-specific Step Inspector and the selected lane's Rhythm/Euclidean editor. Lane slots and engine identities remain the existing Harmonic 0/7, Texture 1/2 and Percussion 3–6 model.
- **Sound:** Harmonic, Texture and Percussion subviews. Harmonic follows Voice/Field, Oscillators, Amp, Filter, Character/Drift and Output groups. Texture follows source, filter/routing, dust, slow AM and output groups. Percussion shows a four-voice selector, one detailed voice editor, Audition and a compact note/choke overview.
- **FX & Mod:** Delay and Reverb processor panels; fader-based layer sends and wet mixes; separate Movement groups; compact eight-route matrix; collapsible LFO, Random Walk, S&H and MIDI CC source groups; read-only live modulation feedback.
- **Scenes:** separate Factory browser, eight User slots, volatile Scene actions and Archive/Startup settings. Factory groups and search share one selection model. Copy to Slot always names the selected destination. Full technical persistence explanations move into help disclosures.
- **Diagnostics:** health and fault summaries first; complete Harmonic, Transport, Sequencer, Texture, Percussion, FX, Master, clock, memory/task and counter details under Advanced; Diagnostic Tone, Refresh State and log live here rather than in Perform.

### 4. Shared control system

- Introduce reusable **Knob** and **Fader** control primitives with large, medium and compact presentation sizes, plus consistent Field, Number Field, Stepper, Select, Segmented Control, Toggle and Disclosure styling.
- Knobs are the default for suitable continuous performance, sound-design, modulation and per-step parameters. Faders are the default for Master Volume, layer levels, oscillator levels where useful, sends and wet mixes.
- Bipolar controls have a centre mark and signed formatting. Macro controls expose the existing neutral midpoint. Frequency, tuning and time controls retain their existing linear, logarithmic or envelope mappings rather than applying a new generic curve.
- Number Fields remain for BPM, 32-bit seeds, MIDI note numbers, note/register bounds and other exact identifiers. Steppers replace freeform input for small discrete counts such as voices, taps, ratchets, phrase bars, maximum change and Euclidean steps/pulses/rotation. Categorical values remain Selects or segmented controls. Binary states remain Toggles.
- Master Volume has one authoritative editor in the persistent shell. The previous duplicate Master editors are removed through a deliberate UI-state refactor rather than leaving hidden duplicate controls.
- Shared controls expose standard accessible names, minimum, maximum, current value and formatted value text. Their visual arc, pointer or fader handle is supplementary to the accessible value, not the only representation.

### 5. Knob and fader interaction

- Primary pointer interaction is vertical drag. Horizontal drag may be supported as an equivalent convenience, but no parameter depends on it.
- A fine-adjust modifier reduces pointer and keyboard increments. Keyboard arrows perform ordinary changes; combined modifier keys perform fine changes; range extremes remain reachable through standard keyboard conventions.
- Activating the formatted value opens exact numeric entry. Enter commits validated input and Escape cancels it. Validation uses the existing range, step and mapping before any control message is sent.
- Double-click or an equivalent explicit reset action restores the declared default or neutral value. The reset value is defined per parameter and is not guessed from the knob's geometric centre.
- Mouse-wheel changes are accepted only for a focused or actively engaged control. Ordinary page wheel/touch scrolling remains available elsewhere.
- Active pointer gestures capture the pointer and suppress conflicting page scrolling only for the engaged control. Cancel/lost-pointer handling ends the gesture cleanly without leaving a drag state behind.
- Pitch Bend and all note controls preserve their current behavioural semantics; the redesign does not introduce new spring-return, note-latch or release rules.
- Incoming STATE updates continue to respect focused, dragging and exact-entry sessions. Rendering never replaces the user's in-progress edit with a polled value.
- Disabled controls do not accept pointer, wheel, keyboard or exact-entry interaction and expose the same disabled state visually and programmatically.

### 6. Unified Sequencer state

- One selected-lane state drives the lane selector, common controls, Step Grid, Step Inspector and Rhythm editor. The previous independent Rhythm lane selection is removed so the views cannot disagree.
- The selected step is remembered independently for each lane. Changing lanes swaps the editor model without changing the active A/B/C/D variation or transport.
- Harmonic, Texture and Percussion inspectors reuse the same lane/step selection shell but preserve their engine-specific step structures and wire encodings.
- Existing 16-step transfer chunks, normalization, note sorting/deduplication, probability streams, ratchets, swing, signed microtiming, Euclidean masks and next-boundary edit behaviour are preserved.
- Step Grids use deliberate 16-step pages or an equivalent contained overview for lengths above 16. Horizontal overflow, if used inside a grid, never becomes page-level overflow.
- Current-playback highlighting updates in place. Lane switching or variation changes request the relevant existing lane data through the current protocol; the redesign does not introduce a whole-Scene download for ordinary performance or editing.
- Clear Step and Clear Lane remain explicit. Clear Lane is visually separated from high-frequency editing and receives an appropriate confirmation or equally deliberate interaction.

### 7. Layout, responsive behaviour and accessibility

- The desktop workspace uses the available width up to a wide reading/editing maximum in the 1440–1600 px range. Diagnostics no longer reserves a permanent right column.
- Parameter layouts use CSS Grid with named control-size classes and predictable tracks. The old pattern of mixing checkboxes, numbers, selects and full-width ranges in one wrapping flex row is removed.
- A small spacing scale based on 8 px, three clear heading levels, restrained borders/shadows and consistent label/value alignment replace the current repeated flat control sections.
- Long technical hints become short summaries plus native information disclosures. Critical errors and safety information remain visible and are not hidden merely to reduce text.
- Desktop, tablet and phone layouts are checked at representative wide, medium and narrow sizes. Breakpoints follow available content width rather than device names alone.
- Narrow layouts use one primary content column, compact navigation and Step Inspectors below their grids. Vertical faders may become horizontal; essential controls do not shrink below usable targets.
- Interactive targets are approximately 40–44 px where practical, including the hit area around compact knobs. Focus-visible styling, semantic headings, labels, keyboard order, screen-reader value text and reduced-motion support are acceptance requirements.
- Hidden panels cannot receive focus. Custom controls do not use colour alone for active, pending, warning, error, bipolar-centre or disabled states.

### 8. Status, documentation and delivery

- UI status reflects actual commands, acknowledgements and STATE. The UI must not claim an authoritative device-side Factory/User Scene name when the protocol has not supplied one; selectors and last-confirmed operation messages must not be presented as verified current-scene identity.
- Browser documentation is updated to describe the six workspaces, knob/fader gestures, exact entry, responsive behaviour and the new location of maintenance controls. Existing protocol and firmware documentation remains accurate without version bumps.
- Delivery may proceed in vertical slices: shell/navigation and design tokens; Perform; shared controls; unified Sequencer; Sound; FX & Mod; Scenes; Diagnostics; responsive/accessibility and final verification. Each slice keeps the page bootable and all existing capabilities reachable.

## Testing Decisions

### 1. Primary test seam

- Use one new high-level seam: **the complete browser application loaded in a real DOM/browser harness with only the external control transport mocked**. Drive visible navigation and controls, inject STATE and acknowledgements, and assert both user-visible results and outgoing protocol operations at the existing transport boundary.
- This seam covers the page boot process, DOM registry, workspace navigation, accessible custom controls, state rendering and protocol-visible user workflows together. It avoids separate low-level tests for every view or private knob helper.
- Reuse the existing mock-transport concepts, deterministic STATE fixtures and frame/state codecs from the current browser/core tests. The existing DriftCore VM seam remains in place for protocol and Scene regression coverage; it is not replaced by DOM tests.
- Browser automation and any DOM support are test-only dependencies. Production runtime remains dependency-free and build-free.

### 2. What makes a good test

- Test what a user can see and do and what the device would receive, not private functions, CSS class implementation details or component-internal state.
- Use accessible roles/names or stable user-facing control identities to locate elements. Avoid assertions that depend on incidental layout nesting.
- Verify concrete external behaviour: which workspace is visible, which value is displayed, whether a control is operable, whether focus is available, whether the page overflows and which opcode/parameter/value a gesture emits.
- Exercise pointer, fine adjustment, keyboard and exact-entry paths through the same public UI. Do not call private knob setters as a substitute.
- Use deterministic STATE and lane fixtures. Test minimum, neutral/default, maximum, signed and nonlinear values with the existing conversion rules.
- Treat screenshot review as a supplement for hierarchy, clipping and spacing, not as the only behavioural assertion. Avoid brittle pixel-perfect goldens across browsers and fonts.

### 3. Full-page functional coverage

- Boot the complete page with no missing-element or startup exceptions and confirm Perform is the only active workspace initially.
- Navigate every workspace and subview; confirm hidden content is not keyboard-focusable, navigation sends no transport/Scene command and returning preserves local editing context.
- Verify persistent Play/Stop, Tempo, Master and Panic operations, connection disabled states, reconnect behaviour and unchanged audio lifecycle semantics through mock transport operations.
- Verify all six macro knobs, neutral display/reset, active/queued variations, Generative summary/advanced settings and explicit Regenerate.
- Verify note pointer down/up behaviour in Poly and Mono, Drone latch/unlatch, Velocity/Glide/Pitch Bend, All Notes Off and Panic without changing their existing semantics.
- For each of the eight lanes, verify selection, common parameters, current position, retained step selection, Rhythm binding and correct lane-specific parameter identifiers.
- Exercise Harmonic chord/rest editing and audition, Texture flags/values and Percussion gate/accent/offsets; verify clear operations, 16/64-step paging and existing chunk boundaries.
- Verify active-variation edits and variation-change reloads do not target a stale bank or unrelated lane.
- Verify Sound subviews expose every existing parameter; changing Percussion voices preserves independent state and Audition targets the selected voice.
- Verify Delay/Reverb sends and wet faders, modulation routes, source setup and live read-only values produce the correct visible state and parameter operations.
- Verify Factory grouping/search/load/copy, eight User slots and occupied masks, volatile Save/Recall, JSON transfer entry points, autostart, success/failure messages and explicit copy destinations without changing transfer safety.
- Verify Diagnostics summaries, Advanced details, Diagnostic Tone, Refresh State, log severity and warning/fault presentation.

### 4. Control, responsive and accessibility coverage

- For representative unipolar, bipolar, logarithmic, envelope, discrete and fader controls, test drag, fine drag, arrows, fine arrows, reset, exact entry commit/cancel, range rejection, focus, wheel gating and disabled behaviour.
- Confirm pointer cancellation and STATE updates during an active edit do not leave stuck gestures or overwrite user input.
- Confirm screen-reader names, range/current value metadata, visible units, focus indication and non-colour state cues for representative controls in every workspace.
- Check representative desktop, tablet and phone viewports, including wide desktop, 1024 px, 768 px and approximately 390 px. Assert no page-level horizontal overflow, accessible navigation, usable transport and contained Step Grids.
- Review screenshots of Perform, each Sequencer inspector type, each Sound engine, FX & Mod, Scenes and Diagnostics at desktop and narrow widths for overlap, clipping, illegible values, inconsistent density and hidden primary actions.

### 5. Regression and hardware acceptance

- Run the complete existing browser/core suite unchanged in purpose, including its literal DriftCore extraction requirement, and retain all protocol, STATE, Scene, Factory and transfer regression coverage.
- Run the existing host suite as a final regression gate even though no firmware change is intended; a failure unrelated to the UI must be reported rather than hidden.
- Perform a real-browser console smoke test before device testing. Existing VM tests alone are not evidence that the DOM UI started successfully.
- On physical DRIFT hardware, smoke-test both Web Bluetooth and Web Serial: connect, receive STATE, Play/Stop, adjust a macro and Master, play/release notes, select/edit each lane type, load a Factory Scene, save/load a User slot and disconnect/reconnect.
- Confirm navigation and connection changes never stop audio, custom controls do not generate invalid values, and editing remains responsive while diagnostics update.

## Out of Scope

- Firmware, DSP, sequencer timing, voice allocation, audio quality, parameter semantics, parameter ranges and factory Scene content changes.
- Control protocol, STATE schema, Scene binary/JSON schema, NVS layout, MIDI map, opcodes or parameter identifier changes.
- New synthesis engines, effects, modulation destinations, lane types, song mode, hardware displays, physical encoders or additional device controls.
- A frontend framework, production dependency bundle, mandatory build pipeline, backend service, accounts, cloud storage or online preset sharing.
- Localization of the UI; all user-facing text remains English.
- New automatic transport, note-latch, Pitch Bend return, autosave or Scene-recall behaviour.
- Persisting workspace/navigation choices on the device or adding them to Scene data.
- Replacing the current release-candidate hardware listening, long-soak and subjective audio acceptance gates.

## Further Notes

- The redesign intentionally prioritizes progressive disclosure over feature removal. Advanced users retain the complete instrument, while Perform users see only performance-relevant controls.
- Minimal instrument-style knobs are preferred over photorealistic skeuomorphism: clear arcs/pointers, readable values, neutral markers and restrained group accents.
- The selected full-browser-plus-mock-transport test seam matches the agreed boundary of a complete UI redesign without firmware/protocol changes. It adds the DOM and interaction coverage that the existing core-only suite cannot provide while keeping protocol verification at the established frame boundary.
- No prototype or new domain/schema decision is embedded in this specification. Existing DRIFT terminology and the established eight-lane, four-variation, Scene and engine model are authoritative.
