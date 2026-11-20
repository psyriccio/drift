// Lane, texture and percussion step payload codecs.
import {
  LANE_STEP_BYTES,
  PERCUSSION_STEP_BYTES,
  TEXTURE_STEP_BYTES,
} from "./parameters.js";

export function encodeLaneStep(step) {
  const input = step && Array.isArray(step.notes) ? step.notes : [];
  const notes = [];
  for (const value of input) {
    const note = Math.round(Number(value));
    if (!Number.isInteger(note) || note < 0 || note > 127) {
      throw new RangeError("lane notes must be 0..127");
    }
    if (!notes.includes(note) && notes.length < 4) {
      notes.push(note);
    }
  }
  notes.sort((a, b) => a - b);
  const velocity = Math.round(Number(step?.velocity ?? 100));
  if (!Number.isInteger(velocity) || velocity < 1 || velocity > 127) {
    throw new RangeError("lane velocity must be 1..127");
  }
  const out = new Uint8Array(LANE_STEP_BYTES);
  out.fill(0xff, 0, 4);
  for (let index = 0; index < notes.length; index += 1) {
    out[index] = notes[index];
  }
  out[4] = velocity;
  return out;
}

export function decodeLaneStep(bytes, offset = 0) {
  if (!bytes || offset < 0 || offset + LANE_STEP_BYTES > bytes.length) {
    throw new RangeError("invalid lane step bytes");
  }
  const notes = [];
  for (let index = 0; index < 4; index += 1) {
    const note = bytes[offset + index];
    if (note !== 0xff && note <= 127) {
      notes.push(note);
    }
  }
  return { notes, velocity: bytes[offset + 4] || 100, flags: bytes[offset + 5] };
}

export function encodeTextureStep(step) {
  const flags = Math.round(Number(step?.flags ?? 0));
  if (!Number.isInteger(flags) || flags < 0 || flags > 0x1f) {
    throw new RangeError("texture step flags must be 0..31");
  }
  const values = [
    Math.round(Number(step?.velocity ?? 100)),
    Math.round(Number(step?.cutoff ?? 64)),
    Math.round(Number(step?.resonance ?? 48)),
    Math.round(Number(step?.burst ?? 14)),
    Math.round(Number(step?.hold ?? 64)),
  ];
  if (!values.every((value) => Number.isInteger(value) && value >= 0 && value <= 127)) {
    throw new RangeError("texture step values must be 1..127");
  }
  return Uint8Array.of(flags, ...values);
}

export function decodeTextureStep(bytes, offset = 0) {
  if (!bytes || offset < 0 || offset + TEXTURE_STEP_BYTES > bytes.length) {
    throw new RangeError("invalid texture step bytes");
  }
  return {
    flags: bytes[offset],
    velocity: bytes[offset + 1] || 100,
    cutoff: bytes[offset + 2],
    resonance: bytes[offset + 3],
    burst: bytes[offset + 4],
    hold: bytes[offset + 5],
  };
}

export function encodePercussionStep(step) {
  const flags = Math.round(Number(step?.flags ?? 0));
  if (!Number.isInteger(flags) || flags < 0 || flags > 0x03) {
    throw new RangeError("percussion step flags must be 0..3");
  }
  const values = [
    Math.round(Number(step?.velocity ?? 100)),
    Math.round(Number(step?.tune ?? 64)),
    Math.round(Number(step?.decay ?? 64)),
    Math.round(Number(step?.tone ?? 64)),
    Math.round(Number(step?.dirt ?? 64)),
  ];
  if (!values.every((value) => Number.isInteger(value) && value >= 0 && value <= 127) ||
      values[0] < 1) {
    throw new RangeError("percussion step values must be 1..127");
  }
  return Uint8Array.of(flags, ...values);
}

export function decodePercussionStep(bytes, offset = 0) {
  if (!bytes || offset < 0 || offset + PERCUSSION_STEP_BYTES > bytes.length) {
    throw new RangeError("invalid percussion step bytes");
  }
  return {
    flags: bytes[offset],
    velocity: bytes[offset + 1] || 100,
    tune: bytes[offset + 2],
    decay: bytes[offset + 3],
    tone: bytes[offset + 4],
    dirt: bytes[offset + 5],
  };
}
