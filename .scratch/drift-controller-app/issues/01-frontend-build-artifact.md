# 01: Frontend build pipeline and single-file artifact

**What to build:** A developer can edit the surface as source modules, run one documented build, and get a single self-contained HTML artifact that behaves exactly like today's document. The artifact is what the browser build serves, what the automated suite loads, and what the application will later bundle. Nothing about the instrument, the protocol or the UI changes.

**Blocked by:** None (can start immediately).

**Status:** done

- [x] The documented build command produces exactly one self-contained HTML artifact with no external stylesheet, script, font, image or network request.
- [x] The artifact keeps the current browser behaviour: open it in a Chromium browser over a local static server, connect, navigate all six workspaces, edit and use Scenes.
- [x] The existing automated suite runs against the artifact and passes without weakening its behavioural assertions.
- [x] The core and control objects remain available as globals from the artifact.
- [x] The bundler is the only frontend development dependency; the runtime has no dependencies.
- [x] Markup and styles remain part of the single output document.
- [x] The artifact and intermediate build output are ignored by version control.
- [x] Documentation still states that a secure context, localhost or https, is required for browser Bluetooth and Serial.


## Comments

2026-11-20 (implementation): the three inline scripts moved verbatim into
`web/src/core.js`, `web/src/controls.js` and `web/src/app.js`; `web/src/main.js`
imports them in order. `web/index.html` is now the document template with a
`<!-- build:bundle -->` marker, and `tools/build-web.mjs` bundles the module
graph with esbuild and inlines it. `npm run build` writes
`web/dist/index.html` (397 KiB, one script tag, no external reference);
`npm test` builds first and runs 122/122 against the artifact. `web/dist/` is
ignored. `npm run serve` serves the artifact on localhost:8080. README documents
build, serve and the secure-context requirement.
