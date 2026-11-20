// Sequencer workspace: lane selection, harmonic/texture/percussion step
// grids and inspectors, and the per-lane rhythm controls.

import * as Core from "../core/index.js";
import {
  client, clientState, ui,
} from "./session.js";
import {
  LANE_DEFS, PAGE_STEPS, emptyPercussionStep, emptyStep, emptyTextureStep,
  normalizePercussionStep, normalizeStep, normalizeTextureStep, pageCount,
  pageOfStep, pageRange, percussionFlagText, percussionSlotOf, textureFlagText,
  textureSlotOf,
} from "./helpers.js";
import {
  registerControlPart, setIfIdle,
} from "./shell.js";
import {
  sendAction,
} from "./commands.js";
import {
  percussionLaneControls,
} from "./sound.js";

const textureStepControls = {};
const textureStepValueSpecs = [
  {
    id: "texStepVelocity", label: "Velocity", field: "velocity",
    min: 1, max: 127, step: 1, value: 100, size: "compact", resetValue: 100,
  },
  {
    id: "texStepCutoff", label: "Cutoff", field: "cutoff",
    min: 0, max: 127, step: 1, value: 64, size: "compact", resetValue: 64,
  },
  {
    id: "texStepResonance", label: "Resonance", field: "resonance",
    min: 0, max: 127, step: 1, value: 48, size: "compact", resetValue: 48,
  },
  {
    id: "texStepBurst", label: "Burst", field: "burst",
    min: 0, max: 127, step: 1, value: 14, size: "compact", resetValue: 14,
  },
  {
    id: "texStepHoldValue", label: "Hold", field: "hold",
    min: 0, max: 127, step: 1, value: 64, size: "compact", resetValue: 64,
  },
];
function createTextureStepControls() {
  for (const spec of textureStepValueSpecs) {
    const widget = window.DriftControls.createKnob({
      disabled: true,
      ...spec,
      onInput: (value) => updateTextureStepValue(spec.field, value),
    });
    document.getElementById(`${spec.id}Host`).append(widget.root);
    textureStepControls[spec.id] = widget;
  }
}

const percussionStepControls = {};
const percussionStepValueSpecs = [
  {
    id: "percStepVelocity", label: "Velocity", field: "velocity",
    min: 1, max: 127, step: 1, value: 100, size: "compact", resetValue: 100,
  },
  {
    id: "percStepTune", label: "Tune offset", field: "tune",
    min: 0, max: 127, step: 1, value: 64, size: "compact", resetValue: 64,
  },
  {
    id: "percStepDecay", label: "Decay scale", field: "decay",
    min: 0, max: 127, step: 1, value: 64, size: "compact", resetValue: 64,
  },
  {
    id: "percStepTone", label: "Tone offset", field: "tone",
    min: 0, max: 127, step: 1, value: 64, size: "compact", resetValue: 64,
  },
  {
    id: "percStepDirt", label: "Dirt offset", field: "dirt",
    min: 0, max: 127, step: 1, value: 64, size: "compact", resetValue: 64,
  },
];
function createPercussionStepControls() {
  for (const spec of percussionStepValueSpecs) {
    const widget = window.DriftControls.createKnob({
      disabled: true,
      ...spec,
      onInput: (value) => updatePercussionStepValue(spec.field, value),
    });
    document.getElementById(`${spec.id}Host`).append(widget.root);
    percussionStepControls[spec.id] = widget;
  }
}

const laneSteps = Array.from({ length: 64 }, () => ({ notes: [], velocity: 100 }));
const lane2Steps = Array.from({ length: 64 }, () => ({ notes: [], velocity: 100 }));

let selectedLane = 0;
const laneSelectedSteps = [0, 0, 0, 0, 0, 0, 0, 0];
const lanePages = [0, 0, 0, 0, 0, 0, 0, 0];
const laneLengthCache = [16, 16, 16, 16, 16, 16, 16, 16];
const laneButtons = [];
const textureLanes = Array.from({ length: Core.TEXTURE_LANE_COUNT }, () =>
  Array.from({ length: Core.TEXTURE_MAX_STEPS }, () => emptyTextureStep()));
const percussionLanes = Array.from({ length: Core.PERCUSSION_LANE_COUNT }, () =>
  Array.from({ length: Core.PERCUSSION_MAX_STEPS }, () => emptyPercussionStep()));
function harmonicDataOf(slot) {
  return slot === 0 ? laneSteps : lane2Steps;
}

function renderPager(pager, out, prev, next, length, page, pages) {
  pager.hidden = length <= PAGE_STEPS;
  out.textContent = `Page ${page + 1} / ${pages}`;
  prev.disabled = !client || page === 0;
  next.disabled = !client || page >= pages - 1;
}

function currentHarmonicStep(slot) {
  const data = harmonicDataOf(slot);
  const index = laneSelectedSteps[slot];
  if (!data[index]) {
    data[index] = emptyStep();
  }
  return data[index];
}

