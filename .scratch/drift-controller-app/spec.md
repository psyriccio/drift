# DRIFT Controller: desktop and Android application

Status: ready-for-agent

## Problem Statement

The DRIFT control surface is a single dependency-free HTML document in the
firmware repository. Using it requires a local HTTP server, because Web
Bluetooth and Web Serial are only available in a secure context, and it works
only in Chromium-based browsers. There is no installable application for
Windows, Linux or Android, no icon, no offline entry point, and no way to
receive the surface as a release artifact next to the firmware. A user without
Python, or a user on a phone, cannot control the instrument without developer
tooling.

The surface itself is complete: six workspaces, 114 factory Scenes, eight user
slots, volatile Scene save/recall, the JSON archive, diagnostics, and both
Bluetooth and Serial control transports. The problem is packaging, not
features. The entire surface lives in one document with three inline scripts
and one global core object. That coupling blocks packaging in three ways:

- a native shell cannot reuse the code without scraping the document;
- the protocol and Scene codecs cannot be tested without a DOM;
- the browser-only control transports cannot be replaced with a native
  Bluetooth bridge without editing the monolith.

Current packaging verification: the Windows NSIS and MSI installers and the
Android universal debug APK rebuilt successfully with the 114-scene catalog.
The release candidate is application `0.1.2` paired with firmware `0.26.0`.
Perform mode is off by default and after every Scene load; it locks all six
macros at neutral 50% and only applies the loaded preset's macro values when
the user enables it. The Android result is a debug package, not a signed release
APK.

A public release in the same repository as the firmware also needs a licence, a
continuous integration path that produces firmware and application artifacts
from one tag, and a compatibility story between application version, firmware
version and protocol version.

## Solution

Ship the existing control surface as **DRIFT Controller**, a Tauri v2
application for Windows, Linux and Android, built from the same frontend that
the browser build uses.

The frontend is split into core, controls, control-transport and application
modules, then compiled into one self-contained HTML artifact. That artifact is
the only frontend the project ships: the browser build, the automated tests and
the Tauri shell all consume it. The browser build stays supported, keeps Web
Serial, and is published both as a release archive and on GitHub Pages.

In the application, Bluetooth Low Energy is the only control transport. A
native bridge replaces the browser Bluetooth adapter: the application scans for
the DRIFT service, lets the user pick a device by name, connects over GATT,
forwards protocol frames in both directions as raw bytes, and reports link loss
in the existing connection area. Nothing above the transport boundary changes:
the same frames, the same State payloads, the same Scene transfers and the same
six workspaces.

Release engineering is part of the feature. One release tag produces the
Windows installer, the Linux AppImage and deb, the Android APK, the browser
archive and the firmware image, with checksums and a compatibility table.
The repository gets Apache-2.0 licensing, a contributor-friendly notice file,
and CI that builds and tests the frontend on every change and publishes
artifacts on tags.

## User Stories

1. As a Windows user, I want to download one installer and install DRIFT
   Controller without administrator rights, so that I can control the
   instrument like any other desktop application.
2. As a Windows user, I want to launch the application from the Start menu
   without a terminal, Python or a local server, so that starting the
   instrument controller is one action.
3. As a Windows user, I want the release notes to explain the unsigned-binary
   warning and how to proceed safely, so that a SmartScreen prompt does not
   look like malware.
4. As a Linux user, I want a single-file AppImage that runs without
   installation, so that I can try the controller on any distribution.
5. As a Linux user, I want a deb package that integrates with my desktop, so
   that the controller appears in my application menu and can be removed
   cleanly.
6. As an Android user, I want to install an APK from the project release page,
   so that I can control the instrument from a phone or tablet without a
   computer.
7. As an Android user, I want a clear explanation of why Bluetooth scanning and
   connection permissions are required, so that granting them feels
   intentional.
8. As a user, I want the application to open directly into Perform, so that the
   first screen is the instrument rather than a setup wizard.
9. As a user, I want the application to work fully offline, so that no network
   service, account or telemetry is involved in controlling my instrument.
10. As a browser user, I want the same surface available from a hosted page, so
    that I can use it without installing anything.
11. As a browser user, I want a downloadable archive of the same build, so that
    I can host it locally and stay independent of the project site.
12. As a performer, I want to scan for DRIFT devices by service, so that I do not
    have to guess which Bluetooth device is the instrument.
