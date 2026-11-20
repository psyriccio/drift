// FX & Mod workspace: delay, reverb and the modulation matrix.

import * as Core from "../core/index.js";
import {
  client, ui,
} from "./session.js";
import {
  LFO_SHAPE_NAMES, MOD_DEST_NAMES, MOD_SOURCE_NAMES, millihzFormat,
  modulationPercent, texturePercentQ15,
} from "./helpers.js";
import {
  registerControlPart, setIfIdle,
} from "./shell.js";
import {
  sendAction, sendParam,
} from "./commands.js";

const modLfoControls = [];
const modWalkControls = [];
const modShControls = [];
const modCcControls = [];
const modSlotControls = [];
const modAmountWidgets = [];
const modControls = [];

const fxControls = {};
const fxControlSpecs = [
  {
    kind: "fader", id: "delayHarmonicSend", label: "Harmonic send",
    min: 0, max: 100, step: 1, value: 0, resetValue: 0, size: "medium",
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.DELAY_HARMONIC_SEND, texturePercentQ15(percent),
        "delayHarmonicSend");
    },
  },
  {
    kind: "fader", id: "delayTextureSend", label: "Texture send",
    min: 0, max: 100, step: 1, value: 0, resetValue: 0, size: "medium",
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.DELAY_TEXTURE_SEND, texturePercentQ15(percent),
        "delayTextureSend");
    },
  },
  {
    kind: "fader", id: "delayPercussionSend", label: "Percussion send",
    min: 0, max: 100, step: 1, value: 0, resetValue: 0, size: "medium",
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.DELAY_PERCUSSION_SEND, texturePercentQ15(percent),
        "delayPercussionSend");
    },
  },
  {
    kind: "knob", id: "delayTime", label: "Time",
    min: 1, max: 279, step: 1, value: 120, resetValue: 120, size: "medium",
    format: (ms) => `${ms} ms`,
    onInput: (ms) => {
      sendParam(Core.PARAM.DELAY_TIME_MS, ms, "delayTime");
    },
  },
  {
    kind: "knob", id: "delayFeedback", label: "Feedback",
    min: 0, max: 100, step: 1, value: 46, resetValue: 46, size: "medium",
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.DELAY_FEEDBACK,
        Math.round((percent * 30000) / 100), "delayFeedback");
    },
  },
  {
    kind: "knob", id: "delayDamping", label: "Damping",
    min: 0, max: 100, step: 1, value: 37, resetValue: 37, size: "medium",
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.DELAY_DAMPING, texturePercentQ15(percent),
        "delayDamping");
    },
  },
  {
    kind: "fader", id: "delayWet", label: "Wet mix",
    min: 0, max: 100, step: 1, value: 31, resetValue: 31, size: "medium",
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.DELAY_WET, texturePercentQ15(percent),
        "delayWet");
    },
  },
  {
    kind: "knob", id: "delayModDepth", label: "Mod depth",
    min: 0, max: 20, step: 1, value: 2, resetValue: 2, size: "medium",
    format: (ms) => `${ms} ms`,
    onInput: (ms) => {
      sendParam(Core.PARAM.DELAY_MOD_DEPTH_MS, ms, "delayModDepth");
    },
  },
  {
    kind: "knob", id: "delayModRate", label: "Mod rate",
    min: 0, max: 5000, step: 10, value: 120, resetValue: 120,
    size: "medium", format: millihzFormat,
    onInput: (millihz) => {
      sendParam(Core.PARAM.DELAY_MOD_RATE_MILLIHZ, millihz,
        "delayModRate");
    },
  },
  {
    kind: "fader", id: "reverbHarmonicSend", label: "Harmonic send",
    min: 0, max: 100, step: 1, value: 0, resetValue: 0, size: "medium",
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.REVERB_HARMONIC_SEND, texturePercentQ15(percent),
        "reverbHarmonicSend");
    },
  },
  {
    kind: "fader", id: "reverbTextureSend", label: "Texture send",
    min: 0, max: 100, step: 1, value: 0, resetValue: 0, size: "medium",
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.REVERB_TEXTURE_SEND, texturePercentQ15(percent),
        "reverbTextureSend");
    },
  },
  {
    kind: "fader", id: "reverbPercussionSend", label: "Percussion send",
    min: 0, max: 100, step: 1, value: 0, resetValue: 0, size: "medium",
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.REVERB_PERCUSSION_SEND,
        texturePercentQ15(percent), "reverbPercussionSend");
    },
  },
  {
    kind: "knob", id: "reverbSize", label: "Size",
    min: 0, max: 100, step: 1, value: 60, resetValue: 60, size: "medium",
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.REVERB_SIZE, percent, "reverbSize");
    },
  },
  {
    kind: "knob", id: "reverbDamping", label: "Damping",
    min: 0, max: 100, step: 1, value: 43, resetValue: 43, size: "medium",
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.REVERB_DAMPING, texturePercentQ15(percent),
        "reverbDamping");
    },
  },
  {
    kind: "fader", id: "reverbWet", label: "Wet mix",
    min: 0, max: 100, step: 1, value: 37, resetValue: 37, size: "medium",
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.REVERB_WET, texturePercentQ15(percent),
        "reverbWet");
    },
  },
  {
    kind: "knob", id: "reverbModDepth", label: "Mod depth",
    min: 0, max: 10, step: 1, value: 3, resetValue: 3, size: "medium",
    format: (ms) => `${ms} ms`,
    onInput: (ms) => {
      sendParam(Core.PARAM.REVERB_MOD_DEPTH_MS, ms, "reverbModDepth");
    },
  },
  {
    kind: "knob", id: "reverbModRate", label: "Mod rate",
    min: 0, max: 1000, step: 10, value: 80, resetValue: 80,
    size: "medium", format: millihzFormat,
    onInput: (millihz) => {
      sendParam(Core.PARAM.REVERB_MOD_RATE_MILLIHZ, millihz,
        "reverbModRate");
    },
  },
];
function createFxControls() {
  for (const spec of fxControlSpecs) {
    const create = spec.kind === "fader"
      ? window.DriftControls.createFader
      : window.DriftControls.createKnob;
    const widget = create({ disabled: true, ...spec });
    document.getElementById(`${spec.id}Host`).append(widget.root);
    fxControls[spec.id] = widget;
  }
}