function buildHarmonicGrid() {
  const slot = selectedLane;
  const length = laneLengthCache[slot];
  const range = pageRange(length, lanePages[slot]);
  lanePages[slot] = range.page;
  ui.laneSteps.replaceChildren();
  const data = harmonicDataOf(slot);
  for (let index = range.start; index < range.end; index += 1) {
    const step = normalizeStep(data[index]);
    data[index] = step;
    const button = document.createElement("button");
    button.type = "button";
    button.dataset.step = String(index);
    button.textContent = `${String(index + 1).padStart(2, "0")}${step.notes.length
      ? `\n${step.notes.map(Core.noteName).join(" ")}`
      : ""}`;
    button.classList.toggle("has-notes", step.notes.length > 0);
    button.classList.toggle("current", index === laneSelectedSteps[slot]);
    button.disabled = !client;
    button.addEventListener("click", () => selectHarmonicStep(slot, index));
    ui.laneSteps.append(button);
  }
  ui.harmonicLaneName.textContent = LANE_DEFS[slot].name;
  renderPager(ui.lanePager, ui.lanePageOut, ui.lanePagePrev, ui.lanePageNext,
    length, range.page, range.pages);
}

function buildHarmonicNotes() {
  const slot = selectedLane;
  const step = currentHarmonicStep(slot);
  const base = (Number(ui.stepOctave.value) + 1) * 12;
  const names = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"];
  ui.stepNotes.replaceChildren();
  for (let degree = 0; degree < 12; degree += 1) {
    const note = base + degree;
    const button = document.createElement("button");
    button.type = "button";
    button.textContent = `${names[degree]}${ui.stepOctave.value}`;
    button.classList.toggle("active", step.notes.includes(note));
    button.disabled = !client || (!step.notes.includes(note) && step.notes.length >= 4);
    button.addEventListener("click", () => toggleHarmonicNote(note));
    ui.stepNotes.append(button);
  }
  ui.stepVelocity.value = String(step.velocity);
  ui.stepIndex.value = String(laneSelectedSteps[slot]);
}

function buildHarmonicEditor() {
  const slot = selectedLane;
  const length = laneLengthCache[slot];
  laneSelectedSteps[slot] = Math.max(0, Math.min(length - 1,
    laneSelectedSteps[slot]));
  ui.stepIndex.replaceChildren();
  for (let index = 0; index < length; index += 1) {
    const option = document.createElement("option");
    option.value = String(index);
    option.textContent = String(index + 1);
    ui.stepIndex.append(option);
  }
  ui.stepIndex.value = String(laneSelectedSteps[slot]);
  ui.stepIndex.disabled = !client;
  ui.stepLabel.textContent =
    `${LANE_DEFS[slot].name} / step ${laneSelectedSteps[slot] + 1}`;
  buildHarmonicNotes();
}

function selectHarmonicStep(slot, index) {
  laneSelectedSteps[slot] = index;
  lanePages[slot] = pageOfStep(index);
  if (slot === selectedLane) {
    buildHarmonicGrid();
    buildHarmonicEditor();
  }
}

function sendHarmonicStep(slot, index) {
  const data = harmonicDataOf(slot);
  const step = normalizeStep(data[index]);
  data[index] = step;
  sendAction(() => client.setLaneSteps(LANE_DEFS[slot].lane, index, [step]));
}

function toggleHarmonicNote(note) {
  const slot = selectedLane;
  const step = currentHarmonicStep(slot);
  if (step.notes.includes(note)) {
    step.notes = step.notes.filter((value) => value !== note);
  } else if (step.notes.length < 4) {
    step.notes = [...step.notes, note].sort((a, b) => a - b);
  }
  step.velocity = Math.max(1, Math.min(127, Math.round(Number(ui.stepVelocity.value) || 100)));
  sendHarmonicStep(slot, laneSelectedSteps[slot]);
  buildHarmonicGrid();
  buildHarmonicNotes();
}

export function requestLane() {
  if (!client) {
    return;
  }
  for (let start = 0; start < 64; start += 16) {
    sendAction(() => client.getLane(0, start, 16));
  }
}

export function requestLane2() {
  if (!client) {
    return;
  }
  for (let start = 0; start < 64; start += 16) {
    sendAction(() => client.getLane(Core.LANE_HARMONIC_SECOND, start, 16));
  }
}

function setLaneSettingForSlot(slot, field, value) {
  const def = LANE_DEFS[slot];
  if (def.engine === "harmonic") {
    sendAction(() => client.setLaneSetting(def.lane, field, value));
  } else if (def.engine === "texture") {
    sendAction(() => client.setTextureLaneSetting(def.lane, field, value));
  } else {
    sendAction(() => client.setPercussionLaneSetting(def.lane, field, value));
  }
}

let laneClearArmed = false;
let laneClearTimer = null;

function disarmLaneClear() {
  laneClearArmed = false;
  clearTimeout(laneClearTimer);
  ui.laneClear.textContent = "Clear lane";
  ui.laneClear.classList.remove("armed");
  delete ui.laneClear.dataset.armed;
}

function clearSelectedLane() {
  const def = LANE_DEFS[selectedLane];
  if (def.engine === "harmonic") {
    harmonicDataOf(def.slot).forEach((_, index, array) => {
      array[index] = emptyStep();
    });
    sendAction(() => client.clearLane(def.lane));
  } else if (def.engine === "texture") {
    textureLanes[def.lane].fill(emptyTextureStep());
    sendAction(() => client.clearTextureLane(def.lane));
  } else {
    percussionLanes[def.lane].fill(emptyPercussionStep());
    sendAction(() => client.clearPercussionLane(def.lane));
  }
  rebuildSelectedEditors();
}

