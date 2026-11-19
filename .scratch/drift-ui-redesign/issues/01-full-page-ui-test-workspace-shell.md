# 01: Full-page UI test seam and workspace shell

**What to build:** A user opens directly into Perform and can switch among Perform, Sequencer, Sound, FX & Mod, Scenes and Diagnostics without interrupting audio or losing any existing capability. Persistent connection and transport regions establish the new application shell, while a complete-page browser harness with a mocked external control transport makes the real DOM, navigation and protocol-visible behaviour verifiable.

**Blocked by:** None (can start immediately).

**Status:** ready-for-agent

- [ ] The complete browser application boots in a real DOM/browser harness without missing-element errors, startup exceptions or browser globals entering the dependency-free DriftCore block.
- [ ] The test harness records valid outgoing frames and can inject deterministic STATE, acknowledgements and connection lifecycle events through the existing external transport boundary.
- [ ] Perform is the initial and only active workspace; navigation exposes all six workspaces and clearly identifies the selected one.
- [ ] Existing controls are moved into their assigned workspaces without cloning initialized nodes, losing listeners or making existing capabilities unreachable.
- [ ] Inactive workspaces are hidden from display, keyboard navigation and accessibility navigation.
- [ ] Persistent connection status/controls and transport regions remain available without reintroducing a permanent diagnostics sidebar.
- [ ] Workspace navigation sends no transport, Scene or connection command and never implicitly stops audio.
- [ ] Existing control disabled states and connection/reconnect behaviour continue to work after the DOM reorganization.
- [ ] The existing literal DriftCore extraction identity and VM-based core tests remain valid.
- [ ] Full-page tests demonstrate initial workspace visibility, navigation, focus exclusion and protocol silence at the new high-level seam.
- [ ] The production application remains dependency-free and requires no frontend build.