13. As a performer, I want a device list with readable names and signal
    strength, so that I can pick the correct instrument when several are
    nearby.
14. As a performer, I want the application to remember the last device, so that
    reconnecting after a break is one action.
15. As a performer, I want reconnection to be an explicit action rather than an
    automatic background connection, so that the application never connects to
    an instrument I did not choose.
16. As a performer, I want a dropped link to be shown in the existing connection
    area, so that stale values are never mistaken for live state.
17. As a performer, I want audio and transport on the instrument to keep
    running when the link drops, so that a controller failure is not a musical
    failure.
18. As a performer, I want to reconnect without restarting the application or
    losing my workspace and selected lane, so that recovery is quick.
19. As a performer, I want connecting, disconnecting or reconnecting never to
    send Stop, so that link management cannot interrupt playback.
20. As an Android user, I want the surface to resynchronise when I return from
    the background, so that I do not edit against stale values.
21. As an Android user, I want a recovery path when a permission is denied, so
    that I can fix it in system settings instead of reinstalling.
22. As a performer, I want the transport bar, six macros and the note keyboard
    to work exactly as in the browser build, so that packaging changes nothing
    about performance.
23. As a composer, I want lane selection, step grids, step inspectors and rhythm
    editing to work as before, so that sequencing is not degraded by the native
    shell.
24. As a sound designer, I want the Harmonic, Texture and Percussion editors to
    work as before, so that the packaged application is a full editor.
25. As a modulation designer, I want the Delay, Reverb and modulation matrix to
    work as before, so that no FX capability is lost.
26. As a scene user, I want factory Scenes, user slots, volatile save/recall and
    the JSON archive to work over the native bridge, so that my presets are
    portable between the browser and the application.
27. As a scene user, I want archive download and import to run in ordered chunks
    with progress and safe abort, so that a slow or interrupted Bluetooth link
    cannot corrupt the live Scene.
28. As a scene user, I want a protocol-compatibility warning when the firmware
    and the application disagree, so that incompatibility is explained instead
    of appearing as silent data loss.
29. As a user, I want an About view with application, firmware, protocol and
    Scene-schema versions, so that support conversations start from facts.
30. As a user, I want the licence and third-party notices reachable from the
    application, so that the distribution is legally complete.
31. As a keyboard user, I want the existing focus order, hidden-workspace
    exclusion and knob/fader keyboard operation to be preserved, so that the
    packaged application remains accessible.
32. As a touch user, I want the narrow phone layout to remain usable, so that
    the Android build is a first-class target rather than a shrunken desktop.
33. As a performer, I want Panic to remain reachable from every workspace, so
    that recovery from unsafe sound is always one action away.
34. As a user, I want the application name and identifier to stay stable across
    updates, so that Android updates install over the previous version instead
    of creating a second app.
35. As a user, I want to uninstall the application without leaving services or
    background processes behind, so that removal is clean.
36. As a maintainer, I want one release tag to produce firmware and application
    artifacts together, so that users cannot pair mismatched versions by
    accident.
37. As a maintainer, I want checksums published with every artifact, so that
    users can verify what they downloaded.
38. As a maintainer, I want release notes to state the app, firmware, protocol
    and Scene-schema compatibility, so that the support matrix is explicit.
39. As a maintainer, I want an application-only patch release path that does not
    require a firmware release, so that a UI fix ships quickly.
40. As a maintainer, I want CI to build the frontend artifact and run the
    automated suite on Linux and Windows for every change, so that packaging
    regressions are caught before release.
41. As a maintainer, I want CI to fail when the notice file no longer matches
    the dependency licences, so that the legal surface cannot drift silently.
42. As a maintainer, I want binaries kept out of version control and attached
    only to releases, so that the repository stays reviewable.
43. As a contributor, I want an explicit Apache-2.0 licence, so that I know my
    contribution is accepted under the same terms.
44. As a contributor, I want a clear separation between core protocol code,
    controls, transports and the application, so that I can change one concern
    without reading the whole surface.
45. As a developer, I want to keep using a local static server for the browser
    build, so that the existing fast iteration loop survives packaging.
46. As a developer, I want a Tauri development loop that rebuilds the frontend
    artifact and reloads the webview, so that native-shell work is not slower
    than browser work.