function laneStateOf(state, slot) {
  const def = LANE_DEFS[slot];
  if (def.engine === "harmonic") {
    if (slot === 0) {
      return {
        enabled: state.laneEnabled ?? 0,
        length: state.laneLength ?? 16,
        division: state.laneDivision ?? 5,
        direction: state.laneDirection ?? 0,
        step: state.laneStep ?? 0,
      };
    }
    return {
      enabled: state.laneStateEnabled?.[slot] ?? 0,
      length: state.laneStateLength?.[slot] ?? 16,
      division: state.laneStateDivision?.[slot] ?? 5,
      direction: state.laneStateDirection?.[slot] ?? 0,
      step: state.laneStateStep?.[slot] ?? 0,
    };
  }
  if (def.engine === "texture") {
    return {
      enabled: state.textureLaneEnabled?.[def.lane] ?? 1,
      length: state.textureLaneLength?.[def.lane] ?? 16,
      division: state.textureLaneDivision?.[def.lane] ?? 5,
      direction: state.textureLaneDirection?.[def.lane] ?? 0,
      step: state.textureLaneStep?.[def.lane] ?? 0,
    };
  }
  return {
    enabled: state.percussionLaneEnabled?.[def.lane] ?? 0,
    length: state.percussionLaneLength?.[def.lane] ?? 16,
    division: state.percussionLaneDivision?.[def.lane] ?? 5,
    direction: state.percussionLaneDirection?.[def.lane] ?? 0,
    step: state.percussionLaneStep?.[def.lane] ?? 0,
  };
}

function renderLaneSummaries(state) {
  const playing = Boolean(state.flags & Core.FLAGS.PLAYING);
  for (let slot = 0; slot < LANE_DEFS.length; slot += 1) {
    const info = laneStateOf(state, slot);
    laneLengthCache[slot] = info.length;
    const entry = laneButtons[slot];
    if (!entry) {
      continue;
    }
    const activity = playing && info.enabled ? "active"
      : info.enabled ? "on" : "off";
    entry.summary.textContent = `${activity} · ${info.step + 1}/${info.length}`;
  }
}

function renderLaneShell(state, force = false) {
  const info = laneStateOf(state, selectedLane);
  if (force || document.activeElement !== ui.laneEnabled) {
    ui.laneEnabled.checked = Boolean(info.enabled);
  }
  if (force || document.activeElement !== ui.laneLength) {
    ui.laneLength.value = String(info.length);
  }
  setIfIdle(ui.laneDivision, info.division);
  setIfIdle(ui.laneDirection, info.direction);
  ui.lanePosition.textContent = `${info.step + 1} / ${info.length}`;
  ui.laneSelectionName.textContent = LANE_DEFS[selectedLane].name;
}

export function buildLaneSelector() {
  ui.laneSelector.replaceChildren();
  laneButtons.length = 0;
  for (const def of LANE_DEFS) {
    const button = document.createElement("button");
    button.type = "button";
    button.dataset.lane = String(def.slot);
    button.setAttribute("aria-pressed", String(def.slot === selectedLane));
    const name = document.createElement("span");
    name.className = "lane-name";
    name.textContent = def.name;
    const summary = document.createElement("span");
    summary.className = "lane-summary";
    summary.textContent = "off · 1/16";
    button.append(name, document.createTextNode(" "), summary);
    button.disabled = true;
    button.addEventListener("click", () => selectLane(def.slot));
    ui.laneSelector.append(button);
    laneButtons.push({ button, summary });
  }
}

function refreshLaneSelector() {
  for (const entry of laneButtons) {
    entry.button.setAttribute("aria-pressed",
      String(Number(entry.button.dataset.lane) === selectedLane));
  }
  ui.laneSelectionName.textContent = LANE_DEFS[selectedLane].name;
}

export function applyLaneVisibility() {
  const def = LANE_DEFS[selectedLane];
  const show = (element, visible) => {
    element.hidden = !visible;
    element.inert = !visible;
  };
  show(ui.harmonicGridControl, def.engine === "harmonic");
  show(ui.harmonicInspectorControl, def.engine === "harmonic");
  show(ui.textureLaneControl, def.engine === "texture");
  show(ui.textureStepControl, def.engine === "texture");
  show(ui.percussionLanesControl, def.engine === "percussion");
  show(ui.percussionStepControl, def.engine === "percussion");
  if (def.engine === "texture") {
    show(ui.texLane1Steps, def.lane === 0);
    show(ui.texLane2Steps, def.lane === 1);
  }
  for (const control of percussionLaneControls) {
    show(control.card, def.engine === "percussion" &&
      Number(control.card.dataset.lane) === def.lane);
  }
}

export function rebuildSelectedEditors() {
  const def = LANE_DEFS[selectedLane];
  if (def.engine === "harmonic") {
    buildHarmonicGrid();
    buildHarmonicEditor();
  } else if (def.engine === "texture") {
    buildTextureGrid(def.lane);
    buildTextureEditor();
  } else {
    buildPercussionGrid(def.lane);
    buildPercussionEditor();
  }
}

function refreshSelectedStepHighlight() {
  const def = LANE_DEFS[selectedLane];
  let grid = null;
  if (def.engine === "harmonic") {
    grid = ui.laneSteps;
  } else if (def.engine === "texture") {
    grid = def.lane === 0 ? ui.texLane1Steps : ui.texLane2Steps;
  } else {
    const control = percussionLaneControls[def.lane];
    grid = control ? control.steps : null;
  }
  if (!grid) {
    return;
  }
  const step = laneSelectedSteps[selectedLane];
  for (const button of grid.querySelectorAll("button")) {
    button.classList.toggle("current", Number(button.dataset.step) === step);
  }
}