function addModControl(element) {
  modControls.push(element);
  element.disabled = !client;
  return element;
}

function modSourceGroup(title) {
  const group = document.createElement("details");
  group.className = "mod-source-group";
  const summary = document.createElement("summary");
  summary.textContent = title;
  group.append(summary);
  return group;
}

function modSourceTitle(row, name) {
  const title = document.createElement("span");
  title.className = "mod-source-name";
  title.textContent = name;
  row.append(title);
}

function modNumberField(row, text, min, max, step, value, id) {
  const label = document.createElement("label");
  label.className = "toggle";
  label.append(document.createTextNode(`${text} `));
  const input = addModControl(document.createElement("input"));
  input.type = "number";
  input.min = String(min);
  input.max = String(max);
  input.step = String(step);
  input.value = String(value);
  input.id = id;
  label.append(input);
  row.append(label);
  return input;
}

function modLiveValue(row, id, name) {
  const value = document.createElement("output");
  value.id = id;
  value.className = "mod-live-value";
  value.setAttribute("aria-label", `${name} live value`);
  value.textContent = "0%";
  row.append(value);
  return value;
}

export function buildModulationPanel() {
  ui.modSourcesHost.replaceChildren();
  ui.modMatrixHost.replaceChildren();
  modLfoControls.length = 0;
  modWalkControls.length = 0;
  modShControls.length = 0;
  modCcControls.length = 0;
  modSlotControls.length = 0;
  modAmountWidgets.length = 0;
  modControls.length = 0;

  const lfoGroup = modSourceGroup("LFOs");
  for (let index = 0; index < 4; index += 1) {
    const row = document.createElement("div");
    row.className = "mod-source-row";
    modSourceTitle(row, `LFO ${index + 1}`);
    const rate = modNumberField(row, "Rate mHz", 1, 40000, 1,
      [50, 73, 110, 157][index], `modLfoRate${index}`);
    const shapeLabel = document.createElement("label");
    shapeLabel.className = "toggle";
    shapeLabel.append(document.createTextNode("Shape "));
    const shape = addModControl(document.createElement("select"));
    shape.id = `modLfoShape${index}`;
    LFO_SHAPE_NAMES.forEach((name, value) => {
      const option = document.createElement("option");
      option.value = String(value);
      option.textContent = name;
      shape.append(option);
    });
    shape.value = String([0, 1, 2, 4][index]);
    shapeLabel.append(shape);
    row.append(shapeLabel);
    const phase = modNumberField(row, "Phase", 0, 359, 1,
      [0, 90, 180, 270][index], `modLfoPhase${index}`);
    const value = modLiveValue(row, `modLfoValue${index}`,
      `LFO ${index + 1}`);
    rate.addEventListener("change", () => sendAction(() =>
      client.setParam(Core.modLfoParam(index, Core.PARAM.MOD_LFO_RATE),
        Number(rate.value))));
    shape.addEventListener("change", () => sendAction(() =>
      client.setParam(Core.modLfoParam(index, Core.PARAM.MOD_LFO_SHAPE),
        Number(shape.value))));
    phase.addEventListener("change", () => sendAction(() =>
      client.setParam(Core.modLfoParam(index, Core.PARAM.MOD_LFO_PHASE),
        Number(phase.value))));
    lfoGroup.append(row);
    modLfoControls.push({ rate, shape, phase, value });
  }

  const walkGroup = modSourceGroup("Random walks");
  for (let index = 0; index < 2; index += 1) {
    const row = document.createElement("div");
    row.className = "mod-source-row";
    modSourceTitle(row, `Walk ${index + 1}`);
    const rate = modNumberField(row, "Rate mHz", 1, 10000, 1,
      [40, 67][index], `modWalkRate${index}`);
    const seed = modNumberField(row, "Seed", 0, 4294967295, 1, 0,
      `modWalkSeed${index}`);
    const value = modLiveValue(row, `modWalkValue${index}`,
      `Walk ${index + 1}`);
    rate.addEventListener("change", () => sendAction(() =>
      client.setParam(Core.modWalkParam(index, Core.PARAM.MOD_WALK_RATE),
        Number(rate.value))));
    seed.addEventListener("change", () => sendAction(() =>
      client.setParam(Core.modWalkParam(index, Core.PARAM.MOD_WALK_SEED),
        Number(seed.value))));
    walkGroup.append(row);
    modWalkControls.push({ rate, seed, value });
  }

  const shGroup = modSourceGroup("Sample & hold");
  for (let index = 0; index < 2; index += 1) {
    const row = document.createElement("div");
    row.className = "mod-source-row";
    modSourceTitle(row, `S&H ${index + 1}`);
    const seed = modNumberField(row, "Seed", 0, 4294967295, 1, 0,
      `modShSeed${index}`);
    const value = modLiveValue(row, `modShValue${index}`,
      `S&H ${index + 1}`);
    seed.addEventListener("change", () => sendAction(() =>
      client.setParam(Core.modShParam(index), Number(seed.value))));
    shGroup.append(row);
    modShControls.push({ seed, value });
  }

  const ccGroup = modSourceGroup("MIDI CC");
  for (let index = 0; index < 4; index += 1) {
    const row = document.createElement("div");
    row.className = "mod-source-row";
    modSourceTitle(row, `MIDI CC ${index + 1}`);
    const number = modNumberField(row, "Controller", 0, 127, 1,
      16 + index, `modCcNumber${index}`);
    const value = modLiveValue(row, `modCcValue${index}`,
      `MIDI CC ${index + 1}`);
    number.addEventListener("change", () => sendAction(() =>
      client.setParam(Core.modCcParam(index), Number(number.value))));
    ccGroup.append(row);
    modCcControls.push({ number, value });
  }
  ui.modSourcesHost.append(lfoGroup, walkGroup, shGroup, ccGroup);

  const matrix = document.createElement("div");
  matrix.className = "mod-matrix";
  for (let index = 0; index < 8; index += 1) {
    const row = document.createElement("div");
    row.className = "mod-route";
    const title = document.createElement("span");
    title.className = "mod-route-name";
    title.textContent = `Route ${index + 1}`;
    row.append(title);
    const sourceLabel = document.createElement("label");
    sourceLabel.className = "toggle";
    sourceLabel.append(document.createTextNode("Source "));
    const source = addModControl(document.createElement("select"));
    source.id = `modSource${index}`;
    const noneOption = document.createElement("option");
    noneOption.value = String(Core.MOD_SOURCE.NONE);
    noneOption.textContent = "Off";
    source.append(noneOption);
    MOD_SOURCE_NAMES.forEach((name, valueIndex) => {
      const option = document.createElement("option");
      option.value = String(valueIndex);
      option.textContent = name;
      source.append(option);
    });
    source.value = String(Core.MOD_SOURCE.NONE);
    sourceLabel.append(source);
    row.append(sourceLabel);
    const destLabel = document.createElement("label");
    destLabel.className = "toggle";
    destLabel.append(document.createTextNode("Destination "));
    const destination = addModControl(document.createElement("select"));
    destination.id = `modDest${index}`;
    const noDest = document.createElement("option");
    noDest.value = String(Core.MOD_DEST.NONE);
    noDest.textContent = "Off";
    destination.append(noDest);
    MOD_DEST_NAMES.forEach((name, valueIndex) => {
      const option = document.createElement("option");
      option.value = String(valueIndex);
      option.textContent = name;
      destination.append(option);
    });
    destination.value = String(Core.MOD_DEST.NONE);
    destLabel.append(destination);
    row.append(destLabel);
    const amount = window.DriftControls.createKnob({
      id: `modAmount${index}`,
      label: `Route ${index + 1} amount`,
      min: -100,
      max: 100,
      step: 1,
      value: 0,
      neutral: 0,
      resetValue: 0,
      size: "compact",
      dragSpanPixels: 600,
      disabled: !client,
      format: (percent) => percent === 0
        ? "0%"
        : `${percent > 0 ? "+" : "-"}${Math.abs(percent)}%`,
      onInput: (percent) => {
        sendParam(Core.modSlotParam(index, Core.PARAM.MOD_SLOT_AMOUNT),
          Math.round((percent / 100) * 32767), `modAmount${index}`);
      },
    });
    row.append(amount.root);
    modAmountWidgets.push(amount);
    const bipolarLabel = document.createElement("label");
    bipolarLabel.className = "toggle";
    const bipolar = addModControl(document.createElement("input"));
    bipolar.type = "checkbox";
    bipolar.id = `modBipolar${index}`;
    bipolarLabel.append(bipolar, document.createTextNode(" Bipolar"));
    row.append(bipolarLabel);
    source.addEventListener("change", () => sendAction(() =>
      client.setParam(Core.modSlotParam(index, Core.PARAM.MOD_SLOT_SOURCE),
        Number(source.value))));
    destination.addEventListener("change", () => sendAction(() =>
      client.setParam(Core.modSlotParam(index, Core.PARAM.MOD_SLOT_DEST),
        Number(destination.value))));
    bipolar.addEventListener("change", () => sendAction(() =>
      client.setParam(Core.modSlotParam(index, Core.PARAM.MOD_SLOT_BIPOLAR),
        bipolar.checked ? 1 : 0)));
    matrix.append(row);
    modSlotControls.push({ source, destination, amount, bipolar });
  }
  ui.modMatrixHost.append(matrix);
}