47. As a developer, I want to run the full automated suite without an
    instrument, so that I can work on a plane or in CI.
48. As a developer, I want protocol and Scene codec tests to run without a DOM,
    so that codec failures point at codecs rather than at page setup.
49. As a developer, I want one transport-conformance suite that runs against
    both the browser adapter and the native bridge adapter, so that the two
    cannot drift in behaviour.
50. As a tester, I want a documented hardware smoke checklist per platform, so
    that what automated tests cannot cover is verified deliberately.
51. As a tester, I want a thirty-minute soak criterion per platform, so that
    long sessions do not hide leaks or stalls.
52. As a user, I want the application to make no network requests of its own, so
    that it works in a studio with no internet and leaks nothing.
53. As a user, I want an Android build that targets current platform versions,
    so that the system does not warn about an outdated application.

## Implementation Decisions

### Vocabulary

- **Control transport** is the link to the instrument (Bluetooth or Serial).
  The play/stop area of the UI is the **transport bar**; the two must not be
  confused in code or tests.
- **Surface** is the complete six-workspace UI. **Application** is the Tauri
  shell around the surface.
- **Core** is the protocol and Scene layer: frames, CRC, State decoding, Scene
  binary/JSON codecs, parameter metadata. It has no DOM and no control
  transport.

### Build and module boundaries

- The frontend keeps a single self-contained HTML artifact as its only output.
  A single bundler step compiles the module graph and inlines it into the HTML
  template; the output contains no external references and no runtime
  dependencies.
- The bundler is the only frontend development dependency. No framework, no UI
  library, no runtime package.
- Modules are separated as core (protocol and Scene), controls (knob and fader
  primitives), control transports (one file per transport plus a contract), and
  application (shell, transport bar, polling, six workspaces).
- Core must not import from application or transport modules. Application code
  must not reference browser Bluetooth or Serial APIs directly; it receives a
  control transport from a single host module.
- The host module selects adapters by environment: a browser environment gets
  the browser Bluetooth adapter and the Serial adapter; a Tauri environment gets
  the native bridge adapter and no Serial adapter.
- The built bundle still exposes the core object as a global, so the existing
  consumers, the documentation and any external tooling keep working.
- Styles remain in the HTML template. The build output stays one file.
- Build, development and test commands are exposed from the repository root;
  the browser development flow remains a static server over the built artifact.

### Control transport contract

The existing boundary is kept and extended with device selection and reconnect.
The agreed shape is:

```ts
type DeviceInfo = { id: string; name: string; rssi?: number };

interface ControlTransport {
  kind: "bluetooth" | "serial";
  maxSceneChunk: number;
  pickDevice(): Promise<DeviceInfo | null>;
  connect(device?: DeviceInfo): Promise<void>;
  initialize(): Promise<void>;      // reads the HELLO frame
  send(frame: Uint8Array): Promise<void>;
  setReceiver(fn: (bytes: Uint8Array) => void): void;
  disconnect(): Promise<void>;
  onDisconnect?: () => void;
}
```

- The browser Bluetooth adapter keeps its system device chooser, its
  write-with-response serialisation, its 160-byte Scene chunk size and its
  notification subscription.
- The Serial adapter keeps its current behaviour and its 384-byte Scene chunk
  size, and is not shipped in the application.
- The application's adapter uses the native device picker, the same GATT
  service and characteristics, and a conservative 160-byte Scene chunk until a
  larger size is measured on real devices.
- The last successfully connected device is stored locally and offered for a
  manual reconnect. Automatic reconnection is not part of this feature.
- Link loss delivers a single disconnected notification and leaves the surface
  usable in a clearly marked disconnected state.

### Native Bluetooth bridge

- The bridge exposes four operations and one event: scan, connect, send,
  disconnect, and disconnected.
- Connect receives the service and characteristic identifiers plus a channel
  for inbound notifications; send takes the outbound frame as raw bytes.
- Protocol bytes cross the bridge as raw binary, not as JSON arrays, in both
  directions. One platform exception is recorded: Android's webview IPC cannot
  carry a raw request body, so the outbound android adapter sends the frame as a
  single base64 field that Rust decodes to the same bytes; inbound notifications
  and the desktop outbound path remain raw.
- Platform backends (Windows WinRT, Linux BlueZ over D-Bus, Android GATT) sit
  behind one internal trait so the surface sees one adapter.