function selectLane(slot) {
  if (slot === selectedLane) {
    return;
  }
  selectedLane = slot;
  disarmLaneClear();
  applyLaneVisibility();
  refreshLaneSelector();
  renderLaneShell(clientState || {}, true);
  ui.rhythmLaneLabel.textContent = LANE_DEFS[selectedLane].name;
  if (clientState) {
    syncRhythmLaneControls(clientState, true);
  }
  rebuildSelectedEditors();
}

function sendRhythmLaneParam(field, value) {
  sendAction(() => client.setParam(
    Core.laneParam(selectedLane, field), value));
}

function syncRhythmLaneControls(state, force = false) {
  const lane = selectedLane;
  if (force || document.activeElement !== ui.rhythmProbability) {
    ui.rhythmProbability.value = String(state.laneProbability?.[lane] ?? 100);
  }
  if (force || document.activeElement !== ui.rhythmVelocityVariation) {
    ui.rhythmVelocityVariation.value = String(
      state.laneVelocityVariation?.[lane] ?? 0);
  }
  if (force || document.activeElement !== ui.rhythmRatchet) {
    ui.rhythmRatchet.value = String(state.laneRatchet?.[lane] ?? 1);
  }
  if (force || document.activeElement !== ui.rhythmSwing) {
    ui.rhythmSwing.value = String(state.laneSwing?.[lane] ?? 0);
  }
  if (force || document.activeElement !== ui.rhythmMicrotiming) {
    ui.rhythmMicrotiming.value = String(state.laneMicrotiming?.[lane] ?? 0);
  }
  if (force || document.activeElement !== ui.rhythmSeed) {
    ui.rhythmSeed.value = String(state.laneSeed?.[lane] ?? 0);
  }
  if (force || document.activeElement !== ui.rhythmEuclidEnabled) {
    ui.rhythmEuclidEnabled.checked =
      Boolean(state.laneEuclideanEnabled?.[lane] ?? 0);
  }
}

function renderRhythmLane(state) {
  ui.rhythmLaneLabel.textContent = LANE_DEFS[selectedLane].name;
  syncRhythmLaneControls(state);
}

function applyEuclideanMask() {
  const steps = Math.max(1, Math.min(64,
    Math.round(Number(ui.rhythmEuclidSteps.value) || 16)));
  const pulses = Math.max(0, Math.min(steps,
    Math.round(Number(ui.rhythmEuclidPulses.value) || 0)));
  const rotation = Math.max(0, Math.min(63,
    Math.round(Number(ui.rhythmEuclidRotation.value) || 0)));
  ui.rhythmEuclidSteps.value = String(steps);
  ui.rhythmEuclidPulses.value = String(pulses);
  ui.rhythmEuclidRotation.value = String(rotation);
  const mask = Core.euclideanMask(steps, pulses, rotation);
  const low = Number(mask & 0xffffffffn) | 0;
  const high = Number((mask >> 32n) & 0xffffffffn) | 0;
  sendRhythmLaneParam(Core.LANE.EUCLID_ENABLED, 1);
  sendRhythmLaneParam(Core.LANE.EUCLID_MASK_LO, low);
  sendRhythmLaneParam(Core.LANE.EUCLID_MASK_HI, high);
  ui.rhythmEuclidEnabled.checked = true;
}

function textureCurrentStep(lane) {
  const steps = textureLanes[lane];
  const index = laneSelectedSteps[textureSlotOf(lane)];
  return steps[index] || emptyTextureStep();
}

function buildTextureGrid(lane) {
  const slot = textureSlotOf(lane);
  const grid = lane === 0 ? ui.texLane1Steps : ui.texLane2Steps;
  const length = laneLengthCache[slot];
  const range = pageRange(length, lanePages[slot]);
  lanePages[slot] = range.page;
  grid.replaceChildren();
  for (let index = range.start; index < range.end; index += 1) {
    const step = normalizeTextureStep(textureLanes[lane][index]);
    textureLanes[lane][index] = step;
    const button = document.createElement("button");
    button.type = "button";
    button.dataset.step = String(index);
    const flags = textureFlagText(step.flags);
    button.textContent = `${String(index + 1).padStart(2, "0")}${flags ? `\n${flags}` : ""}`;
    button.classList.toggle("has-notes", step.flags !== 0);
    button.classList.toggle("current", index === laneSelectedSteps[slot]);
    button.disabled = !client;
    button.addEventListener("click", () => selectTextureStep(lane, index));
    grid.append(button);
  }
  ui.textureLaneName.textContent = LANE_DEFS[selectedLane].name;
  renderPager(ui.texPager, ui.texPageOut, ui.texPagePrev, ui.texPageNext,
    length, range.page, range.pages);
}

function buildTextureEditor() {
  const def = LANE_DEFS[selectedLane];
  const lane = def.lane;
  const slot = def.slot;
  const length = laneLengthCache[slot];
  laneSelectedSteps[slot] = Math.max(0, Math.min(length - 1,
    laneSelectedSteps[slot]));
  ui.texStepIndex.replaceChildren();
  for (let index = 0; index < length; index += 1) {
    const option = document.createElement("option");
    option.value = String(index);
    option.textContent = String(index + 1);
    ui.texStepIndex.append(option);
  }
  ui.texStepIndex.value = String(laneSelectedSteps[slot]);
  renderTextureStepInspector(lane);
}

