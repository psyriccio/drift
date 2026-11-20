// Workspace shell: navigation, focus exclusion, status and log, and the
// shared enable/disable switch. Each workspace registers the controls it owns.

import {
  lastKind, rememberedDevice, ui, workspaceSpecs,
} from "./session.js";
import { LOG_CUES } from "./helpers.js";

function controlFor(id) {
  const element = document.getElementById(id);
  if (!element) {
    throw new Error(`missing control host ${id}`);
  }
  return element.closest(".control") || element;
}

function selectWorkspace(next) {
  const nav = document.getElementById("workspace-nav");
  for (const spec of workspaceSpecs) {
    const workspace = document.getElementById(spec.id);
    workspace.hidden = spec.key !== next;
    workspace.inert = spec.key !== next;
    const button = nav.querySelector(`[data-workspace="${spec.key}"]`);
    if (spec.key === next) {
      button.setAttribute("aria-current", "page");
    } else {
      button.removeAttribute("aria-current");
    }
  }
}

export function buildWorkspaceShell() {
  const nav = document.getElementById("workspace-nav");
  const root = document.getElementById("workspace-root");
  const transportBar = document.getElementById("transport-bar");
  const sections = new Map();
  for (const spec of workspaceSpecs) {
    const workspace = document.createElement("section");
    workspace.id = spec.id;
    workspace.className = "panel workspace";
    const heading = document.createElement("h2");
    heading.textContent = spec.label;
    workspace.append(heading);
    root.append(workspace);
    sections.set(spec.key, workspace);
  }
  const moves = {
    perform: [
      "macroStatus", "generativeStatus", "noteOut",
      "performSceneStatus",
    ],
    sequencer: [
      "laneSelector", "lanePosition", "harmonicGridControl",
      "harmonicInspectorControl", "textureLaneControl", "textureStepControl",
      "percussionLanesControl", "percussionStepControl", "rhythmControl",
    ],
    sound: [
      "sound-harmonic", "sound-texture", "sound-percussion",
    ],
    fx: ["delayActivity", "reverbActivity", "modActivity"],
    scenes: ["factoryStatus", "slotStatus", "sceneStatus", "archiveStatus",
      "autostart"],
    diagnostics: ["diagSummaryControl", "diagMaintenance", "diagLogControl",
      "diagAdvanced"],
  };
  const diagnosticsHint = ui.diagAdvanced.nextElementSibling;
  for (const [key, ids] of Object.entries(moves)) {
    const workspace = sections.get(key);
    for (const id of ids) {
      workspace.append(controlFor(id));
    }
  }
  for (const id of ["notePads", "harmonicGridControl", "textureLaneControl",
    "percussionLanesControl"]) {
    controlFor(id).classList.add("workspace-wide");
  }
  const playTransport = ui.play.closest(".transport");
  transportBar.append(
    playTransport,
    controlFor("tempo"),
    controlFor("level"),
    controlFor("variationStatus"),
    controlFor("masterActivity"),
    ui.panic,
  );
  const diagnostics = sections.get("diagnostics");
  if (diagnosticsHint) {
    diagnostics.append(diagnosticsHint);
  }
  document.querySelector("#workspace-root > .grid").remove();
  nav.addEventListener("click", (event) => {
    const button = event.target.closest("button[data-workspace]");
    if (button) {
      selectWorkspace(button.dataset.workspace);
    }
  });
  selectWorkspace("perform");
}
export function log(message, kind) {
  const line = document.createElement("div");
  const cue = kind ? `${LOG_CUES[kind] ?? ""}  ` : "";
  line.textContent = `${new Date().toLocaleTimeString()}  ${cue}${message}`;
  if (kind) {
    line.className = kind;
    line.dataset.kind = kind;
  }
  ui.log.append(line);
  while (ui.log.childElementCount > 80) {
    ui.log.firstElementChild.remove();
  }
  ui.log.scrollTop = ui.log.scrollHeight;
}

const controlParts = [];

// Workspaces contribute their own controls; the shell owns the shared
// disconnect/reconnect state and the final editor refresh.
export function registerControlPart(part) {
  controlParts.push(part);
}

export function setControls(enabled) {
  for (const part of controlParts) {
    part(enabled);
  }
  ui.disconnect.disabled = !enabled;
  refreshReconnect();
}

// The Reconnect control is offered for a link seen in this session or for the
// instrument remembered from the previous launch. It is never pressed for the
// user: reconnection stays an explicit action.
export function refreshReconnect() {
  ui.reconnect.disabled = !lastKind && !rememberedDevice;
}

export function setStatus(text, kind) {
  ui.statusText.textContent = text;
  ui.status.className = `status ${kind || ""}`;
}

export function setIfIdle(element, value) {
  if (document.activeElement !== element) {
    element.value = String(value);
  }
}

export function initShell() {
  buildWorkspaceShell();
}
