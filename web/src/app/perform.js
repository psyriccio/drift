// Perform workspace: macros, generative controls, the note keyboard and the
// perform scene picker.

import * as Core from "../core/index.js";
import {
  client, clientState, pressedNotes, soundingNotes, ui,
} from "./session.js";
import {
  generativeDegreeNames, generativeLocks,
} from "./helpers.js";
import {
  log, registerControlPart, setIfIdle,
} from "./shell.js";
import {
  sendAction, sendParam,
} from "./commands.js";

const generativeLockInputs = [];
const generativeDegreeInputs = [];
let macroKnobWidgets = [];
let velocityKnob = null;
let glideKnob = null;
let bendKnob = null;
let bendTimer = null;
let controlsEnabled = false;
let performMacrosEnabled = false;
let firstMacroState = true;
let presetMacroCapture = null;
let presetCaptureTimer = null;
let presetMacros = Array(Core.MACRO_COUNT).fill(Core.MACRO_NEUTRAL);

const neutralMacros = () =>
  Array(Core.MACRO_COUNT).fill(Core.MACRO_NEUTRAL);
const macrosAreNeutral = (macros) =>
  macros.every((value) => value === Core.MACRO_NEUTRAL);

function macroStatusFor(macros) {
  const active = macros.filter(
    (value) => value !== Core.MACRO_NEUTRAL).length;
  return active === 0 ? "Neutral" : `${active} shaped`;
}

function syncMacroAvailability() {
  ui.performMacrosEnabled.disabled =
    !controlsEnabled || presetMacroCapture !== null;
  for (const widget of macroKnobWidgets) {
    widget.setDisabled(!controlsEnabled || !performMacrosEnabled);
  }
}

function displayMacros(macros) {
  for (let index = 0; index < Core.MACRO_COUNT; index += 1) {
    macroKnobWidgets[index].setValueExternal(Core.macroPercent(macros[index]));
  }
}

function sendMacroValues(macros, { force = false } = {}) {
  if (!client || (!force && macrosAreNeutral(macros))) {
    return;
  }
  sendAction(async () => {
    for (let index = 0; index < Core.MACRO_COUNT; index += 1) {
      await client.setParam(
        Core.macroParam(index), macros[index]);
    }
  });
}

function setPerformMacroMode(enabled, { apply = true } = {}) {
  performMacrosEnabled = enabled;
  ui.performMacrosEnabled.checked = enabled;
  syncMacroAvailability();
  if (!enabled) {
    displayMacros(neutralMacros());
    ui.macroStatus.textContent = "Off · neutral 50%";
    if (apply) {
      sendMacroValues(neutralMacros(), { force: true });
    }
    return;
  }
  displayMacros(presetMacros);
  ui.macroStatus.textContent = macroStatusFor(presetMacros);
  if (apply) {
    sendMacroValues(presetMacros);
  }
}

function resolvePresetCapture(macros) {
  if (!presetMacroCapture) {
    return;
  }
  const resolve = presetMacroCapture;
  presetMacroCapture = null;
  clearTimeout(presetCaptureTimer);
  presetCaptureTimer = null;
  presetMacros = [...macros];
  syncMacroAvailability();
  if (!macrosAreNeutral(presetMacros)) {
    sendMacroValues(neutralMacros(), { force: true });
  }
  resolve();
}

/**
 * Call after a preset, user slot, archived scene or volatile scene recall
 * succeeds. The next State carries that preset's macro values; they are cached
 * before the off-state neutral values are sent to the instrument.
 */
export function onPerformPresetLoaded() {
  setPerformMacroMode(false, { apply: false });
  presetMacroCapture = () => {};
  clearTimeout(presetCaptureTimer);
  presetCaptureTimer = setTimeout(() => {
    if (presetMacroCapture) {
      presetMacroCapture = null;
      presetCaptureTimer = null;
      syncMacroAvailability();
      sendMacroValues(neutralMacros(), { force: true });
    }
  }, 2000);
  syncMacroAvailability();
  if (client) {
    client.requestState().catch(() => {});
  }
}