export function renderModulation(state) {
  for (let index = 0; index < 4; index += 1) {
    const control = modLfoControls[index];
    if (!control) {
      continue;
    }
    setIfIdle(control.rate, state.modLfoRate?.[index] ?? 50);
    setIfIdle(control.shape, state.modLfoShape?.[index] ?? 0);
    setIfIdle(control.phase, state.modLfoPhase?.[index] ?? 0);
    control.value.textContent = modulationPercent(
      state.modSourceValue?.[Core.MOD_SOURCE.LFO1 + index], true);
  }
  for (let index = 0; index < 2; index += 1) {
    const control = modWalkControls[index];
    if (!control) {
      continue;
    }
    setIfIdle(control.rate, state.modWalkRate?.[index] ?? 40);
    setIfIdle(control.seed, state.modWalkSeed?.[index] ?? 0);
    control.value.textContent = modulationPercent(
      state.modSourceValue?.[Core.MOD_SOURCE.WALK1 + index], true);
  }
  for (let index = 0; index < 2; index += 1) {
    const control = modShControls[index];
    if (!control) {
      continue;
    }
    setIfIdle(control.seed, state.modShSeed?.[index] ?? 0);
    control.value.textContent = modulationPercent(
      state.modSourceValue?.[Core.MOD_SOURCE.SH1 + index], true);
  }
  for (let index = 0; index < 4; index += 1) {
    const control = modCcControls[index];
    if (!control) {
      continue;
    }
    setIfIdle(control.number, state.modCcController?.[index] ?? 16 + index);
    control.value.textContent = modulationPercent(
      state.modSourceValue?.[Core.MOD_SOURCE.CC1 + index], false);
  }
  let active = 0;
  for (let index = 0; index < 8; index += 1) {
    const control = modSlotControls[index];
    if (!control) {
      continue;
    }
    const source = state.modSlotSource?.[index] ?? Core.MOD_SOURCE.NONE;
    const destination = state.modSlotDestination?.[index] ?? Core.MOD_DEST.NONE;
    setIfIdle(control.source, source);
    setIfIdle(control.destination, destination);
    control.amount.setValueExternal(
      Math.round(((state.modSlotAmount?.[index] ?? 0) / 32767) * 100));
    if (document.activeElement !== control.bipolar) {
      control.bipolar.checked = Boolean(state.modSlotBipolar?.[index]);
    }
    if (source !== Core.MOD_SOURCE.NONE &&
        destination !== Core.MOD_DEST.NONE &&
        (state.modSlotAmount?.[index] ?? 0) !== 0) {
      active += 1;
    }
  }
  ui.modActivity.textContent = active === 0 ? "idle" : `${active} routes`;
}