function renderTextureStepInspector(lane) {
  const def = LANE_DEFS[selectedLane];
  const slot = def.slot;
  const step = textureCurrentStep(lane);
  ui.texStepGate.checked = Boolean(step.flags & Core.TEXTURE_STEP.GATE);
  ui.texStepBurstFlag.checked = Boolean(step.flags & Core.TEXTURE_STEP.BURST);
  ui.texStepFilter.checked = Boolean(step.flags & Core.TEXTURE_STEP.FILTER);
  ui.texStepHold.checked = Boolean(step.flags & Core.TEXTURE_STEP.HOLD);
  textureStepControls.texStepVelocity.setValueRebind(step.velocity);
  textureStepControls.texStepCutoff.setValueRebind(step.cutoff);
  textureStepControls.texStepResonance.setValueRebind(step.resonance);
  textureStepControls.texStepBurst.setValueRebind(step.burst);
  textureStepControls.texStepHoldValue.setValueRebind(step.hold);
  const filterOn = Boolean(step.flags & Core.TEXTURE_STEP.FILTER);
  const burstOn = Boolean(step.flags & Core.TEXTURE_STEP.BURST);
  const holdOn = Boolean(step.flags & Core.TEXTURE_STEP.HOLD);
  for (const [id, active] of [
    ["texStepCutoff", filterOn],
    ["texStepResonance", filterOn],
    ["texStepBurst", burstOn],
    ["texStepHoldValue", holdOn],
  ]) {
    textureStepControls[id].root.classList.toggle("ctl-inactive", !active);
  }
  ui.texStepLabel.textContent =
    `${def.name} / step ${laneSelectedSteps[slot] + 1}`;
}

function selectTextureStep(lane, index) {
  const slot = textureSlotOf(lane);
  laneSelectedSteps[slot] = index;
  lanePages[slot] = pageOfStep(index);
  if (slot !== selectedLane) {
    selectLane(slot);
    return;
  }
  buildTextureGrid(lane);
  buildTextureEditor();
}

function sendTextureStep(lane, index) {
  const step = normalizeTextureStep(textureLanes[lane][index]);
  textureLanes[lane][index] = step;
  sendAction(() => client.setTextureSteps(lane, index, [step]));
}

const textureStepSendTimers = new Map();

function scheduleTextureStepSend(lane, index) {
  const step = normalizeTextureStep(textureLanes[lane][index]);
  textureLanes[lane][index] = step;
  const key = `${lane}:${index}`;
  clearTimeout(textureStepSendTimers.get(key));
  textureStepSendTimers.set(key, setTimeout(() => {
    textureStepSendTimers.delete(key);
    sendAction(() => client.setTextureSteps(lane, index, [step]));
  }, 100));
}

function updateTextureStep(mutate) {
  const lane = LANE_DEFS[selectedLane].lane;
  const slot = selectedLane;
  const step = textureCurrentStep(lane);
  mutate(step);
  textureLanes[lane][laneSelectedSteps[slot]] =
    normalizeTextureStep(step);
  sendTextureStep(lane, laneSelectedSteps[slot]);
  buildTextureGrid(lane);
  buildTextureEditor();
}

function updateTextureStepValue(field, value) {
  const lane = LANE_DEFS[selectedLane].lane;
  const slot = selectedLane;
  const index = laneSelectedSteps[slot];
  const step = textureCurrentStep(lane);
  step[field] = value;
  textureLanes[lane][index] = normalizeTextureStep(step);
  scheduleTextureStepSend(lane, index);
}

export function requestTextureLanes() {
  if (!client) {
    return;
  }
  for (let lane = 0; lane < Core.TEXTURE_LANE_COUNT; lane += 1) {
    for (let start = 0; start < 64; start += 16) {
      sendAction(() => client.getTextureLane(lane, start, 16));
    }
  }
}

function percussionCurrentStep(lane) {
  const steps = percussionLanes[lane];
  const index = laneSelectedSteps[percussionSlotOf(lane)];
  return steps[index] || emptyPercussionStep();
}

function buildPercussionGrid(lane) {
  const control = percussionLaneControls[lane];
  if (!control) {
    return;
  }
  const slot = percussionSlotOf(lane);
  const grid = control.steps;
  const length = laneLengthCache[slot];
  const range = pageRange(length, lanePages[slot]);
  lanePages[slot] = range.page;
  grid.replaceChildren();
  for (let index = range.start; index < range.end; index += 1) {
    const step = normalizePercussionStep(percussionLanes[lane][index]);
    percussionLanes[lane][index] = step;
    const button = document.createElement("button");
    button.type = "button";
    button.dataset.step = String(index);
    const flags = percussionFlagText(step.flags);
    button.textContent = `${String(index + 1).padStart(2, "0")}${flags ? `\n${flags}` : ""}`;
    button.classList.toggle("has-notes", step.flags !== 0);
    button.classList.toggle("current", index === laneSelectedSteps[slot]);
    button.disabled = !client;
    button.addEventListener("click", () => selectPercussionStep(lane, index));
    grid.append(button);
  }
  ui.percussionLaneName.textContent = LANE_DEFS[selectedLane].name;
  renderPager(ui.percPager, ui.percPageOut, ui.percPagePrev,
    ui.percPageNext, length, range.page, range.pages);
}