- A community Bluetooth plugin may be used if the spike proves it on all three
  platforms; otherwise the bridge is a small in-repo crate behind the same
  trait.
- Bridge failures are mapped to the existing English connection messages; no
  new error vocabulary is introduced for users.
- The bridge never changes the protocol: frames, sequence numbers, CRC and
  chunking are produced by the core exactly as in the browser build.

### Android specifics

- Minimum supported version is Android 8.0 (API 26); target version follows the
  current platform requirement at release time.
- Scanning and connection permissions are requested at runtime with a short
  rationale. Android 12 and newer use the Bluetooth scan and connect
  permissions; older versions use fine location solely for scanning.
- A denied permission leads to a persistent, actionable message with a path to
  system settings.
- Returning from the background triggers a State refresh so that values are
  current after the webview was suspended.
- The application runs no foreground service and plays no audio. Audio stays on
  the instrument.
- The application identifier is fixed before the first published APK, because
  Android treats a changed identifier as a different application and loses the
  update path.

### Desktop specifics

- Windows uses the system WebView2 runtime; the installer bootstraps it when
  missing.
- The Windows build is intentionally unsigned; release notes explain the
  SmartScreen flow and publish checksums.
- Linux ships AppImage and deb. Required system libraries and BlueZ
  expectations are documented. Flatpak and Snap are not part of this feature.
- Window title, application name and identifier are product values, not
  placeholders.

### Release engineering

- Releases are tagged by firmware version. An application-only patch uses a
  suffixed tag that names the application version; firmware is unchanged in
  that case.
- One release contains: Windows installer pairs, Linux AppImage and deb, Android
  APK, browser archive, firmware image, and a checksum file.
- Artifact names state product, application version, platform and architecture.
- The browser artifact is also deployed to the project Pages site, because
  Pages provides the secure context required by browser Bluetooth and Serial.
- Continuous integration on every change builds the frontend artifact, runs the
  automated suite on Linux and Windows, and checks the Rust shell.
- The release workflow builds every artifact from the tag and creates the
  release with notes and checksums.
- Build outputs, native build directories, keystores and generated Android
  packaging directories are ignored by version control. Binaries exist only as
  release assets.
- The Android signing key is generated once, backed up offline and provided to
  CI as secrets. Losing it means losing the ability to update installed
  applications.

### Licensing and notices

- The repository is Apache-2.0. The licence text and a notice file live at the
  root and cover firmware, surface and application.
- The Windows installer includes the licence, and the application exposes an
  About view with the licence, the notice file and the version matrix.
- CI regenerates the dependency licence inventory for Rust and npm and fails
  when it diverges from the notice file.
- The README carries an explicit hearing-safety and no-warranty statement.
- The project name is not covered by the software licence; brand protection, if
  wanted, is a separate policy.

### Compatibility

- The application compares the protocol range reported by the instrument with
  the protocol version compiled into the core and shows a warning when they
  disagree.
- A warning never silently disables the surface; frames that cannot be decoded
  are still reported in the existing diagnostics log.
- The application version, firmware version, protocol version and Scene schema
  version are shown together in About.

### Explicit non-changes

- No firmware changes are required by this feature.
- No protocol, frame layout, Scene binary layout or JSON archive schema changes.
- No UI redesign, no control re-mapping and no parameter identifier changes.
- All user-visible text remains English.

## Testing Decisions

### What makes a good test here

Tests assert external behaviour: the bytes that leave the surface, the values
and states the user can see, and the sequence of calls a control transport
receives. They do not assert module internals, private function names, DOM
structure beyond accessible roles and labels, or CSS values. No test may
require a Bluetooth adapter, a connected instrument or a Tauri runtime.

### Seams

The feature is verified at three seams, all of them already established by the
current suite or directly required by it.

1. **Built artifact in a browser harness (highest seam).** The complete built
   HTML loads in a DOM harness with a fake browser environment. The harness
   records valid outgoing frames, injects deterministic State payloads,
   acknowledgements and connection lifecycle events, and drives real controls.
   This covers the shell, all six workspaces, polling, transport wiring and
   protocol behaviour together. A Tauri environment is simulated by injecting
   the bridge globals instead of browser Bluetooth, so the same suite exercises
   the application adapter path.

