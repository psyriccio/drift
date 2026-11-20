// Application entry point. Creates the shared session context implicitly
// through the session module, then constructs the shell and each workspace in
// dependency order before opening the connection seam.

import "../core/index.js";
import "../controls.js";

import {
  initShell, registerControlPart,
} from "./shell.js";
import {
  initAbout,
} from "./about.js";
import {
  initPerform, renderPerformState,
} from "./perform.js";
import {
  initSound, renderSoundState, updateOsc2CoarseState,
} from "./sound.js";
import {
  initSequencer, rebuildSelectedEditors, renderSequencerState, requestLane,
  requestLane2, requestPercussionLanes, requestTextureLanes,
} from "./sequencer.js";
import {
  initFx, renderFxState,
} from "./fx.js";
import {
  initTransportBar, renderTransportBarState,
} from "./transport-bar.js";
import {
  initScenes,
} from "./scenes.js";
import {
  initDiagnostics, renderDiagnosticsState,
} from "./diagnostics.js";
import {
  initConnection,
} from "./connection.js";
import {
  clientState, setClientState,
} from "./session.js";

function renderState(state) {
  const previousVariation = clientState?.variationActive;
  setClientState(state);
  renderPerformState(state);
  renderTransportBarState(state);
  if (previousVariation !== undefined &&
      previousVariation !== (state.variationActive ?? 0)) {
    requestLane();
    requestLane2();
    requestTextureLanes();
    requestPercussionLanes();
  }
  renderSoundState(state);
  renderFxState(state);
  renderSequencerState(state);
  renderDiagnosticsState(state);
}

function bootApplication() {
  initShell();
  initAbout();
  initPerform();
  initSound();
  initSequencer();
  initFx();
  initTransportBar();
  initScenes();
  initDiagnostics();
  registerControlPart(() => {
    updateOsc2CoarseState();
    rebuildSelectedEditors();
  });
  initConnection(renderState);
}

bootApplication();