function buildPercussionEditor() {
  const def = LANE_DEFS[selectedLane];
  const lane = def.lane;
  const slot = def.slot;
  const length = laneLengthCache[slot];
  laneSelectedSteps[slot] = Math.max(0, Math.min(length - 1,
    laneSelectedSteps[slot]));
  ui.percStepIndex.replaceChildren();
  for (let index = 0; index < length; index += 1) {
    const option = document.createElement("option");
    option.value = String(index);
    option.textContent = String(index + 1);
    ui.percStepIndex.append(option);
  }
  ui.percStepIndex.value = String(laneSelectedSteps[slot]);
  renderPercussionStepInspector(lane);
}

function renderPercussionStepInspector(lane) {
  const def = LANE_DEFS[selectedLane];
  const slot = def.slot;
  const step = percussionCurrentStep(lane);
  ui.percStepGate.checked = Boolean(step.flags & Core.PERCUSSION_STEP.GATE);
  ui.percStepAccent.checked = Boolean(step.flags & Core.PERCUSSION_STEP.ACCENT);
  percussionStepControls.percStepVelocity.setValueRebind(step.velocity);
  percussionStepControls.percStepTune.setValueRebind(step.tune);
  percussionStepControls.percStepDecay.setValueRebind(step.decay);
  percussionStepControls.percStepTone.setValueRebind(step.tone);
  percussionStepControls.percStepDirt.setValueRebind(step.dirt);
  ui.percStepLabel.textContent =
    `${def.name} / step ${laneSelectedSteps[slot] + 1}`;
}

function selectPercussionStep(lane, index) {
  const slot = percussionSlotOf(lane);
  laneSelectedSteps[slot] = index;
  lanePages[slot] = pageOfStep(index);
  if (slot !== selectedLane) {
    selectLane(slot);
    return;
  }
  buildPercussionGrid(lane);
  buildPercussionEditor();
}

function sendPercussionStep(lane, index) {
  const step = normalizePercussionStep(percussionLanes[lane][index]);
  percussionLanes[lane][index] = step;
  sendAction(() => client.setPercussionSteps(lane, index, [step]));
}

const percussionStepSendTimers = new Map();

function schedulePercussionStepSend(lane, index) {
  const step = normalizePercussionStep(percussionLanes[lane][index]);
  percussionLanes[lane][index] = step;
  const key = `${lane}:${index}`;
  clearTimeout(percussionStepSendTimers.get(key));
  percussionStepSendTimers.set(key, setTimeout(() => {
    percussionStepSendTimers.delete(key);
    sendAction(() => client.setPercussionSteps(lane, index, [step]));
  }, 100));
}

function updatePercussionStepValue(field, value) {
  const lane = LANE_DEFS[selectedLane].lane;
  const slot = selectedLane;
  const index = laneSelectedSteps[slot];
  const step = percussionCurrentStep(lane);
  step[field] = value;
  percussionLanes[lane][index] = normalizePercussionStep(step);
  schedulePercussionStepSend(lane, index);
}

function updatePercussionStep(mutate) {
  const lane = LANE_DEFS[selectedLane].lane;
  const slot = selectedLane;
  const step = percussionCurrentStep(lane);
  mutate(step);
  percussionLanes[lane][laneSelectedSteps[slot]] =
    normalizePercussionStep(step);
  sendPercussionStep(lane, laneSelectedSteps[slot]);
  buildPercussionGrid(lane);
  buildPercussionEditor();
}

export function requestPercussionLanes() {
  if (!client) {
    return;
  }
  for (let lane = 0; lane < Core.PERCUSSION_LANE_COUNT; lane += 1) {
    for (let start = 0; start < 64; start += 16) {
      sendAction(() => client.getPercussionLane(lane, start, 16));
    }
  }
}

