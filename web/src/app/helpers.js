// Pure formatting, normalisation and vocabulary helpers shared by the
// application workspaces. No DOM access and no session state.

import * as Core from "../core/index.js";

export const envMsToFraction = (ms) => Math.log(Math.max(1, ms)) / Math.log(20000);
export const envMsFromFraction = (fraction) =>
  Math.max(1, Math.round(Math.pow(20000, fraction)));
export const cutoffHzToFraction = (hz) =>
  Math.log(Math.max(20, hz) / 20) / Math.log(900);
export const cutoffHzFromFraction = (fraction) =>
  Math.round(20 * Math.pow(900, fraction));
export const percentToWire = (percent) => Math.round((percent * 32767) / 100);
export const signedPercent = (value) =>
  value === 0 ? "0%" : `${value > 0 ? "+" : ""}${value}%`;
export const signedCents = (value) =>
  value === 0 ? "0 ct" : `${value > 0 ? "+" : ""}${value} ct`;

export const millihzFormat = (millihz) => `${(millihz / 1000).toFixed(3)} Hz`;

export function signedText(value) {
  return `${value >= 0 ? "+" : ""}${value}`;
}

export const LANE_DEFS = [
  { slot: 0, name: "H1", engine: "harmonic", lane: 0 },
  { slot: 1, name: "T1", engine: "texture", lane: 0 },
  { slot: 2, name: "T2", engine: "texture", lane: 1 },
  { slot: 3, name: "P1", engine: "percussion", lane: 0 },
  { slot: 4, name: "P2", engine: "percussion", lane: 1 },
  { slot: 5, name: "P3", engine: "percussion", lane: 2 },
  { slot: 6, name: "P4", engine: "percussion", lane: 3 },
  { slot: 7, name: "H2", engine: "harmonic", lane: Core.LANE_HARMONIC_SECOND },
];

export const PERCUSSION_MODEL_NAMES = ["Pulse", "Noise", "Metal", "Modal"];
export const PERCUSSION_TUNE_RANGES = Object.freeze([
  Object.freeze({ min: 20, max: 200 }),
  Object.freeze({ min: 80, max: 8000 }),
  Object.freeze({ min: 400, max: 12000 }),
  Object.freeze({ min: 40, max: 4000 }),
]);

export const generativeLocks = [
  { bit: 0, label: "H1" },
  { bit: 7, label: "H2" },
  { bit: 1, label: "T1" },
  { bit: 2, label: "T2" },
  { bit: 3, label: "P1" },
  { bit: 4, label: "P2" },
  { bit: 5, label: "P3" },
  { bit: 6, label: "P4" },
];
export const generativeDegreeNames = [
  "1", "b2", "2", "b3", "3", "4", "b5", "5", "b6", "6", "b7", "7",
];
export function emptyStep() {
  return { notes: [], velocity: 100 };
}

export function normalizeStep(step) {
  const notes = [];
  if (step && Array.isArray(step.notes)) {
    for (const value of step.notes) {
      const note = Math.round(Number(value));
      if (note >= 0 && note <= 127 && !notes.includes(note) && notes.length < 4) {
        notes.push(note);
      }
    }
  }
  notes.sort((a, b) => a - b);
  const velocity = Math.round(Number(step?.velocity ?? 100));
  return {
    notes,
    velocity: Math.max(1, Math.min(127, Number.isFinite(velocity) ? velocity : 100)),
  };
}

export const PAGE_STEPS = 16;

export function pageCount(length) {
  return Math.max(1, Math.ceil(length / PAGE_STEPS));
}

export function pageOfStep(step) {
  return Math.max(0, Math.floor(step / PAGE_STEPS));
}

export function pageRange(length, page) {
  const pages = pageCount(length);
  const safe = Math.max(0, Math.min(pages - 1, page));
  const start = safe * PAGE_STEPS;
  return { page: safe, pages, start, end: Math.min(length, start + PAGE_STEPS) };
}

export function emptyTextureStep() {
  return {
    flags: 0,
    velocity: 100,
    cutoff: 64,
    resonance: 48,
    burst: 14,
    hold: 64,
  };
}