function createKnobs() {
  const macroKnobHost = document.getElementById("macroKnobs");
  macroKnobWidgets = [
    { id: "macroDensity", label: "Density" },
    { id: "macroMotion", label: "Motion" },
    { id: "macroTension", label: "Tension" },
    { id: "macroSpace", label: "Space" },
    { id: "macroDirt", label: "Dirt" },
    { id: "macroChaos", label: "Chaos" },
  ].map((spec, index) => {
    const widget = window.DriftControls.createKnob({
      id: spec.id,
      label: spec.label,
      min: 0,
      max: 100,
      step: 1,
      value: 50,
      size: "large",
      neutral: 50,
      resetValue: 50,
      disabled: true,
      format: (percent) => `${percent}%`,
      onInput: (percent) => {
        presetMacros[index] = Core.macroToWire(percent);
        sendParam(Core.macroParam(index), presetMacros[index],
          `macro${index}`, 50);
      },
    });
    macroKnobHost.append(widget.root);
    return widget;
  });

  velocityKnob = window.DriftControls.createKnob({
    id: "velocity",
    label: "Velocity",
    min: 1,
    max: 127,
    step: 1,
    value: 100,
    size: "medium",
    resetValue: 100,
    disabled: true,
    format: (value) => String(value),
  });
  document.getElementById("velocityHost").append(velocityKnob.root);

  glideKnob = window.DriftControls.createKnob({
    id: "glide",
    label: "Glide",
    min: 0,
    max: 5000,
    step: 10,
    value: 0,
    size: "medium",
    resetValue: 0,
    disabled: true,
    format: (value) => `${value} ms`,
    onInput: (ms) => {
      sendParam(Core.PARAM.HARMONIC_GLIDE_MS, ms, "glide");
    },
  });
  document.getElementById("glideHost").append(glideKnob.root);

  bendKnob = window.DriftControls.createKnob({
    id: "bend",
    label: "Pitch bend",
    min: -100,
    max: 100,
    step: 1,
    value: 0,
    size: "medium",
    neutral: 0,
    resetValue: 0,
    disabled: true,
    format: (value) => `${((value / 100) * 2).toFixed(2)} st`,
    onInput: (percent) => {
      const bend = Math.round((percent / 100) * 8192);
      clearTimeout(bendTimer);
      bendTimer = setTimeout(() => {
        sendAction(() => client.pitchBend(bend));
      }, 60);
    },
  });
  document.getElementById("bendHost").append(bendKnob.root);
}

function buildGenerativeControls() {
  ui.generativeLocks.replaceChildren();
  generativeLockInputs.length = 0;
  const allLabel = document.createElement("label");
  allLabel.className = "toggle";
  const all = document.createElement("input");
  all.type = "checkbox";
  all.dataset.bit = String(Core.GENERATIVE_LOCK_GLOBAL);
  allLabel.append(all, document.createTextNode(" All"));
  ui.generativeLocks.append(allLabel);
  generativeLockInputs.push(all);
  for (const [index, lock] of generativeLocks.entries()) {
    const label = document.createElement("label");
    label.className = "toggle";
    const input = document.createElement("input");
    input.type = "checkbox";
    input.dataset.bit = String(lock.bit);
    label.append(input, document.createTextNode(` ${lock.label}`));
    ui.generativeLocks.append(label);
    generativeLockInputs.push(input);
    if (index === 3) {
      ui.generativeLocks.append(document.createElement("br"));
    }
  }
  for (const input of generativeLockInputs) {
    input.disabled = true;
    input.addEventListener("change", () => {
      let mask = 0;
      for (const item of generativeLockInputs) {
        if (item.checked) {
          const bit = Number(item.dataset.bit);
          mask |= bit >= 32 ? bit : (1 << bit);
        }
      }
      sendAction(() => client.setParam(
        Core.PARAM.GENERATIVE_LOCK_MASK, mask >>> 0));
    });
  }

  ui.generativeDegrees.replaceChildren();
  generativeDegreeInputs.length = 0;
  for (let degree = 0; degree < generativeDegreeNames.length; degree += 1) {
    const label = document.createElement("label");
    label.className = "toggle";
    const input = document.createElement("input");
    input.type = "checkbox";
    input.dataset.degree = String(degree);
    label.append(input,
      document.createTextNode(` ${generativeDegreeNames[degree]}`));
    ui.generativeDegrees.append(label);
    generativeDegreeInputs.push(input);
    input.disabled = true;
    input.addEventListener("change", () => {
      let mask = 0;
      for (const item of generativeDegreeInputs) {
        if (item.checked) {
          mask |= 1 << Number(item.dataset.degree);
        }
      }
      sendAction(() => client.setParam(
        Core.PARAM.GENERATIVE_DEGREES, mask || 1));
    });
  }
}