ui.laneEnabled.addEventListener("change", () => {
  setLaneSettingForSlot(selectedLane, Core.LANE.ENABLED,
    ui.laneEnabled.checked ? 1 : 0);
});
ui.laneLength.addEventListener("change", () => {
  const length = Math.max(1, Math.min(64,
    Math.round(Number(ui.laneLength.value) || 16)));
  ui.laneLength.value = String(length);
  laneLengthCache[selectedLane] = length;
  laneSelectedSteps[selectedLane] =
    Math.min(laneSelectedSteps[selectedLane], length - 1);
  rebuildSelectedEditors();
  setLaneSettingForSlot(selectedLane, Core.LANE.LENGTH, length);
});
ui.laneDivision.addEventListener("change", () => {
  setLaneSettingForSlot(selectedLane, Core.LANE.DIVISION,
    Number(ui.laneDivision.value));
});
ui.laneDirection.addEventListener("change", () => {
  setLaneSettingForSlot(selectedLane, Core.LANE.DIRECTION,
    Number(ui.laneDirection.value));
});
ui.laneClear.addEventListener("click", () => {
  if (!client) {
    return;
  }
  if (!laneClearArmed) {
    laneClearArmed = true;
    ui.laneClear.textContent = "Confirm clear lane";
    ui.laneClear.classList.add("armed");
    ui.laneClear.dataset.armed = "true";
    clearTimeout(laneClearTimer);
    laneClearTimer = setTimeout(disarmLaneClear, 4000);
    return;
  }
  disarmLaneClear();
  clearSelectedLane();
});
ui.lanePagePrev.addEventListener("click", () => {
  lanePages[selectedLane] = Math.max(0, lanePages[selectedLane] - 1);
  rebuildSelectedEditors();
});
ui.lanePageNext.addEventListener("click", () => {
  lanePages[selectedLane] = Math.min(pageCount(laneLengthCache[selectedLane]) - 1,
    lanePages[selectedLane] + 1);
  rebuildSelectedEditors();
});
ui.stepIndex.addEventListener("change", () => {
  selectHarmonicStep(selectedLane, Number(ui.stepIndex.value));
});
ui.stepOctave.addEventListener("change", buildHarmonicNotes);
ui.stepVelocity.addEventListener("change", () => {
  const step = currentHarmonicStep(selectedLane);
  step.velocity = Math.max(1, Math.min(127, Math.round(Number(ui.stepVelocity.value) || 100)));
  sendHarmonicStep(selectedLane, laneSelectedSteps[selectedLane]);
});
ui.stepClear.addEventListener("click", () => {
  const slot = selectedLane;
  harmonicDataOf(slot)[laneSelectedSteps[slot]] = emptyStep();
  sendHarmonicStep(slot, laneSelectedSteps[slot]);
  buildHarmonicGrid();
  buildHarmonicNotes();
});
ui.stepAudition.addEventListener("click", () => {
  const step = currentHarmonicStep(selectedLane);
  if (!client || step.notes.length === 0) {
    return;
  }
  for (const note of step.notes) {
    sendAction(() => client.noteOn(note, step.velocity));
  }
  setTimeout(() => {
    for (const note of step.notes) {
      sendAction(() => client.noteOff(note));
    }
  }, 350);
});
ui.rhythmEuclidEnabled.addEventListener("change", () => {
  sendRhythmLaneParam(Core.LANE.EUCLID_ENABLED,
    ui.rhythmEuclidEnabled.checked ? 1 : 0);
});
ui.rhythmProbability.addEventListener("change", () => {
  sendRhythmLaneParam(Core.LANE.PROBABILITY,
    Math.max(0, Math.min(100,
      Math.round(Number(ui.rhythmProbability.value) || 0))));
});
ui.rhythmVelocityVariation.addEventListener("change", () => {
  sendRhythmLaneParam(Core.LANE.VELOCITY_VARIATION,
    Math.max(0, Math.min(127,
      Math.round(Number(ui.rhythmVelocityVariation.value) || 0))));
});
ui.rhythmRatchet.addEventListener("change", () => {
  sendRhythmLaneParam(Core.LANE.RATCHET,
    Math.max(1, Math.min(8,
      Math.round(Number(ui.rhythmRatchet.value) || 1))));
});
ui.rhythmSwing.addEventListener("change", () => {
  sendRhythmLaneParam(Core.LANE.SWING,
    Math.max(0, Math.min(100,
      Math.round(Number(ui.rhythmSwing.value) || 0))));
});
ui.rhythmMicrotiming.addEventListener("change", () => {
  sendRhythmLaneParam(Core.LANE.MICROTIMING,
    Math.max(-1000, Math.min(1000,
      Math.round(Number(ui.rhythmMicrotiming.value) || 0))));
});
ui.rhythmSeed.addEventListener("change", () => {
  sendRhythmLaneParam(Core.LANE.SEED,
    Math.max(0, Math.min(4294967295,
      Math.round(Number(ui.rhythmSeed.value) || 0))));
});
ui.rhythmEuclidApply.addEventListener("click", applyEuclideanMask);
ui.rhythmSeedRandomize.addEventListener("click", () => {
  const seed = Math.floor(Math.random() * 0x100000000);
  ui.rhythmSeed.value = String(seed);
  sendRhythmLaneParam(Core.LANE.SEED, seed);
});

ui.texStepIndex.addEventListener("change", () => {
  selectTextureStep(LANE_DEFS[selectedLane].lane,
    Number(ui.texStepIndex.value));
});
ui.texPagePrev.addEventListener("click", () => {
  lanePages[selectedLane] = Math.max(0, lanePages[selectedLane] - 1);
  rebuildSelectedEditors();
});
ui.texPageNext.addEventListener("click", () => {
  lanePages[selectedLane] = Math.min(pageCount(laneLengthCache[selectedLane]) - 1,
    lanePages[selectedLane] + 1);
  rebuildSelectedEditors();
});
ui.texStepGate.addEventListener("change", () => {
  updateTextureStep((step) => {
    step.flags = ui.texStepGate.checked
      ? step.flags | Core.TEXTURE_STEP.GATE
      : step.flags & ~Core.TEXTURE_STEP.GATE;
  });
});
ui.texStepBurstFlag.addEventListener("change", () => {
  updateTextureStep((step) => {
    step.flags = ui.texStepBurstFlag.checked
      ? step.flags | Core.TEXTURE_STEP.BURST
      : step.flags & ~Core.TEXTURE_STEP.BURST;
  });
});
ui.texStepFilter.addEventListener("change", () => {
  updateTextureStep((step) => {
    step.flags = ui.texStepFilter.checked
      ? step.flags | Core.TEXTURE_STEP.FILTER
      : step.flags & ~Core.TEXTURE_STEP.FILTER;
  });
});
ui.texStepHold.addEventListener("change", () => {
  updateTextureStep((step) => {
    step.flags = ui.texStepHold.checked
      ? step.flags | Core.TEXTURE_STEP.HOLD
      : step.flags & ~Core.TEXTURE_STEP.HOLD;
  });
});
ui.texStepClear.addEventListener("click", () => {
  updateTextureStep((step) => {
    step.flags = 0;
  });
});