export function normalizeTextureStep(step) {
  const clamp = (value, low, high, fallback) => {
    const number = Math.round(Number(value ?? fallback));
    return Number.isFinite(number) ? Math.max(low, Math.min(high, number)) : fallback;
  };
  return {
    flags: clamp(step?.flags, 0, 0x1f, 0),
    velocity: clamp(step?.velocity, 1, 127, 100),
    cutoff: clamp(step?.cutoff, 0, 127, 64),
    resonance: clamp(step?.resonance, 0, 127, 48),
    burst: clamp(step?.burst, 0, 127, 14),
    hold: clamp(step?.hold, 0, 127, 64),
  };
}

export function textureSlotOf(lane) {
  return lane === 0 ? 1 : 2;
}

export function textureFlagText(flags) {
  return [
    flags & Core.TEXTURE_STEP.GATE ? "G" : "",
    flags & Core.TEXTURE_STEP.BURST ? "B" : "",
    flags & Core.TEXTURE_STEP.FILTER ? "F" : "",
    flags & Core.TEXTURE_STEP.HOLD ? "H" : "",
  ].filter(Boolean).join("");
}

export function emptyPercussionStep() {
  return {
    flags: 0,
    velocity: 100,
    tune: 64,
    decay: 64,
    tone: 64,
    dirt: 64,
  };
}

export function normalizePercussionStep(step) {
  const clamp = (value, low, high, fallback) => {
    const number = Math.round(Number(value ?? fallback));
    return Number.isFinite(number) ? Math.max(low, Math.min(high, number)) : fallback;
  };
  return {
    flags: clamp(step?.flags, 0, 0x03, 0),
    velocity: clamp(step?.velocity, 1, 127, 100),
    tune: clamp(step?.tune, 0, 127, 64),
    decay: clamp(step?.decay, 0, 127, 64),
    tone: clamp(step?.tone, 0, 127, 64),
    dirt: clamp(step?.dirt, 0, 127, 64),
  };
}

export function percussionSlotOf(lane) {
  return lane + 3;
}

export function percussionFlagText(flags) {
  return [
    flags & Core.PERCUSSION_STEP.GATE ? "G" : "",
    flags & Core.PERCUSSION_STEP.ACCENT ? "A" : "",
  ].filter(Boolean).join("");
}

export const MOD_SOURCE_NAMES = [
  "LFO 1", "LFO 2", "LFO 3", "LFO 4",
  "Walk 1", "Walk 2", "S&H 1", "S&H 2",
  "Seq 1", "Seq 2", "Seq 3", "Seq 4",
  "Seq 5", "Seq 6", "Seq 7", "Seq 8",
  "CC 1", "CC 2", "CC 3", "CC 4",
];
export const MOD_DEST_NAMES = [
  "Harmonic pitch", "Harmonic cutoff", "Texture cutoff",
  "Texture resonance", "Percussion tune", "Percussion decay",
  "Percussion dirt", "Delay time", "Delay feedback", "Delay wet",
  "Reverb size", "Reverb damping", "Reverb wet", "Master volume",
];
export const LFO_SHAPE_NAMES = ["Sine", "Triangle", "Saw up", "Saw down",
  "Square"];

export function modulationPercent(value, bipolar) {
  const q15 = Number(value) || 0;
  void bipolar;
  return `${Math.round((q15 / 32767) * 100)}%`;
}

export const DIAG_CUES = { fault: "\u2715", warn: "\u25B2", ok: "\u2713" };

export function texturePercentQ15(value) {
  return Math.max(0, Math.min(32767,
    Math.round((Math.max(0, Math.min(100, Number(value) || 0)) * 32767) / 100)));
}

export function textureWidthQ15(value) {
  return Math.max(0, Math.min(32767,
    Math.round((Math.max(0, Math.min(200, Number(value) || 0)) * 32767) / 200)));
}
export const LOG_CUES = { bad: "\u2715", good: "\u2713", warn: "\u25B2" };