export function renderFxState(state) {
    fxControls.delayHarmonicSend.setValueExternal(
      Core.levelPercent(state.delayHarmonicSend ?? 0));
    fxControls.delayTextureSend.setValueExternal(
      Core.levelPercent(state.delayTextureSend ?? 0));
    fxControls.delayPercussionSend.setValueExternal(
      Core.levelPercent(state.delayPercussionSend ?? 0));
    fxControls.delayTime.setValueExternal(state.delayTimeMs ?? 120);
    setIfIdle(ui.delayTaps, state.delayTaps ?? 4);
    setIfIdle(ui.delayMode, state.delayMode ?? Core.DELAY_MODE.PINGPONG);
    fxControls.delayFeedback.setValueExternal(
      Math.round(((state.delayFeedback ?? 15000) / 30000) * 100));
    fxControls.delayDamping.setValueExternal(
      Math.round(((state.delayDamping ?? 12000) / 32767) * 100));
    fxControls.delayWet.setValueExternal(
      Math.round(((state.delayWet ?? 10000) / 32767) * 100));
    fxControls.delayModDepth.setValueExternal(state.delayModDepthMs ?? 2);
    fxControls.delayModRate.setValueExternal(
      state.delayModRateMillihz ?? 120);
    const delayActive = Boolean((state.delayFlags ?? 0) & Core.DELAY_FLAGS.ACTIVE) ||
      (state.delayHarmonicSend ?? 0) > 0 ||
      (state.delayTextureSend ?? 0) > 0 ||
      (state.delayPercussionSend ?? 0) > 0;
    ui.delayActivity.textContent = delayActive
      ? `${state.delayMode === Core.DELAY_MODE.MULTITAP ? "multi" : "ping"}, ${state.delayTimeMs} ms`
      : "idle";
    fxControls.reverbHarmonicSend.setValueExternal(
      Core.levelPercent(state.reverbHarmonicSend ?? 0));
    fxControls.reverbTextureSend.setValueExternal(
      Core.levelPercent(state.reverbTextureSend ?? 0));
    fxControls.reverbPercussionSend.setValueExternal(
      Core.levelPercent(state.reverbPercussionSend ?? 0));
    fxControls.reverbSize.setValueExternal(state.reverbSize ?? 60);
    fxControls.reverbDamping.setValueExternal(
      Math.round(((state.reverbDamping ?? 14000) / 32767) * 100));
    fxControls.reverbModDepth.setValueExternal(state.reverbModDepthMs ?? 3);
    fxControls.reverbModRate.setValueExternal(
      state.reverbModRateMillihz ?? 80);
    fxControls.reverbWet.setValueExternal(
      Math.round(((state.reverbWet ?? 12000) / 32767) * 100));
    const reverbActive = Boolean((state.reverbFlags ?? 0) &
      Core.REVERB_FLAGS.ACTIVE) ||
      (state.reverbHarmonicSend ?? 0) > 0 ||
      (state.reverbTextureSend ?? 0) > 0 ||
      (state.reverbPercussionSend ?? 0) > 0;
    ui.reverbActivity.textContent = reverbActive
      ? `${state.reverbSize}%, ${Math.round(((state.reverbFeedback ?? 22600) / 31000) * 100)}% fb`
      : "idle";
  renderModulation(state);
}

ui.delayTaps.addEventListener("change", () => {
  sendAction(() => client.setParam(Core.PARAM.DELAY_TAPS,
    Math.max(1, Math.min(4, Math.round(Number(ui.delayTaps.value) || 4)))));
});
ui.delayMode.addEventListener("change", () => {
  sendAction(() => client.setParam(Core.PARAM.DELAY_MODE,
    Math.max(0, Math.min(1, Math.round(Number(ui.delayMode.value) || 0)))));
});

export function initFx() {
  createFxControls();
  buildModulationPanel();
  registerControlPart((enabled) => {
    for (const widget of [
      ...Object.values(fxControls), ...modAmountWidgets,
    ]) {
      widget.setDisabled(!enabled);
    }
    for (const element of [
      ui.delayTaps, ui.delayMode, ...modControls,
    ]) {
      element.disabled = !enabled;
    }
  });
}