ui.percStepIndex.addEventListener("change", () => {
  selectPercussionStep(LANE_DEFS[selectedLane].lane,
    Number(ui.percStepIndex.value));
});
ui.percPagePrev.addEventListener("click", () => {
  lanePages[selectedLane] = Math.max(0, lanePages[selectedLane] - 1);
  rebuildSelectedEditors();
});
ui.percPageNext.addEventListener("click", () => {
  lanePages[selectedLane] = Math.min(pageCount(laneLengthCache[selectedLane]) - 1,
    lanePages[selectedLane] + 1);
  rebuildSelectedEditors();
});
ui.percStepGate.addEventListener("change", () => {
  updatePercussionStep((step) => {
    step.flags = ui.percStepGate.checked
      ? step.flags | Core.PERCUSSION_STEP.GATE
      : step.flags & ~Core.PERCUSSION_STEP.GATE;
  });
});
ui.percStepAccent.addEventListener("change", () => {
  updatePercussionStep((step) => {
    step.flags = ui.percStepAccent.checked
      ? step.flags | Core.PERCUSSION_STEP.ACCENT
      : step.flags & ~Core.PERCUSSION_STEP.ACCENT;
  });
});
ui.percStepClear.addEventListener("click", () => {
  updatePercussionStep((step) => {
    step.flags = 0;
  });
});

export function receiveLaneChunk(chunk) {
  const targetSteps = chunk.lane === Core.LANE_HARMONIC_SECOND
    ? lane2Steps : laneSteps;
  for (let index = 0; index < chunk.count; index += 1) {
    const target = chunk.start + index;
    if (target < targetSteps.length) {
      targetSteps[target] = normalizeStep(chunk.steps[index]);
    }
  }
  const def = LANE_DEFS[selectedLane];
  if (def.engine === "harmonic" && def.lane === chunk.lane) {
    buildHarmonicGrid();
    buildHarmonicEditor();
  }
}

export function receiveTextureLaneChunk(chunk) {
  for (let index = 0; index < chunk.count; index += 1) {
    const target = chunk.start + index;
    if (target < Core.TEXTURE_MAX_STEPS) {
      textureLanes[chunk.lane][target] =
        normalizeTextureStep(chunk.steps[index]);
    }
  }
  const def = LANE_DEFS[selectedLane];
  if (def.engine === "texture" && def.lane === chunk.lane) {
    buildTextureGrid(def.lane);
    buildTextureEditor();
  }
}

export function receivePercussionLaneChunk(chunk) {
  for (let index = 0; index < chunk.count; index += 1) {
    const target = chunk.start + index;
    if (target < Core.PERCUSSION_MAX_STEPS) {
      percussionLanes[chunk.lane][target] =
        normalizePercussionStep(chunk.steps[index]);
    }
  }
  const def = LANE_DEFS[selectedLane];
  if (def.engine === "percussion" && def.lane === chunk.lane) {
    buildPercussionGrid(def.lane);
    buildPercussionEditor();
  }
}

export function renderSequencerState(state) {
  const previousSelectedLength = laneLengthCache[selectedLane];
  renderLaneSummaries(state);
  renderLaneShell(state);
  if (laneLengthCache[selectedLane] !== previousSelectedLength) {
    rebuildSelectedEditors();
  } else {
    refreshSelectedStepHighlight();
  }
  renderRhythmLane(state);
}

export function initSequencer() {
  createTextureStepControls();
  createPercussionStepControls();
  buildLaneSelector();
  applyLaneVisibility();
  rebuildSelectedEditors();
  registerControlPart((enabled) => {
    for (const element of [
      ui.laneEnabled, ui.laneLength, ui.laneDivision, ui.laneDirection,
      ui.laneClear, ui.stepIndex, ui.stepOctave, ui.stepVelocity,
      ui.stepClear, ui.stepAudition, ui.lanePagePrev, ui.lanePageNext,
      ui.texPagePrev, ui.texPageNext, ui.percPagePrev, ui.percPageNext,
      ui.rhythmEuclidEnabled, ui.rhythmProbability,
      ui.rhythmVelocityVariation, ui.rhythmRatchet, ui.rhythmSwing,
      ui.rhythmMicrotiming, ui.rhythmSeed, ui.rhythmEuclidSteps,
      ui.rhythmEuclidPulses, ui.rhythmEuclidRotation,
      ui.rhythmEuclidApply, ui.rhythmSeedRandomize, ui.texStepIndex,
      ui.texStepGate, ui.texStepBurstFlag, ui.texStepFilter, ui.texStepHold,
      ui.texStepClear, ui.percStepIndex, ui.percStepGate, ui.percStepAccent,
      ui.percStepClear,
    ]) {
      element.disabled = !enabled;
    }
    for (const widget of [
      ...Object.values(textureStepControls),
      ...Object.values(percussionStepControls),
    ]) {
      widget.setDisabled(!enabled);
    }
    for (const entry of laneButtons) {
      entry.button.disabled = !enabled;
    }
  });
}