export function renderGenerative(state) {
  setIfIdle(ui.generativeSeed, state.generativeSeed ?? 0);
  const locked =
    (state.generativePolicy ?? Core.GENERATIVE_POLICY.REPEAT) ===
      Core.GENERATIVE_POLICY.REPEAT;
  if (document.activeElement !== ui.generativeLockSeed) {
    ui.generativeLockSeed.checked = locked;
  }
  setIfIdle(ui.generativeNoteLow, state.generativeNoteLow ?? 36);
  setIfIdle(ui.generativeNoteHigh, state.generativeNoteHigh ?? 96);
  setIfIdle(ui.generativeDensity, state.generativeDensity ?? 35);
  setIfIdle(ui.generativeMaxChange, state.generativeMaxChange ?? 2);
  setIfIdle(ui.generativePhraseBars, state.generativePhraseBars ?? 4);
  setIfIdle(ui.generativeFill, state.generativeFill ?? 30);
  const mask = state.generativeLockMask ?? 0;
  for (const input of generativeLockInputs) {
    const bit = Number(input.dataset.bit);
    input.checked = (mask & (bit >= 32 ? bit : (1 << bit))) !== 0;
  }
  const degrees = state.generativeDegrees ?? 0x0fff;
  for (const input of generativeDegreeInputs) {
    const degree = Number(input.dataset.degree);
    input.checked = (degrees & (1 << degree)) !== 0;
  }
  ui.generativeStatus.textContent =
    `${locked ? "Seed locked" : "Evolving"} · seed ${state.generativeSeed ?? 0} · generation ${state.generativeGeneration ?? 0}`;
}

export function buildNotePads() {
  ui.notePads.replaceChildren();
  const base = (Number(ui.octave.value) + 1) * 12;
  const names = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"];
  for (let i = 0; i < 12; i += 1) {
    const note = base + i;
    const button = document.createElement("button");
    button.type = "button";
    button.textContent = `${names[i]}${ui.octave.value}`;
    button.dataset.note = String(note);
    button.disabled = !client;
    button.addEventListener("pointerdown", (event) => {
      event.preventDefault();
      pressNote(note, button);
    });
    button.addEventListener("pointerup", () => releaseNote(note));
    button.addEventListener("pointercancel", () => releaseNote(note));
    button.addEventListener("pointerleave", () => releaseNote(note));
    ui.notePads.append(button);
  }
  refreshNotePads();
}

function isDroneMode() {
  return ui.harmonicMode.value === "2";
}

function pressNote(note, button) {
  if (!client) {
    return;
  }
  if (isDroneMode() && soundingNotes.has(note)) {
    soundingNotes.delete(note);
    sendAction(() => client.noteOn(note, velocityKnob.value));
    refreshNotePads();
    return;
  }
  pressedNotes.add(note);
  if (!soundingNotes.has(note)) {
    soundingNotes.add(note);
    sendAction(() => client.noteOn(note, velocityKnob.value));
  }
  button.classList.add("active");
}

function releaseNote(note, force = false) {
  pressedNotes.delete(note);
  if (isDroneMode() && !force) {
    return;
  }
  if (soundingNotes.delete(note)) {
    sendAction(() => client.noteOff(note));
  }
  refreshNotePads();
}

function refreshNotePads() {
  const active = new Set(soundingNotes);
  if (client && clientState && clientState.harmonicFlags & Core.HARMONIC_FLAGS.GATE && clientState.harmonicNote <= 127) {
    active.add(clientState.harmonicNote);
  }
  for (const button of ui.notePads.querySelectorAll("button")) {
    button.classList.toggle("active", active.has(Number(button.dataset.note)));
  }
}

ui.generativeSeed.addEventListener("change", () => {
  sendAction(() => client.setParam(Core.PARAM.GENERATIVE_SEED,
    Math.max(0, Math.min(0xffffffff,
      Math.round(Number(ui.generativeSeed.value) || 0)))));
});
ui.generativeSeedRandomize.addEventListener("click", () => {
  const seed = Math.floor(Math.random() * 0x100000000);
  ui.generativeSeed.value = String(seed);
  sendAction(async () => {
    await client.setParam(Core.PARAM.GENERATIVE_SEED, seed);
    await client.setParam(Core.PARAM.GENERATIVE_REGENERATE, 1);
  });
});
ui.generativeLockSeed.addEventListener("change", () => {
  sendAction(() => client.setParam(Core.PARAM.GENERATIVE_POLICY,
    ui.generativeLockSeed.checked
      ? Core.GENERATIVE_POLICY.REPEAT
      : Core.GENERATIVE_POLICY.EVOLVE));
});
ui.generativeRegenerate.addEventListener("click", () => {
  sendAction(() => client.setParam(
    Core.PARAM.GENERATIVE_REGENERATE, 1));
});
function sendGenerativeNumber(element, param, min, max) {
  const value = Math.max(min, Math.min(max,
    Math.round(Number(element.value) || min)));
  element.value = String(value);
  sendAction(() => client.setParam(param, value));
}
ui.generativeNoteLow.addEventListener("change", () => {
  sendGenerativeNumber(ui.generativeNoteLow,
    Core.PARAM.GENERATIVE_NOTE_LOW, 0, 127);
});
ui.generativeNoteHigh.addEventListener("change", () => {
  sendGenerativeNumber(ui.generativeNoteHigh,
    Core.PARAM.GENERATIVE_NOTE_HIGH, 0, 127);
});
ui.generativeDensity.addEventListener("change", () => {
  sendGenerativeNumber(ui.generativeDensity,
    Core.PARAM.GENERATIVE_DENSITY, 0, 100);
});
ui.generativeMaxChange.addEventListener("change", () => {
  sendGenerativeNumber(ui.generativeMaxChange,
    Core.PARAM.GENERATIVE_MAX_CHANGE, 1, 8);
});
ui.generativePhraseBars.addEventListener("change", () => {
  sendGenerativeNumber(ui.generativePhraseBars,
    Core.PARAM.GENERATIVE_PHRASE_BARS, 1, 16);
});
ui.generativeFill.addEventListener("change", () => {
  sendGenerativeNumber(ui.generativeFill,
    Core.PARAM.GENERATIVE_FILL, 0, 100);
});