2. **Control-transport conformance (new, narrow).** One suite describes the
   contract and is run once against the browser Bluetooth adapter with a fake
   browser Bluetooth API and once against the bridge adapter with a fake bridge.
   It covers device selection, connect, hello initialisation, send ordering,
   inbound delivery, chunk size reporting, disconnect notification and error
   propagation.

3. **Core modules (existing seam, new mechanism).** Protocol, State and Scene
   tests import core modules directly instead of extracting a script block from
   the document. Binary Scene fixtures already in the suite remain
   byte-for-byte golden files: decode and re-encode must reproduce the input.

### Modules and suites

- Core: frame encoding and decoding, CRC, decoder resynchronisation, State
  assembly, Scene binary/JSON round trip, parameter validation.
- Controls: pointer, keyboard, wheel gating, exact entry and reset behaviour.
- Control transports: the conformance suite above.
- Application: workspace navigation and focus exclusion, protocol silence on
  navigation, connection state rendering, reconnect flow, version-mismatch
  banner, About content, Android lifecycle resynchronisation through the
  visibility event.
- Build: the artifact contains no external references, exposes the core global,
  and boots in the harness without console errors.

### Prior art

- The existing core suite already extracts and executes the protocol block and
  validates it against binary Scene fixtures. That suite becomes a module
  import; the fixtures and assertions stay.
- The existing page suite already boots the full document in a DOM harness with
  a fake Bluetooth API, a GATT write queue, State injection and workspace
  assertions. The new artifact suite extends that harness rather than replacing
  it.
- The existing workspace shell tests already establish the rules for
  navigation, focus exclusion and protocol silence; the packaging work must
  keep them green.

### Migration rule

No behavioural regression is allowed during the split. Before the native shell
exists, the browser artifact must pass the same behavioural suite as the
current document, and the byte-level Scene fixtures must be unchanged. The
script-extraction loader is retired only after the module import path proves
equivalent.

### Not covered by automated tests

- Rust platform glue around WinRT, BlueZ and Android GATT.
- Real radio behaviour: pairing, range, MTU negotiation, reconnection after
  sleep.
- Installer and packaging correctness.

These are covered by a per-platform hardware smoke checklist and a
thirty-minute soak, plus screenshot review of all six workspaces at desktop,
tablet and phone widths.

## Out of Scope

- macOS and iOS builds.
- Google Play distribution and store review.
- Automatic updates and update signing.
- Wi-Fi or network control transport.
- Native Serial support inside the application.
- Any change to firmware, protocol, Scene schema or parameter identifiers.
- UI redesign, visual restyling or new instrument features.
- Windows code-signing certificates and reputation building.
- Flatpak and Snap packaging.
- Localization of the English UI.
- Telemetry, crash reporting or analytics.
- Automated tests against real Bluetooth hardware.

## Further Notes

### Risks and fallbacks

- **Android Bluetooth via Tauri is the highest-risk item.** The spike must
  prove scan, connect, notification delivery and reconnect on a real device
  before the rest of the shell work depends on it. If the plugin route fails,
  the fallback is the same built artifact inside a Capacitor shell for Android
  while Tauri remains the desktop shell. The control-transport contract is what
  makes that fallback cheap.
- **Linux WebKit rendering** may differ from Chromium in blur, colour-scheme
  and scroll behaviour. The mitigation is a visual pass on a clean Ubuntu image
  and CSS fallbacks, not a redesign.
- **Windows WebView2 does not expose browser Bluetooth or Serial.** This is
  expected and is exactly why the native bridge exists.
- **Scene transfer throughput** over a 160-byte notification link is the
  slowest user-visible operation. The acceptance target is a full Scene round
  trip in a few seconds on a nearby instrument; if that fails, chunk size is the
  first knob.

### Operational notes

- The Android signing key is a single point of failure. Generate it once, keep
  an offline copy, and record the alias and passwords outside CI.
- Unsigned Windows builds will warn until the binary earns reputation. The
  release notes must be honest about this rather than implying the warning is a
  bug.
- The repository becomes public in the same change that adds the licence and
  release workflow; no history rewriting is planned.
- The browser build remains the fastest development loop and the reference
  behaviour for the native shell. When the two disagree, the browser build is
  the specification.
- Licensing notes in this document are engineering choices, not legal advice.
