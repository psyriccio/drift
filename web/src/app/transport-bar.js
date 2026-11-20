// Transport bar: Play, Stop, Tempo, metronome level, variation, Master
// Volume and Panic. These controls stay reachable from every workspace.

import * as Core from "../core/index.js";
import {
  client, ui,
} from "./session.js";
import {
  texturePercentQ15,
} from "./helpers.js";
import {
  registerControlPart, setIfIdle,
} from "./shell.js";
import {
  sendAction, sendParam,
} from "./commands.js";
import {
  clearHeldNotes,
} from "./perform.js";

const variationButtons = [];
let masterFader = null;

function createMasterFader() {
  masterFader = window.DriftControls.createFader({
    id: "masterVolume",
    label: "Master volume",
    min: 0,
    max: 100,
    step: 1,
    value: 100,
    size: "medium",
    resetValue: 100,
    disabled: true,
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.MASTER_VOLUME, texturePercentQ15(percent),
        "masterVolume", 50);
    },
  });
  document.getElementById("masterFaderHost").append(masterFader.root);
}

export function buildVariationButtons() {
  ui.variationButtons.replaceChildren();
  variationButtons.length = 0;
  for (let index = 0; index < Core.VARIATION_COUNT; index += 1) {
    const button = document.createElement("button");
    button.type = "button";
    button.dataset.variation = String(index);
    button.textContent = String.fromCharCode(65 + index);
    button.disabled = true;
    button.addEventListener("click", () => {
      sendAction(() => client.setParam(Core.PARAM.VARIATION_SELECT, index));
    });
    ui.variationButtons.append(button);
    variationButtons.push(button);
  }
}

export function renderVariations(state) {
  const active = Math.max(0, Math.min(Core.VARIATION_COUNT - 1,
    state.variationActive ?? 0));
  const requested = state.variationRequested ?? Core.VARIATION_NONE;
  for (let index = 0; index < variationButtons.length; index += 1) {
    const button = variationButtons[index];
    const isActive = index === active;
    const isQueued = index === requested;
    button.classList.toggle("active", isActive);
    button.classList.toggle("pending", isQueued);
    button.classList.toggle("queued", !isActive && isQueued);
    button.dataset.state = isActive
      ? "active"
      : isQueued ? "queued" : "idle";
    button.setAttribute("aria-pressed", isActive ? "true" : "false");
  }
  ui.variationStatus.textContent = requested < Core.VARIATION_COUNT
    ? `${String.fromCharCode(65 + active)} active, ${String.fromCharCode(65 + requested)} at bar`
    : `${String.fromCharCode(65 + active)} active`;
  setIfIdle(ui.variationMode, state.variationMode ?? Core.VARIATION_MODE.MANUAL);
  setIfIdle(ui.variationProbability, state.variationProbability ?? 25);
  setIfIdle(ui.variationSeed, state.variationSeed ?? 0);
}

ui.variationMode.addEventListener("change", () => {
  sendAction(() => client.setParam(Core.PARAM.VARIATION_MODE,
    Number(ui.variationMode.value) === Core.VARIATION_MODE.PROBABILITY
      ? Core.VARIATION_MODE.PROBABILITY
      : Core.VARIATION_MODE.MANUAL));
});
ui.variationProbability.addEventListener("change", () => {
  sendAction(() => client.setParam(Core.PARAM.VARIATION_PROBABILITY,
    Math.max(0, Math.min(100,
      Math.round(Number(ui.variationProbability.value) || 0)))));
});
ui.variationSeed.addEventListener("change", () => {
  sendAction(() => client.setParam(Core.PARAM.VARIATION_SEED,
    Math.max(0, Math.min(0xffffffff,
      Math.round(Number(ui.variationSeed.value) || 0)))));
});
ui.variationSeedRandomize.addEventListener("click", () => {
  const seed = Math.floor(Math.random() * 0x100000000);
  ui.variationSeed.value = String(seed);
  sendAction(() => client.setParam(Core.PARAM.VARIATION_SEED, seed));
});

ui.play.addEventListener("click", () => sendAction(() => client.play()));
ui.stop.addEventListener("click", () => {
  clearHeldNotes();
  sendAction(() => client.stop());
});

ui.panic.addEventListener("click", () => {
  clearHeldNotes();
  sendAction(() => client.panic());
});

function updateTempo(value) {
  const bpm = Math.max(30, Math.min(300, Math.round(Number(value) || 120)));
  ui.tempo.value = String(bpm);
  ui.tempoNumber.value = String(bpm);
  ui.tempoOut.textContent = `${bpm} BPM`;
  if (client) {
    sendAction(() => client.setTempo(bpm));
  }
}

function updateLevel(value) {
  const percent = Math.max(0, Math.min(100, Math.round(Number(value) || 0)));
  ui.level.value = String(percent);
  ui.levelOut.textContent = `${percent}%`;
  if (client) {
    sendAction(() => client.setLevelPercent(percent));
  }
}

let tempoTimer = null;
ui.tempo.addEventListener("input", () => {
  const bpm = Math.max(30, Math.min(300, Math.round(Number(ui.tempo.value) || 120)));
  ui.tempoOut.textContent = `${bpm} BPM`;
  ui.tempoNumber.value = String(bpm);
  clearTimeout(tempoTimer);
  tempoTimer = setTimeout(() => updateTempo(bpm), 120);
});
ui.tempoNumber.addEventListener("change", () => updateTempo(ui.tempoNumber.value));
let levelTimer = null;
ui.level.addEventListener("input", () => {
  const percent = Math.max(0, Math.min(100, Math.round(Number(ui.level.value) || 0)));
  ui.levelOut.textContent = `${percent}%`;
  clearTimeout(levelTimer);
  levelTimer = setTimeout(() => updateLevel(percent), 120);
});

export function renderTransportBarState(state) {
  if (document.activeElement !== ui.tempo) {
    ui.tempo.value = String(state.bpm);
    ui.tempoNumber.value = String(state.bpm);
  }
  ui.tempoOut.textContent = `${state.bpm} BPM`;
  if (document.activeElement !== ui.level) {
    ui.level.value = String(Core.levelPercent(state.level));
  }
  ui.levelOut.textContent = `${Core.levelPercent(state.level)}%`;
  ui.tone.checked = Boolean(state.flags & Core.FLAGS.TONE);
  ui.autostart.checked = Boolean(state.flags & Core.FLAGS.AUTOSTART);
  ui.startupStatus.textContent = ui.autostart.checked
    ? "Resumes playing on power-on"
    : "Restores without playing";
  ui.play.classList.toggle("active", Boolean(state.flags & Core.FLAGS.PLAYING));
  ui.stop.classList.toggle("active", !(state.flags & Core.FLAGS.PLAYING));
  masterFader.setValueExternal(
    Core.levelPercent(state.masterVolume ?? 32767));
  ui.masterActivity.textContent = (state.masterSaturated ?? 0) > 0
    ? `${state.masterSaturated} saturated`
    : (state.masterPeak ?? 0) > 0
      ? `peak ${state.masterPeak}`
      : "idle";
  renderVariations(state);
}

export function initTransportBar() {
  createMasterFader();
  buildVariationButtons();
  registerControlPart((enabled) => {
    for (const element of [
      ui.play, ui.stop, ui.tempo, ui.tempoNumber, ui.level,
      ui.variationMode, ui.variationProbability, ui.variationSeed,
      ui.variationSeedRandomize, ui.panic,
    ]) {
      element.disabled = !enabled;
    }
    masterFader.setDisabled(!enabled);
    for (const button of variationButtons) {
      button.disabled = !enabled;
    }
  });
}