ui.harmonicMode.addEventListener("change", () => {
  soundingNotes.clear();
  pressedNotes.clear();
  refreshNotePads();
  sendAction(() => client.setParam(Core.PARAM.HARMONIC_MODE, Number(ui.harmonicMode.value)));
});

ui.allNotes.addEventListener("click", () => {
  soundingNotes.clear();
  pressedNotes.clear();
  refreshNotePads();
  sendAction(() => client.allNotesOff());
});

export function clearHeldNotes() {
  soundingNotes.clear();
  pressedNotes.clear();
  refreshNotePads();
}

ui.octave.addEventListener("change", () => {
  for (const note of [...soundingNotes]) {
    releaseNote(note, true);
  }
  buildNotePads();
});

ui.performMacrosEnabled.addEventListener("change", () => {
  setPerformMacroMode(ui.performMacrosEnabled.checked);
});

export function renderPerformState(state) {
  const incomingMacros = Array.from(
    { length: Core.MACRO_COUNT },
    (_, index) => state.macros?.[index] ?? Core.MACRO_NEUTRAL,
  );
  if (firstMacroState) {
    firstMacroState = false;
    presetMacros = [...incomingMacros];
  }
  if (presetMacroCapture) {
    resolvePresetCapture(incomingMacros);
  } else if (performMacrosEnabled) {
    presetMacros = [...incomingMacros];
  } else if (!macrosAreNeutral(incomingMacros)) {
    sendMacroValues(neutralMacros(), { force: true });
  }

  if (performMacrosEnabled) {
    displayMacros(incomingMacros);
    ui.macroStatus.textContent = macroStatusFor(incomingMacros);
  } else {
    displayMacros(neutralMacros());
    ui.macroStatus.textContent = "Off · neutral 50%";
  }
  const voiceCount = state.harmonicActiveVoices ?? 0;
  const voiceLimit = state.harmonicVoiceLimit ?? 2;
  ui.noteOut.textContent = state.harmonicNote > 127
    ? "idle"
    : `${Core.noteName(state.harmonicNote)} - velocity ${state.harmonicVelocity} - ${voiceCount}/${voiceLimit} voices`;
  setIfIdle(ui.harmonicMode, state.harmonicMode ?? 0);
  glideKnob.setValueExternal(state.harmonicGlideMs ?? 0);
  bendKnob.setValueExternal(Math.round((state.pitchBend / 8192) * 100));
  renderGenerative(state);
  refreshNotePads();
}

export function initPerform() {
  createKnobs();
  buildGenerativeControls();
  buildNotePads();
  setPerformMacroMode(false, { apply: false });
  registerControlPart((enabled) => {
    controlsEnabled = enabled;
    syncMacroAvailability();
    for (const widget of [velocityKnob, glideKnob, bendKnob]) {
      widget.setDisabled(!enabled);
    }
    for (const element of [
      ui.harmonicMode, ui.octave, ui.allNotes, ui.performSceneSource,
      ui.performScenePick, ui.performSceneLoad,
      ui.generativeSeed, ui.generativeSeedRandomize, ui.generativeLockSeed,
      ui.generativeRegenerate, ui.generativeNoteLow, ui.generativeNoteHigh,
      ui.generativeDensity, ui.generativeMaxChange, ui.generativePhraseBars,
      ui.generativeFill,
    ]) {
      element.disabled = !enabled;
    }
    for (const input of [...generativeLockInputs, ...generativeDegreeInputs]) {
      input.disabled = !enabled;
    }
    for (const button of ui.notePads.querySelectorAll("button")) {
      button.disabled = !enabled;
    }
  });
}
