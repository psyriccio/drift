// Sound workspace: Harmonic, Texture and Percussion editors.

import * as Core from "../core/index.js";
import {
  client, ui,
} from "./session.js";
import {
  PERCUSSION_MODEL_NAMES, PERCUSSION_TUNE_RANGES, cutoffHzFromFraction,
  cutoffHzToFraction, envMsFromFraction, envMsToFraction, millihzFormat,
  percentToWire, signedCents, signedPercent, signedText, texturePercentQ15,
  textureWidthQ15,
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

export const percussionLaneControls = [];
const percussionVoiceButtons = [];
const percussionMappingControls = [];
let percussionEditorWidgets = null;
let percussionEditorElements = null;
let percussionEditorModel = -1;
let selectedPercussionVoice = 0;

const harmonicControls = {};
const harmonicControlSpecs = [
  {
    kind: "knob", id: "osc1Level", label: "Osc A level",
    min: 0, max: 100, step: 1, value: 70, size: "medium", resetValue: 70,
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      updateOsc1Summary();
      sendParam(Core.PARAM.OSC1_LEVEL, percentToWire(percent), "osc1Level");
    },
  },
  {
    kind: "knob", id: "osc2Level", label: "Osc B level",
    min: 0, max: 100, step: 1, value: 50, size: "medium", resetValue: 50,
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      updateOsc2Summary();
      sendParam(Core.PARAM.OSC2_LEVEL, percentToWire(percent), "osc2Level");
    },
  },
  {
    kind: "knob", id: "osc2Fine", label: "Osc B fine",
    min: -100, max: 100, step: 1, value: 0, neutral: 0, resetValue: 0,
    size: "medium",
    format: signedCents,
    onInput: (cents) => {
      updateOsc2Summary();
      sendParam(Core.PARAM.OSC2_FINE_CENTS, cents, "osc2Fine");
    },
  },
  {
    kind: "knob", id: "pwm", label: "Pulse width",
    min: 5, max: 95, step: 1, value: 50, size: "medium", resetValue: 50,
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.PWM_WIDTH, percentToWire(percent), "pwm");
    },
  },
  {
    kind: "knob", id: "dissonance", label: "Dissonance",
    min: 0, max: 100, step: 1, value: 0, size: "medium", resetValue: 0,
    format: (cents) => `${cents} ct`,
    onInput: (cents) => {
      sendParam(Core.PARAM.HARMONIC_DISSONANCE_CENTS, cents, "dissonance");
    },
  },
  {
    kind: "knob", id: "attack", label: "Attack",
    min: 1, max: 20000, step: 1, value: 1200, size: "compact",
    resetValue: 1200,
    toFraction: envMsToFraction, fromFraction: envMsFromFraction,
    format: (ms) => `${ms} ms`,
    onInput: (ms) => {
      sendParam(Core.PARAM.HARMONIC_ATTACK_MS, ms, "attack");
    },
  },
  {
    kind: "knob", id: "release", label: "Release",
    min: 1, max: 20000, step: 1, value: 2500, size: "compact",
    resetValue: 2500,
    toFraction: envMsToFraction, fromFraction: envMsFromFraction,
    format: (ms) => `${ms} ms`,
    onInput: (ms) => {
      sendParam(Core.PARAM.HARMONIC_RELEASE_MS, ms, "release");
    },
  },
  {
    kind: "knob", id: "filterCutoff", label: "Cutoff",
    min: 20, max: 18000, step: 1, value: 10000, size: "medium",
    resetValue: 10000,
    toFraction: cutoffHzToFraction, fromFraction: cutoffHzFromFraction,
    format: (hz) => `${hz} Hz`,
    onInput: (hz) => {
      sendParam(Core.PARAM.FILTER_CUTOFF_HZ, hz, "filterCutoff");
    },
  },
  {
    kind: "knob", id: "filterResonance", label: "Resonance",
    min: 0, max: 100, step: 1, value: 27, size: "medium", resetValue: 27,
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.FILTER_RESONANCE, percentToWire(percent),
        "filterResonance");
    },
  },
  {
    kind: "knob", id: "filterEnvAmount", label: "Filter env amount",
    min: -100, max: 100, step: 1, value: 0, neutral: 0, resetValue: 0,
    size: "medium",
    format: signedPercent,
    onInput: (percent) => {
      sendParam(Core.PARAM.FILTER_ENV_AMOUNT,
        Math.round((percent / 100) * 32767), "filterEnvAmount");
    },
  },
  {
    kind: "knob", id: "filterAttack", label: "Filter attack",
    min: 1, max: 20000, step: 1, value: 1200, size: "compact",
    resetValue: 1200,
    toFraction: envMsToFraction, fromFraction: envMsFromFraction,
    format: (ms) => `${ms} ms`,
    onInput: (ms) => {
      sendParam(Core.PARAM.FILTER_ATTACK_MS, ms, "filterAttack");
    },
  },
  {
    kind: "knob", id: "filterDecay", label: "Filter decay",
    min: 1, max: 20000, step: 1, value: 1600, size: "compact",
    resetValue: 1600,
    toFraction: envMsToFraction, fromFraction: envMsFromFraction,
    format: (ms) => `${ms} ms`,
    onInput: (ms) => {
      sendParam(Core.PARAM.FILTER_DECAY_MS, ms, "filterDecay");
    },
  },
  {
    kind: "knob", id: "filterSustain", label: "Filter sustain",
    min: 0, max: 100, step: 1, value: 37, size: "compact", resetValue: 37,
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.FILTER_SUSTAIN, percentToWire(percent),
        "filterSustain");
    },
  },
  {
    kind: "knob", id: "filterRelease", label: "Filter release",
    min: 1, max: 20000, step: 1, value: 2500, size: "compact",
    resetValue: 2500,
    toFraction: envMsToFraction, fromFraction: envMsFromFraction,
    format: (ms) => `${ms} ms`,
    onInput: (ms) => {
      sendParam(Core.PARAM.FILTER_RELEASE_MS, ms, "filterRelease");
    },
  },
  {
    kind: "knob", id: "driveAmount", label: "Drive amount",
    min: 0, max: 100, step: 1, value: 0, size: "medium", resetValue: 0,
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.DRIVE_AMOUNT, percentToWire(percent),
        "driveAmount");
    },
  },
  {
    kind: "knob", id: "foldAmount", label: "Fold amount",
    min: 0, max: 100, step: 1, value: 0, size: "medium", resetValue: 0,
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.FOLD_AMOUNT, percentToWire(percent),
        "foldAmount");
    },
  },
  {
    kind: "knob", id: "pitchDrift", label: "Pitch drift",
    min: 0, max: 100, step: 1, value: 5, size: "medium", resetValue: 5,
    format: (cents) => `${cents} ct`,
    onInput: (cents) => {
      sendParam(Core.PARAM.PITCH_DRIFT_CENTS, cents, "pitchDrift");
    },
  },
  {
    kind: "knob", id: "filterDrift", label: "Filter drift",
    min: 0, max: 4800, step: 10, value: 180, size: "medium",
    resetValue: 180,
    format: (cents) => `${cents} ct`,
    onInput: (cents) => {
      sendParam(Core.PARAM.FILTER_DRIFT_CENTS, cents, "filterDrift");
    },
  },
  {
    kind: "knob", id: "driftRate", label: "Drift rate",
    min: 10, max: 2000, step: 10, value: 80, size: "medium", resetValue: 80,
    format: (millihz) => `${(millihz / 1000).toFixed(3)} Hz`,
    onInput: (millihz) => {
      sendParam(Core.PARAM.DRIFT_RATE_MILLIHZ, millihz, "driftRate");
    },
  },
  {
    kind: "fader", id: "harmonicLevel", label: "Harmonic level",
    min: 0, max: 100, step: 1, value: 80, size: "medium", resetValue: 80,
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.HARMONIC_LEVEL, percentToWire(percent),
        "harmonicLevel");
    },
  },
  {
    kind: "knob", id: "pan", label: "Pan",
    min: -100, max: 100, step: 1, value: 0, neutral: 0, resetValue: 0,
    size: "medium",
    format: (percent) => percent === 0
      ? "Center"
      : `${percent < 0 ? "L" : "R"} ${Math.abs(percent)}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.HARMONIC_PAN,
        Math.round((percent / 100) * 32767), "pan");
    },
  },
];
function createHarmonicControls() {
  for (const spec of harmonicControlSpecs) {
    const create = spec.kind === "fader"
      ? window.DriftControls.createFader
      : window.DriftControls.createKnob;
    const widget = create({ disabled: true, ...spec });
    document.getElementById(`${spec.id}Host`).append(widget.root);
    harmonicControls[spec.id] = widget;
  }
}

const textureControls = {};
const textureControlSpecs = [
  {
    kind: "knob", id: "texDecorrelation", label: "Decorrelation",
    min: 0, max: 100, step: 1, value: 75, size: "medium", resetValue: 75,
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.TEXTURE_DECORRELATION,
        texturePercentQ15(percent), "texDecorrelation");
    },
  },
  {
    kind: "knob", id: "texCutoff", label: "Cutoff",
    min: 20, max: 18000, step: 10, value: 1200, size: "medium",
    resetValue: 1200,
    toFraction: cutoffHzToFraction, fromFraction: cutoffHzFromFraction,
    format: (hz) => `${hz} Hz`,
    onInput: (hz) => {
      sendParam(Core.PARAM.TEXTURE_CUTOFF_HZ, hz, "texCutoff");
    },
  },
  {
    kind: "knob", id: "texResonance", label: "Resonance",
    min: 0, max: 100, step: 1, value: 37, size: "medium", resetValue: 37,
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.TEXTURE_RESONANCE, texturePercentQ15(percent),
        "texResonance");
    },
  },
  {
    kind: "knob", id: "texDustDensity", label: "Dust density",
    min: 0, max: 100, step: 1, value: 0, size: "medium", resetValue: 0,
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.TEXTURE_DUST_DENSITY,
        texturePercentQ15(percent), "texDustDensity");
    },
  },
  {
    kind: "knob", id: "texDustLevel", label: "Dust level",
    min: 0, max: 100, step: 1, value: 0, size: "medium", resetValue: 0,
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.TEXTURE_DUST_LEVEL, texturePercentQ15(percent),
        "texDustLevel");
    },
  },
  {
    kind: "knob", id: "texBurstMs", label: "Burst length",
    min: 10, max: 2000, step: 10, value: 120, size: "medium",
    resetValue: 120,
    format: (ms) => `${ms} ms`,
    onInput: (ms) => {
      sendParam(Core.PARAM.TEXTURE_BURST_MS, ms, "texBurstMs");
    },
  },
  {
    kind: "knob", id: "texAmDepth", label: "AM depth",
    min: 0, max: 100, step: 1, value: 0, size: "medium", resetValue: 0,
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.TEXTURE_AM_DEPTH, texturePercentQ15(percent),
        "texAmDepth");
    },
  },
  {
    kind: "knob", id: "texAmRate", label: "AM rate",
    min: 10, max: 5000, step: 10, value: 100, size: "medium",
    resetValue: 100,
    format: (millihz) => `${(millihz / 1000).toFixed(3)} Hz`,
    onInput: (millihz) => {
      sendParam(Core.PARAM.TEXTURE_AM_RATE_MILLIHZ, millihz, "texAmRate");
    },
  },
  {
    kind: "fader", id: "texLevel", label: "Texture level",
    min: 0, max: 100, step: 1, value: 75, size: "medium", resetValue: 75,
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.TEXTURE_LEVEL, texturePercentQ15(percent),
        "texLevel");
    },
  },
  {
    kind: "knob", id: "texWidth", label: "Width",
    min: 0, max: 200, step: 1, value: 100, neutral: 100, resetValue: 100,
    size: "medium",
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.TEXTURE_WIDTH, textureWidthQ15(percent),
        "texWidth");
    },
  },
  {
    kind: "fader", id: "texFxSend", label: "FX send",
    min: 0, max: 100, step: 1, value: 0, size: "medium", resetValue: 0,
    format: (percent) => `${percent}%`,
    onInput: (percent) => {
      sendParam(Core.PARAM.TEXTURE_FX_SEND, texturePercentQ15(percent),
        "texFxSend");
    },
  },
];
function createTextureControls() {
  for (const spec of textureControlSpecs) {
    const create = spec.kind === "fader"
      ? window.DriftControls.createFader
      : window.DriftControls.createKnob;
    const widget = create({ disabled: true, ...spec });
    document.getElementById(`${spec.id}Host`).append(widget.root);
    textureControls[spec.id] = widget;
  }
}

function updateOsc1Summary() {
  ui.osc1Out.textContent =
    `${Core.waveName(Number(ui.osc1Wave.value))} · ${harmonicControls.osc1Level.value}%`;
}

function updateOsc2Summary() {
  ui.osc2Out.textContent =
    `${Core.waveName(Number(ui.osc2Wave.value))} · ${harmonicControls.osc2Level.value}% · ` +
    `${Core.ratioName(Number(ui.osc2Ratio.value))} · ` +
    `${signedText(Math.round(Number(ui.osc2Coarse.value) || 0))} st ` +
    `${signedText(harmonicControls.osc2Fine.value)} ct`;
}

function percussionNumber(parent, text, min, max, step, value) {
  const label = document.createElement("label");
  label.className = "toggle";
  label.append(document.createTextNode(`${text} `));
  const input = document.createElement("input");
  input.type = "number";
  input.min = String(min);
  input.max = String(max);
  input.step = String(step);
  input.value = String(value);
  input.disabled = true;
  label.append(input);
  parent.append(label);
  return input;
}

const percussionVoiceCache = Core.PERCUSSION_DEFAULTS.map((defaults) => ({
  model: defaults.model,
  tune: defaults.tune,
  decay: defaults.decay,
  tone: defaults.tone,
  dirt: defaults.dirt,
  inharmonicity: defaults.inharmonicity,
  level: Math.round((defaults.level * 100) / 32767),
  pan: 0,
  fxSend: 0,
  note: defaults.note,
  choke: defaults.choke,
}));

function refreshPercussionVoiceSelection() {
  for (let voice = 0; voice < Core.PERCUSSION_VOICE_COUNT; voice += 1) {
    const button = percussionVoiceButtons[voice].button;
    button.setAttribute("aria-pressed",
      String(voice === selectedPercussionVoice));
  }
}

function selectPercussionVoice(voice) {
  const next = Math.max(0, Math.min(Core.PERCUSSION_VOICE_COUNT - 1,
    Math.round(Number(voice) || 0)));
  if (next === selectedPercussionVoice) {
    return;
  }
  selectedPercussionVoice = next;
  refreshPercussionVoiceSelection();
  buildPercussionVoiceEditor();
}

function buildPercussionVoiceSelector() {
  ui.percVoiceSelector.replaceChildren();
  percussionVoiceButtons.length = 0;
  for (let voice = 0; voice < Core.PERCUSSION_VOICE_COUNT; voice += 1) {
    const button = document.createElement("button");
    button.type = "button";
    button.dataset.voice = String(voice);
    button.setAttribute("aria-pressed", String(voice === selectedPercussionVoice));
    const name = document.createElement("span");
    name.textContent = `P${voice + 1}`;
    const activity = document.createElement("span");
    activity.className = "voice-activity";
    activity.textContent = "idle";
    button.append(name, document.createTextNode(" "), activity);
    button.disabled = true;
    button.addEventListener("click", () => {
      selectPercussionVoice(voice);
    });
    ui.percVoiceSelector.append(button);
    percussionVoiceButtons.push({ button, activity });
  }
}

function buildPercussionVoiceEditor() {
  const voice = selectedPercussionVoice;
  const cache = percussionVoiceCache[voice];
  const defaults = Core.PERCUSSION_DEFAULTS[voice];
  const tuneRange = PERCUSSION_TUNE_RANGES[cache.model] ||
    PERCUSSION_TUNE_RANGES[0];
  const enabled = Boolean(client);
  percussionEditorModel = cache.model;
  ui.percVoicesHost.replaceChildren();
  percussionEditorWidgets = {};
  percussionEditorElements = {};

  const head = document.createElement("div");
  head.className = "control-head";
  const title = document.createElement("label");
  title.textContent = `Voice P${voice + 1}`;
  head.append(title);
  ui.percVoicesHost.append(head);

  const row = document.createElement("div");
  row.className = "inline";
  const modelLabel = document.createElement("label");
  modelLabel.className = "toggle";
  modelLabel.append(document.createTextNode("Model "));
  const model = document.createElement("select");
  model.id = "percModel";
  for (const [name, value] of PERCUSSION_MODEL_NAMES.map((label, index) =>
    [label, index])) {
    const option = document.createElement("option");
    option.value = String(value);
    option.textContent = name;
    model.append(option);
  }
  model.value = String(cache.model);
  model.disabled = !enabled;
  model.addEventListener("change", () => {
    const value = Math.max(0, Math.min(3, Math.round(Number(model.value) || 0)));
    sendAction(() => client.setPercussionParam(voice,
      Core.PERCUSSION_PARAM.MODEL, value));
    cache.model = value;
    buildPercussionVoiceEditor();
  });
  modelLabel.append(model);
  row.append(modelLabel);
  const audition = document.createElement("button");
  audition.type = "button";
  audition.id = "percAudition";
  audition.textContent = "Audition";
  audition.disabled = !enabled;
  audition.addEventListener("click", () => {
    sendAction(() => client.percussionNoteOn(
      Math.max(0, Math.min(127, Math.round(cache.note))), 110));
  });
  row.append(audition);
  ui.percVoicesHost.append(row);

  const clampToRange = (value) =>
    Math.max(tuneRange.min, Math.min(tuneRange.max, value));
  const specs = [
    {
      kind: "knob", id: "percTune", label: "Tune",
      min: tuneRange.min, max: tuneRange.max, step: 1,
      value: clampToRange(cache.tune), resetValue: clampToRange(defaults.tune),
      size: "medium",
      format: (hz) => `${hz} Hz`,
      onInput: (hz) => {
        cache.tune = hz;
        sendParam(Core.percussionParam(voice,
          Core.PERCUSSION_PARAM.TUNE_HZ), hz, `percTune${voice}`);
      },
    },
    {
      kind: "knob", id: "percDecay", label: "Decay",
      min: 20, max: 3000, step: 1,
      value: cache.decay, resetValue: defaults.decay, size: "medium",
      format: (ms) => `${ms} ms`,
      onInput: (ms) => {
        cache.decay = ms;
        sendParam(Core.percussionParam(voice,
          Core.PERCUSSION_PARAM.DECAY_MS), ms, `percDecay${voice}`);
      },
    },
    {
      kind: "knob", id: "percTone", label: "Tone",
      min: 0, max: 127, step: 1,
      value: cache.tone, resetValue: defaults.tone, size: "medium",
      format: (value) => String(value),
      onInput: (value) => {
        cache.tone = value;
        sendParam(Core.percussionParam(voice,
          Core.PERCUSSION_PARAM.TONE), value, `percTone${voice}`);
      },
    },
    {
      kind: "knob", id: "percDirt", label: "Dirt",
      min: 0, max: 127, step: 1,
      value: cache.dirt, resetValue: defaults.dirt, size: "medium",
      format: (value) => String(value),
      onInput: (value) => {
        cache.dirt = value;
        sendParam(Core.percussionParam(voice,
          Core.PERCUSSION_PARAM.DIRT), value, `percDirt${voice}`);
      },
    },
    {
      kind: "knob", id: "percInharmonicity", label: "Inharmonicity",
      min: 0, max: 127, step: 1,
      value: cache.inharmonicity, resetValue: defaults.inharmonicity,
      size: "medium",
      format: (value) => String(value),
      onInput: (value) => {
        cache.inharmonicity = value;
        sendParam(Core.percussionParam(voice,
          Core.PERCUSSION_PARAM.INHARMONICITY), value,
          `percInharmonicity${voice}`);
      },
    },
    {
      kind: "fader", id: "percLevel", label: "Level",
      min: 0, max: 100, step: 1,
      value: cache.level,
      resetValue: Math.round((defaults.level * 100) / 32767),
      size: "medium",
      format: (percent) => `${percent}%`,
      onInput: (percent) => {
        cache.level = percent;
        sendParam(Core.percussionParam(voice,
          Core.PERCUSSION_PARAM.LEVEL),
          Math.round((percent * 32767) / 100), `percLevel${voice}`);
      },
    },
    {
      kind: "knob", id: "percPan", label: "Pan",
      min: -100, max: 100, step: 1,
      value: cache.pan, neutral: 0, resetValue: 0, size: "medium",
      format: (percent) => percent === 0
        ? "Center"
        : `${percent < 0 ? "L" : "R"} ${Math.abs(percent)}%`,
      onInput: (percent) => {
        cache.pan = percent;
        sendParam(Core.percussionParam(voice,
          Core.PERCUSSION_PARAM.PAN),
          Math.round((percent * 32767) / 100), `percPan${voice}`);
      },
    },
    {
      kind: "fader", id: "percFxSend", label: "FX send",
      min: 0, max: 100, step: 1,
      value: cache.fxSend, resetValue: 0, size: "medium",
      format: (percent) => `${percent}%`,
      onInput: (percent) => {
        cache.fxSend = percent;
        sendParam(Core.percussionParam(voice,
          Core.PERCUSSION_PARAM.FX_SEND),
          Math.round((percent * 32767) / 100), `percFxSend${voice}`);
      },
    },
  ];
  const knobRow = document.createElement("div");
  knobRow.className = "knob-row";
  for (const spec of specs) {
    const create = spec.kind === "fader"
      ? window.DriftControls.createFader
      : window.DriftControls.createKnob;
    const widget = create({ disabled: !enabled, ...spec });
    percussionEditorWidgets[spec.id] = widget;
    knobRow.append(widget.root);
  }
  ui.percVoicesHost.append(knobRow);
  percussionEditorElements = { model, audition };
}

function buildPercussionMapping() {
  ui.percMapping.replaceChildren();
  percussionMappingControls.length = 0;
  for (let voice = 0; voice < Core.PERCUSSION_VOICE_COUNT; voice += 1) {
    const cache = percussionVoiceCache[voice];
    const row = document.createElement("div");
    row.className = "inline";
    const name = document.createElement("span");
    name.textContent = `P${voice + 1}`;
    row.append(name);
    const note = percussionNumber(row, "Note", 0, 127, 1, cache.note);
    note.id = `percNote${voice}`;
    note.addEventListener("change", () => {
      const value = Math.max(0, Math.min(127,
        Math.round(Number(note.value) || 0)));
      cache.note = value;
      sendAction(() => client.setPercussionParam(voice,
        Core.PERCUSSION_PARAM.NOTE, value));
    });
    const chokeLabel = document.createElement("label");
    chokeLabel.className = "toggle";
    chokeLabel.append(document.createTextNode("Choke "));
    const choke = document.createElement("select");
    choke.id = `percChoke${voice}`;
    for (const [chokeName, value] of [["Off", 0], ["Group 1", 1],
                                      ["Group 2", 2]]) {
      const option = document.createElement("option");
      option.value = String(value);
      option.textContent = chokeName;
      choke.append(option);
    }
    choke.value = String(cache.choke);
    choke.disabled = true;
    choke.addEventListener("change", () => {
      const value = Math.max(0, Math.min(2,
        Math.round(Number(choke.value) || 0)));
      cache.choke = value;
      sendAction(() => client.setPercussionParam(voice,
        Core.PERCUSSION_PARAM.CHOKE_GROUP, value));
    });
    chokeLabel.append(choke);
    row.append(chokeLabel);
    ui.percMapping.append(row);
    percussionMappingControls.push({ note, choke });
  }
}

function buildPercussionLaneControls() {
  ui.percLanesHost.replaceChildren();
  percussionLaneControls.length = 0;
  for (let lane = 0; lane < Core.PERCUSSION_LANE_COUNT; lane += 1) {
    const card = document.createElement("div");
    card.dataset.lane = String(lane);
    const steps = document.createElement("div");
    steps.className = "step-grid";
    card.append(steps);
    ui.percLanesHost.append(card);
    percussionLaneControls.push({ steps, card });
  }
}

function buildPercussionControls() {
  buildPercussionVoiceSelector();
  buildPercussionVoiceEditor();
  buildPercussionMapping();
  buildPercussionLaneControls();
}

export function updateOsc2CoarseState() {
  ui.osc2Coarse.disabled = !client || Number(ui.osc2Ratio.value) !== 0;
}

let userMask = 0x0ab5;
let userRoot = -1;
let userScaleIndex = -1;
let userMaskEditedAt = 0;

export function buildUserScale() {
  const root = Number(ui.root.value) || 0;
  const names = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"];
  ui.userScale.replaceChildren();
  for (let degree = 0; degree < 12; degree += 1) {
    const button = document.createElement("button");
    button.type = "button";
    button.textContent = names[(root + degree) % 12];
    const active = degree === 0 || Boolean(userMask & (1 << degree));
    button.classList.toggle("active", active);
    button.disabled = !client || Number(ui.scale.value) !== 6 || degree === 0;
    button.title = degree === 0 ? "Root is always included" : "Toggle user scale degree";
    button.addEventListener("click", () => {
      let next = userMask | 1;
      if (degree !== 0) {
        next ^= 1 << degree;
      }
      userMask = next | 1;
      userMaskEditedAt = Date.now();
      clearHeldNotes();
      buildUserScale();
      sendAction(() => client.setParam(Core.PARAM.HARMONIC_USER_SCALE, userMask));
    });
    ui.userScale.append(button);
  }
}

export function renderPercussion(state) {
  const activeNames = [];
  for (let voice = 0; voice < Core.PERCUSSION_VOICE_COUNT; voice += 1) {
    const fallback = Core.PERCUSSION_DEFAULTS[voice];
    const cache = percussionVoiceCache[voice];
    cache.model = state.percussionModel?.[voice] ?? fallback.model;
    cache.tune = state.percussionTune?.[voice] ?? fallback.tune;
    cache.decay = state.percussionDecay?.[voice] ?? fallback.decay;
    cache.tone = state.percussionTone?.[voice] ?? fallback.tone;
    cache.dirt = state.percussionDirt?.[voice] ?? fallback.dirt;
    cache.inharmonicity =
      state.percussionInharmonicity?.[voice] ?? fallback.inharmonicity;
    cache.level = Core.levelPercent(
      state.percussionLevel?.[voice] ?? fallback.level);
    cache.pan = Math.round(
      ((state.percussionPan?.[voice] ?? 0) / 32767) * 100);
    cache.fxSend = Core.levelPercent(
      state.percussionFxSend?.[voice] ?? 0);
    cache.note = state.percussionNote?.[voice] ?? fallback.note;
    cache.choke = state.percussionChokeGroup?.[voice] ?? fallback.choke;
    const active = Boolean(state.percussionFlags?.[voice] &
      Core.PERCUSSION_FLAGS.ACTIVE);
    const selector = percussionVoiceButtons[voice];
    selector.activity.textContent = active ? "active" : "idle";
    selector.button.classList.toggle("active", active);
    if (active) {
      activeNames.push(PERCUSSION_MODEL_NAMES[cache.model] ||
        `Voice ${voice + 1}`);
    }
    const mapping = percussionMappingControls[voice];
    setIfIdle(mapping.note, cache.note);
    setIfIdle(mapping.choke, cache.choke);
  }
  ui.percActivity.textContent = activeNames.length
    ? activeNames.join(" + ") : "idle";

  const selectedCache = percussionVoiceCache[selectedPercussionVoice];
  if (percussionEditorModel !== selectedCache.model) {
    buildPercussionVoiceEditor();
  }
  if (percussionEditorWidgets) {
    setIfIdle(percussionEditorElements.model, selectedCache.model);
    percussionEditorWidgets.percTune.setValueExternal(selectedCache.tune);
    percussionEditorWidgets.percDecay.setValueExternal(selectedCache.decay);
    percussionEditorWidgets.percTone.setValueExternal(selectedCache.tone);
    percussionEditorWidgets.percDirt.setValueExternal(selectedCache.dirt);
    percussionEditorWidgets.percInharmonicity.setValueExternal(
      selectedCache.inharmonicity);
    percussionEditorWidgets.percLevel.setValueExternal(selectedCache.level);
    percussionEditorWidgets.percPan.setValueExternal(selectedCache.pan);
    percussionEditorWidgets.percFxSend.setValueExternal(
      selectedCache.fxSend);
    }
}

ui.texColor.addEventListener("change", () => {
  sendAction(() => client.setParam(Core.PARAM.TEXTURE_COLOR,
    Number(ui.texColor.value)));
});
ui.texFilterMode.addEventListener("change", () => {
  sendAction(() => client.setParam(Core.PARAM.TEXTURE_FILTER_MODE,
    Number(ui.texFilterMode.value)));
});
ui.texRouting.addEventListener("change", () => {
  sendAction(() => client.setParam(Core.PARAM.TEXTURE_FILTER_ROUTING,
    Number(ui.texRouting.value)));
});
ui.texGate.addEventListener("pointerdown", (event) => {
  event.preventDefault();
  ui.texGate.setPointerCapture?.(event.pointerId);
  sendAction(() => client.setParam(Core.PARAM.TEXTURE_GATE, 127));
});
export function renderSoundState(state) {
      const voiceLimit = state.harmonicVoiceLimit ?? 2;
      const qualityProfile = state.qualityProfile ?? Core.QUALITY_PROFILE.BALANCED_SPACE;
    setIfIdle(ui.qualityProfile, qualityProfile);
    const maximumVoices = Core.qualityMaxVoices(qualityProfile);
    for (const option of ui.harmonicVoices.options) {
      option.disabled = Number(option.value) > maximumVoices;
    }
    setIfIdle(ui.harmonicVoices, Core.qualityVoiceLimit(qualityProfile, voiceLimit));
    setIfIdle(ui.root, state.harmonicRoot ?? 0);
    setIfIdle(ui.scale, state.harmonicScale ?? 0);
    if (document.activeElement !== ui.quantize) {
      ui.quantize.checked = Boolean(state.harmonicQuantize);
    }
    setIfIdle(ui.rangeLow, state.harmonicRangeLow ?? 36);
    setIfIdle(ui.rangeHigh, state.harmonicRangeHigh ?? 96);
    const nextMask = state.harmonicUserScale ?? userMask;
    const nextRoot = Number(ui.root.value) || 0;
    const nextScale = Number(ui.scale.value) || 0;
    if (nextMask === userMask) {
      userMaskEditedAt = 0;
    }
    const acceptMask = Date.now() - userMaskEditedAt > 750;
    if (nextRoot !== userRoot || nextScale !== userScaleIndex ||
        (nextMask !== userMask && acceptMask)) {
      if (nextMask !== userMask && acceptMask) {
        userMask = nextMask;
      }
      userRoot = nextRoot;
      userScaleIndex = nextScale;
      buildUserScale();
    }
    harmonicControls.harmonicLevel.setValueExternal(
      Core.levelPercent(state.harmonicLevel));
    harmonicControls.pan.setValueExternal(
      Math.round((state.harmonicPan / 32768) * 100));
    harmonicControls.attack.setValueExternal(state.attackMs);
    harmonicControls.release.setValueExternal(state.releaseMs);
    harmonicControls.osc1Level.setValueExternal(
      Core.levelPercent(state.osc1Level));
    harmonicControls.osc2Level.setValueExternal(
      Core.levelPercent(state.osc2Level));
    harmonicControls.osc2Fine.setValueExternal(state.osc2FineCents);
    setIfIdle(ui.osc1Wave, state.osc1Wave);
    setIfIdle(ui.osc2Wave, state.osc2Wave);
    setIfIdle(ui.osc2Ratio, state.osc2Ratio ?? 0);
    updateOsc2CoarseState();
    setIfIdle(ui.osc2Coarse, state.osc2Coarse);
    ui.osc1Out.textContent = `${Core.waveName(state.osc1Wave)} · ${Core.levelPercent(state.osc1Level)}%`;
    ui.osc2Out.textContent = `${Core.waveName(state.osc2Wave)} · ${Core.levelPercent(state.osc2Level)}% · ${Core.ratioName(state.osc2Ratio)} · ${state.osc2Coarse >= 0 ? "+" : ""}${state.osc2Coarse} st ${state.osc2FineCents >= 0 ? "+" : ""}${state.osc2FineCents} ct`;
    harmonicControls.pwm.setValueExternal(
      Math.round((state.pwmWidth / 32767) * 100));
    setIfIdle(ui.filterMode, state.filterMode);
    harmonicControls.filterCutoff.setValueExternal(state.filterCutoffHz);
    harmonicControls.filterResonance.setValueExternal(
      Math.round((state.filterResonance / 32767) * 100));
    harmonicControls.filterEnvAmount.setValueExternal(
      Math.round((state.filterEnvAmount / 32768) * 100));
    harmonicControls.filterAttack.setValueExternal(state.filterAttackMs);
    harmonicControls.filterDecay.setValueExternal(state.filterDecayMs);
    harmonicControls.filterSustain.setValueExternal(
      Math.round((state.filterSustain / 32767) * 100));
    harmonicControls.filterRelease.setValueExternal(state.filterReleaseMs);
    ui.driveEnable.checked = Boolean(state.driveEnabled);
    ui.foldEnable.checked = Boolean(state.foldEnabled);
    ui.syncEnable.checked = Boolean(state.syncEnabled);
    harmonicControls.driveAmount.setValueExternal(
      Math.round((state.driveAmount / 32767) * 100));
    harmonicControls.foldAmount.setValueExternal(
      Math.round((state.foldAmount / 32767) * 100));
    harmonicControls.pitchDrift.setValueExternal(state.pitchDriftCents);
    harmonicControls.filterDrift.setValueExternal(state.filterDriftCents);
    harmonicControls.driftRate.setValueExternal(state.driftRateMillihz);
    harmonicControls.dissonance.setValueExternal(
      state.harmonicDissonanceCents ?? 0);
    ui.characterOut.textContent = [
      state.driveEnabled ? "Drive" : "",
      state.foldEnabled ? "Fold" : "",
      state.syncEnabled ? "Sync" : "",
    ].filter(Boolean).join(" + ") || "Clean";
    textureControls.texLevel.setValueExternal(
      Core.levelPercent(state.textureLevel ?? 24576));
    textureControls.texWidth.setValueExternal(
      Math.round(((state.textureWidth ?? 16384) / 32767) * 200));
    textureControls.texFxSend.setValueExternal(
      Core.levelPercent(state.textureFxSend ?? 0));
    setIfIdle(ui.texColor, state.textureColor ?? 1);
    setIfIdle(ui.texFilterMode, state.textureFilterMode ?? 1);
    setIfIdle(ui.texRouting, state.textureFilterRouting ?? 1);
    textureControls.texCutoff.setValueExternal(state.textureCutoffHz ?? 1200);
    textureControls.texResonance.setValueExternal(
      Math.round(((state.textureResonance ?? 12000) / 32767) * 100));
    textureControls.texDecorrelation.setValueExternal(
      Math.round(((state.textureDecorrelation ?? 24576) / 32767) * 100));
    textureControls.texDustDensity.setValueExternal(
      Math.round(((state.textureDustDensity ?? 0) / 32767) * 100));
    textureControls.texDustLevel.setValueExternal(
      Math.round(((state.textureDustLevel ?? 0) / 32767) * 100));
    textureControls.texAmDepth.setValueExternal(
      Math.round(((state.textureAmDepth ?? 0) / 32767) * 100));
    textureControls.texAmRate.setValueExternal(
      state.textureAmRateMillihz ?? 100);
    const textureFlags = state.textureFlags ?? 0;
    ui.textureActivity.textContent = textureFlags & Core.TEXTURE_FLAGS.GATE
      ? "gate"
      : textureFlags & Core.TEXTURE_FLAGS.BURST
        ? "burst"
        : textureFlags & Core.TEXTURE_FLAGS.ACTIVE ? "active" : "idle";
    ui.texGate.classList.toggle("active", Boolean(textureFlags & Core.TEXTURE_FLAGS.GATE));
  renderPercussion(state);
}

const releaseTextureGate = () => {
  sendAction(() => client.setParam(Core.PARAM.TEXTURE_GATE, 0));
};
ui.texGate.addEventListener("pointerup", releaseTextureGate);
ui.texGate.addEventListener("pointercancel", releaseTextureGate);
ui.texGate.addEventListener("pointerleave", releaseTextureGate);
ui.texBurst.addEventListener("click", () => {
  sendAction(() => client.setParam(Core.PARAM.TEXTURE_BURST, 110));
});
ui.texAllOff.addEventListener("click", () => {
  sendAction(() => client.setParam(Core.PARAM.TEXTURE_GATE, 0));
});

ui.qualityProfile.addEventListener("change", () => {
  clearHeldNotes();
  sendAction(() => client.setParam(Core.PARAM.QUALITY_PROFILE,
    Number(ui.qualityProfile.value)));
});
ui.harmonicVoices.addEventListener("change", () => {
  clearHeldNotes();
  sendAction(() => client.setParam(Core.PARAM.HARMONIC_VOICE_LIMIT,
    Number(ui.harmonicVoices.value)));
});

ui.root.addEventListener("change", () => {
  clearHeldNotes();
  buildUserScale();
  sendAction(() => client.setParam(Core.PARAM.HARMONIC_ROOT, Number(ui.root.value)));
});
ui.scale.addEventListener("change", () => {
  clearHeldNotes();
  buildUserScale();
  sendAction(() => client.setParam(Core.PARAM.HARMONIC_SCALE, Number(ui.scale.value)));
});
ui.quantize.addEventListener("change", () => {
  clearHeldNotes();
  sendAction(() => client.setParam(Core.PARAM.HARMONIC_QUANTIZE, ui.quantize.checked ? 1 : 0));
});
function updateRange() {
  let low = Math.max(0, Math.min(116, Math.round(Number(ui.rangeLow.value) || 0)));
  let high = Math.max(11, Math.min(127, Math.round(Number(ui.rangeHigh.value) || 0)));
  if (high < low + 11) {
    high = low + 11;
  }
  ui.rangeLow.value = String(low);
  ui.rangeHigh.value = String(high);
  clearHeldNotes();
  sendAction(() => client.setParam(Core.PARAM.HARMONIC_RANGE_LOW, low));
  sendAction(() => client.setParam(Core.PARAM.HARMONIC_RANGE_HIGH, high));
}
ui.rangeLow.addEventListener("change", updateRange);
ui.rangeHigh.addEventListener("change", updateRange);

ui.osc1Wave.addEventListener("change", () => {
  updateOsc1Summary();
  sendAction(() => client.setParam(Core.PARAM.OSC1_WAVE, Number(ui.osc1Wave.value)));
});
ui.osc2Wave.addEventListener("change", () => {
  updateOsc2Summary();
  sendAction(() => client.setParam(Core.PARAM.OSC2_WAVE, Number(ui.osc2Wave.value)));
});
ui.osc2Ratio.addEventListener("change", () => {
  const ratio = Number(ui.osc2Ratio.value);
  updateOsc2CoarseState();
  updateOsc2Summary();
  sendAction(() => client.setParam(Core.PARAM.OSC2_RATIO, ratio));
});
ui.osc2Coarse.addEventListener("change", () => {
  const value = Math.max(-24, Math.min(24, Math.round(Number(ui.osc2Coarse.value) || 0)));
  ui.osc2Coarse.value = String(value);
  updateOsc2Summary();
  sendAction(() => client.setParam(Core.PARAM.OSC2_COARSE, value));
});
ui.filterMode.addEventListener("change", () => {
  sendAction(() => client.setParam(Core.PARAM.FILTER_MODE, Number(ui.filterMode.value)));
});
function updateCharacter() {
  ui.characterOut.textContent = [ui.driveEnable.checked ? "Drive" : "", ui.foldEnable.checked ? "Fold" : "", ui.syncEnable.checked ? "Sync" : ""].filter(Boolean).join(" + ") || "Clean";
}
ui.driveEnable.addEventListener("change", () => {
  updateCharacter();
  sendAction(() => client.setParam(Core.PARAM.DRIVE_ENABLE, ui.driveEnable.checked ? 1 : 0));
});
ui.foldEnable.addEventListener("change", () => {
  updateCharacter();
  sendAction(() => client.setParam(Core.PARAM.FOLD_ENABLE, ui.foldEnable.checked ? 1 : 0));
});
ui.syncEnable.addEventListener("change", () => {
  updateCharacter();
  sendAction(() => client.setParam(Core.PARAM.SYNC_ENABLE, ui.syncEnable.checked ? 1 : 0));
});

export function initSound() {
  createHarmonicControls();
  createTextureControls();
  buildPercussionControls();
  buildUserScale();
  registerControlPart((enabled) => {
    for (const widget of [
      ...Object.values(harmonicControls),
      ...Object.values(textureControls),
      ...(percussionEditorWidgets
        ? Object.values(percussionEditorWidgets) : []),
    ]) {
      widget.setDisabled(!enabled);
    }
    for (const element of [
      ui.qualityProfile, ui.harmonicVoices, ui.root, ui.scale, ui.quantize,
      ui.rangeLow, ui.rangeHigh, ui.osc1Wave, ui.osc2Wave, ui.osc2Ratio,
      ui.osc2Coarse, ui.filterMode, ui.driveEnable, ui.foldEnable,
      ui.syncEnable, ui.texColor, ui.texFilterMode, ui.texRouting,
      ui.texGate, ui.texBurst, ui.texAllOff,
      ...percussionVoiceButtons.map((entry) => entry.button),
      ...(percussionEditorElements
        ? [percussionEditorElements.model, percussionEditorElements.audition]
        : []),
      ...percussionMappingControls.flatMap((entry) =>
        [entry.note, entry.choke]),
    ]) {
      element.disabled = !enabled;
    }
    for (const button of ui.userScale.querySelectorAll("button")) {
      button.disabled = !enabled || Number(ui.scale.value) !== 6 ||
        button === ui.userScale.firstElementChild;
    }
  });
}
