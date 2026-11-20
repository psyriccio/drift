// Parameter identifiers, enumerations and parameter-layout metadata.

export const PARAM = Object.freeze({
  TEMPO: 0x0100,
  METRONOME_LEVEL: 0x0101,
  TONE_ENABLE: 0x0102,
  HARMONIC_LEVEL: 0x0200,
  HARMONIC_PAN: 0x0201,
  HARMONIC_ATTACK_MS: 0x0202,
  HARMONIC_RELEASE_MS: 0x0203,
  OSC1_LEVEL: 0x0204,
  OSC2_LEVEL: 0x0205,
  OSC2_COARSE: 0x0206,
  OSC2_FINE_CENTS: 0x0207,
  OSC1_WAVE: 0x0208,
  OSC2_WAVE: 0x0209,
  PWM_WIDTH: 0x020a,
  FILTER_CUTOFF_HZ: 0x020b,
  FILTER_RESONANCE: 0x020c,
  FILTER_MODE: 0x020d,
  FILTER_ENV_AMOUNT: 0x020e,
  FILTER_ATTACK_MS: 0x020f,
  FILTER_DECAY_MS: 0x0210,
  FILTER_SUSTAIN: 0x0211,
  FILTER_RELEASE_MS: 0x0212,
  DRIVE_ENABLE: 0x0213,
  DRIVE_AMOUNT: 0x0214,
  FOLD_ENABLE: 0x0215,
  FOLD_AMOUNT: 0x0216,
  SYNC_ENABLE: 0x0217,
  PITCH_DRIFT_CENTS: 0x0218,
  FILTER_DRIFT_CENTS: 0x0219,
  DRIFT_RATE_MILLIHZ: 0x021a,
  HARMONIC_MODE: 0x021b,
  HARMONIC_GLIDE_MS: 0x021c,
  OSC2_RATIO: 0x021d,
  HARMONIC_DISSONANCE_CENTS: 0x021e,
  HARMONIC_ROOT: 0x021f,
  HARMONIC_SCALE: 0x0220,
  HARMONIC_QUANTIZE: 0x0221,
  HARMONIC_USER_SCALE: 0x0222,
  HARMONIC_RANGE_LOW: 0x0223,
  HARMONIC_RANGE_HIGH: 0x0224,
  TEXTURE_LEVEL: 0x0400,
  TEXTURE_WIDTH: 0x0401,
  TEXTURE_FX_SEND: 0x0402,
  TEXTURE_COLOR: 0x0403,
  TEXTURE_FILTER_MODE: 0x0404,
  TEXTURE_FILTER_ROUTING: 0x0405,
  TEXTURE_CUTOFF_HZ: 0x0406,
  TEXTURE_RESONANCE: 0x0407,
  TEXTURE_DECORRELATION: 0x0408,
  TEXTURE_DUST_DENSITY: 0x0409,
  TEXTURE_DUST_LEVEL: 0x040a,
  TEXTURE_AM_DEPTH: 0x040b,
  TEXTURE_AM_RATE_MILLIHZ: 0x040c,
  TEXTURE_GATE: 0x040d,
  TEXTURE_BURST: 0x040e,
  TEXTURE_BURST_MS: 0x040f,
  DELAY_HARMONIC_SEND: 0x0600,
  DELAY_TEXTURE_SEND: 0x0601,
  DELAY_PERCUSSION_SEND: 0x0602,
  DELAY_TIME_MS: 0x0603,
  DELAY_TAPS: 0x0604,
  DELAY_MODE: 0x0605,
  DELAY_FEEDBACK: 0x0606,
  DELAY_DAMPING: 0x0607,
  DELAY_WET: 0x0608,
  DELAY_MOD_DEPTH_MS: 0x0609,
  DELAY_MOD_RATE_MILLIHZ: 0x060a,
  VARIATION_SELECT: 0x0700,
  VARIATION_MODE: 0x0701,
  VARIATION_PROBABILITY: 0x0702,
  VARIATION_SEED: 0x0703,
  REVERB_HARMONIC_SEND: 0x0800,
  REVERB_TEXTURE_SEND: 0x0801,
  REVERB_PERCUSSION_SEND: 0x0802,
  REVERB_SIZE: 0x0803,
  REVERB_DAMPING: 0x0804,
  REVERB_MOD_DEPTH_MS: 0x0805,
  REVERB_MOD_RATE_MILLIHZ: 0x0806,
  REVERB_WET: 0x0807,
  MASTER_VOLUME: 0x0900,
  MOD_LFO_BASE: 0x0a00,
  MOD_LFO_STRIDE: 0x10,
  MOD_LFO_RATE: 0,
  MOD_LFO_SHAPE: 1,
  MOD_LFO_PHASE: 2,
  MOD_WALK_BASE: 0x0a40,
  MOD_WALK_STRIDE: 0x10,
  MOD_WALK_RATE: 0,
  MOD_WALK_SEED: 1,
  MOD_SH_BASE: 0x0a60,
  MOD_SH_STRIDE: 0x10,
  MOD_SH_SEED: 0,
  MOD_CC_BASE: 0x0a80,
  MOD_CC_STRIDE: 0x10,
  MOD_CC_NUMBER: 0,
  MOD_SLOT_BASE: 0x0b00,
  MOD_SLOT_STRIDE: 0x10,
  MOD_SLOT_SOURCE: 0,
  MOD_SLOT_DEST: 1,
  MOD_SLOT_AMOUNT: 2,
  MOD_SLOT_BIPOLAR: 3,
  MACRO_BASE: 0x0c00,
  MACRO_STRIDE: 0x10,
  MACRO_DENSITY: 0,
  MACRO_MOTION: 1,
  MACRO_TENSION: 2,
  MACRO_SPACE: 3,
  MACRO_DIRT: 4,
  MACRO_CHAOS: 5,
  QUALITY_PROFILE: 0x0d00,
  HARMONIC_VOICE_LIMIT: 0x0d01,
  GENERATIVE_SEED: 0x0e00,
  GENERATIVE_LOCK_MASK: 0x0e01,
  GENERATIVE_POLICY: 0x0e02,
  GENERATIVE_PHRASE_BARS: 0x0e03,
  GENERATIVE_DENSITY: 0x0e04,
  GENERATIVE_MAX_CHANGE: 0x0e05,
  GENERATIVE_FILL: 0x0e06,
  GENERATIVE_NOTE_LOW: 0x0e07,
  GENERATIVE_NOTE_HIGH: 0x0e08,
  GENERATIVE_DEGREES: 0x0e09,
  GENERATIVE_REGENERATE: 0x0e0a,
  AUTOSTART: 0x0f00,
});

export const QUALITY_PROFILE = Object.freeze({
  BALANCED_SPACE: 0,
  WIDE_HARMONY: 1,
  COUNT: 2,
});

export const MOD_SOURCE = Object.freeze({
  NONE: 0xff,
  LFO1: 0,
  LFO4: 3,
  WALK1: 4,
  WALK2: 5,
  SH1: 6,
  SH2: 7,
  SEQ1: 8,
  SEQ8: 15,
  CC1: 16,
  CC4: 19,
  COUNT: 20,
});

export const MOD_DEST = Object.freeze({
  NONE: 0xff,
  HARMONIC_PITCH: 0,
  HARMONIC_CUTOFF: 1,
  TEXTURE_CUTOFF: 2,
  TEXTURE_RESONANCE: 3,
  PERCUSSION_TUNE: 4,
  PERCUSSION_DECAY: 5,
  PERCUSSION_DIRT: 6,
  DELAY_TIME: 7,
  DELAY_FEEDBACK: 8,
  DELAY_WET: 9,
  REVERB_SIZE: 10,
  REVERB_DAMPING: 11,
  REVERB_WET: 12,
  MASTER_VOLUME: 13,
  COUNT: 14,
});

export const FLAGS = Object.freeze({
  PLAYING: 0x01,
  TONE: 0x02,
  BLE_CONNECTED: 0x04,
  HARMONIC: 0x08,
  TEXTURE: 0x10,
  PERCUSSION: 0x20,
  AUTOSTART: 0x40,
});

export const HARMONIC_FLAGS = Object.freeze({
  GATE: 0x01,
  ACTIVE: 0x02,
  SUSTAIN: 0x04,
});

export const TEXTURE_FLAGS = Object.freeze({
  GATE: 0x01,
  BURST: 0x02,
  ACTIVE: 0x04,
});

export const TEXTURE_STEP = Object.freeze({
  GATE: 0x01,
  BURST: 0x02,
  FILTER: 0x04,
  HOLD: 0x08,
  ACCENT: 0x10,
});
export const TEXTURE_LANE_COUNT = 2;
export const TEXTURE_MAX_STEPS = 64;
export const TEXTURE_MAX_CHUNK = 16;
export const TEXTURE_STEP_BYTES = 6;

export const PERCUSSION_FLAGS = Object.freeze({
  ACTIVE: 0x01,
});

export const PERCUSSION_STEP = Object.freeze({
  GATE: 0x01,
  ACCENT: 0x02,
});
export const PERCUSSION_VOICE_COUNT = 4;
export const PERCUSSION_LANE_COUNT = 4;
export const PERCUSSION_MAX_STEPS = 64;
export const PERCUSSION_MAX_CHUNK = 16;
export const PERCUSSION_STEP_BYTES = 6;
export const PERCUSSION_PARAM_BASE = 0x0500;
export const PERCUSSION_PARAM_STRIDE = 0x10;
export const PERCUSSION_PARAM = Object.freeze({
  TUNE_HZ: 0,
  DECAY_MS: 1,
  TONE: 2,
  DIRT: 3,
  LEVEL: 4,
  PAN: 5,
  FX_SEND: 6,
  MODEL: 7,
  NOTE: 8,
  CHOKE_GROUP: 9,
  INHARMONICITY: 10,
});

export const PERCUSSION_MODEL = Object.freeze({
  PULSE: 0,
  NOISE: 1,
  METAL: 2,
  MODAL: 3,
});

export const PERCUSSION_DEFAULTS = Object.freeze([
  { tune: 55, decay: 280, tone: 20, dirt: 20, level: 26000, model: 0,
    note: 36, choke: 0, inharmonicity: 64, pan: 0 },
  { tune: 1800, decay: 180, tone: 80, dirt: 30, level: 24000, model: 1,
    note: 38, choke: 0, inharmonicity: 64, pan: 0 },
  { tune: 6500, decay: 180, tone: 100, dirt: 20, level: 19000, model: 2,
    note: 42, choke: 1, inharmonicity: 96, pan: 0 },
  { tune: 440, decay: 600, tone: 70, dirt: 10, level: 22000, model: 3,
    note: 45, choke: 0, inharmonicity: 32, pan: 0 },
]);

export const LANE = Object.freeze({
  ENABLED: 0,
  LENGTH: 1,
  DIVISION: 2,
  DIRECTION: 3,
  PROBABILITY: 4,
  VELOCITY_VARIATION: 5,
  RATCHET: 6,
  SWING: 7,
  MICROTIMING: 8,
  EUCLID_ENABLED: 9,
  EUCLID_MASK_LO: 10,
  EUCLID_MASK_HI: 11,
  SEED: 12,
});
export const LANE_BASE = 0x0300;
export const LANE_STRIDE = 0x10;
export const LANE_COUNT = 8;
export const LANE_MAX_STEPS = 64;
export const LANE_MAX_CHUNK = 16;
export const LANE_STEP_BYTES = 6;
export const LANE_STATE_BASE = 320;
export const LANE_STATE_BYTES = 24;
export const LANE_HARMONIC_SECOND = 7;
export const DELAY_MODE = Object.freeze({
  PINGPONG: 0,
  MULTITAP: 1,
});
export const DELAY_FLAGS = Object.freeze({
  ACTIVE: 0x01,
});
export const DELAY_STATE_BASE = 512;
export const VARIATION_STATE_BASE = 552;
export const REVERB_STATE_BASE = 576;
export const MASTER_STATE_BASE = 616;
export const MOD_SOURCE_STATE_BASE = 640;
export const MOD_LFO_STATE_BASE = 680;
export const MOD_LFO_STATE_STRIDE = 8;
export const MOD_WALK_STATE_BASE = 712;
export const MOD_WALK_STATE_STRIDE = 8;
export const MOD_SH_STATE_BASE = 728;
export const MOD_SH_STATE_STRIDE = 4;
export const MOD_CC_STATE_BASE = 736;
export const MOD_SLOT_STATE_BASE = 744;
export const MOD_SLOT_STATE_STRIDE = 8;
export const MOD_DEST_STATE_BASE = 808;
export const MACRO_STATE_BASE = 836;
export const MACRO_STATE_BYTES = 8;
export const QUALITY_STATE_BASE = 844;
export const GENERATIVE_STATE_BASE = 848;
export const CONTROL_STATE_BASE = 868;
export const HARMONIC_CAPACITY = 4;
export const HARMONIC_VOICE_LIMIT_MAX = 3;
export const MACRO_COUNT = 6;
export const MACRO_NEUTRAL = 64;
export const MACRO_NAMES = Object.freeze([
  "Density", "Motion", "Tension", "Space", "Dirt", "Chaos",
]);
export const REVERB_FLAGS = Object.freeze({
  ACTIVE: 0x01,
});
export const MASTER_FLAGS = Object.freeze({
  ACTIVE: 0x01,
});
export const VARIATION_COUNT = 4;
export const VARIATION_NONE = 0xff;
export const VARIATION_MODE = Object.freeze({
  MANUAL: 0,
  PROBABILITY: 1,
});
export const DIVISION_NAMES = Object.freeze([
  "1/1", "1/2", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32",
]);
export const DIRECTION_NAMES = Object.freeze(["Forward", "Reverse", "Ping-pong"]);

export function euclideanMask(steps, pulses, rotation) {
  const count = Math.max(1, Math.min(64, Math.round(Number(steps) || 16)));
  const hits = Math.max(0, Math.min(count, Math.round(Number(pulses) || 0)));
  const rotate = ((Math.round(Number(rotation) || 0) % count) + count) % count;
  let mask = 0n;
  for (let index = 0; index < count; index += 1) {
    if (((index * hits) % count) < hits) {
      mask |= 1n << BigInt((index + rotate) % count);
    }
  }
  return mask;
}

export function textureLaneParam(lane, field) {
  if (!Number.isInteger(lane) || lane < 0 || lane >= TEXTURE_LANE_COUNT) {
    throw new RangeError("texture lane must be 0..1");
  }
  return laneParam(lane + 1, field);
}

export function laneParam(lane, field) {
  if (!Number.isInteger(lane) || lane < 0 || lane >= LANE_COUNT) {
    throw new RangeError("lane must be 0..7");
  }
  if (!Number.isInteger(field) || field < LANE.ENABLED || field > LANE.SEED) {
    throw new RangeError("lane field must be 0..12");
  }
  return LANE_BASE + lane * LANE_STRIDE + field;
}

export function percussionLaneParam(lane, field) {
  if (!Number.isInteger(lane) || lane < 0 || lane >= PERCUSSION_LANE_COUNT) {
    throw new RangeError("percussion lane must be 0..3");
  }
  return laneParam(lane + 3, field);
}

export function percussionParam(voice, field) {
  if (!Number.isInteger(voice) || voice < 0 ||
      voice >= PERCUSSION_VOICE_COUNT) {
    throw new RangeError("percussion voice must be 0..3");
  }
  if (!Number.isInteger(field) || field < PERCUSSION_PARAM.TUNE_HZ ||
      field > PERCUSSION_PARAM.INHARMONICITY) {
    throw new RangeError("percussion field must be 0..10");
  }
  return PERCUSSION_PARAM_BASE + voice * PERCUSSION_PARAM_STRIDE + field;
}

export function modLfoParam(index, field) {
  if (!Number.isInteger(index) || index < 0 || index > 3) {
    throw new RangeError("LFO must be 0..3");
  }
  if (!Number.isInteger(field) || field < 0 || field > 2) {
    throw new RangeError("LFO field must be 0..2");
  }
  return PARAM.MOD_LFO_BASE + index * PARAM.MOD_LFO_STRIDE + field;
}

export function modWalkParam(index, field) {
  if (!Number.isInteger(index) || index < 0 || index > 1) {
    throw new RangeError("random walk must be 0..1");
  }
  if (!Number.isInteger(field) || field < 0 || field > 1) {
    throw new RangeError("random walk field must be 0..1");
  }
  return PARAM.MOD_WALK_BASE + index * PARAM.MOD_WALK_STRIDE + field;
}

export function modShParam(index) {
  if (!Number.isInteger(index) || index < 0 || index > 1) {
    throw new RangeError("sample and hold must be 0..1");
  }
  return PARAM.MOD_SH_BASE + index * PARAM.MOD_SH_STRIDE +
    PARAM.MOD_SH_SEED;
}

export function modCcParam(index) {
  if (!Number.isInteger(index) || index < 0 || index > 3) {
    throw new RangeError("MIDI CC source must be 0..3");
  }
  return PARAM.MOD_CC_BASE + index * PARAM.MOD_CC_STRIDE +
    PARAM.MOD_CC_NUMBER;
}

export function macroParam(index) {
  if (!Number.isInteger(index) || index < 0 || index >= MACRO_COUNT) {
    throw new RangeError("macro must be 0..5");
  }
  return PARAM.MACRO_BASE + index * PARAM.MACRO_STRIDE;
}

export function macroPercent(value) {
  return Math.round(
    (Math.max(0, Math.min(127, Number(value) || 0)) / 127) * 100,
  );
}

export function macroToWire(percent) {
  return Math.round(
    (Math.max(0, Math.min(100, Number(percent) || 0)) / 100) * 127,
  );
}

export function qualityMaxVoices(profile) {
  return profile === QUALITY_PROFILE.WIDE_HARMONY
    ? HARMONIC_VOICE_LIMIT_MAX
    : 2;
}

export function qualityProfileName(profile) {
  return profile === QUALITY_PROFILE.WIDE_HARMONY
    ? "Wide Harmony"
    : "Balanced Space";
}

export function qualityVoiceLimit(profile, limit) {
  const maximum = qualityMaxVoices(profile);
  return Math.max(2, Math.min(maximum, Number(limit) || 2));
}

export function modSlotParam(slot, field) {
  if (!Number.isInteger(slot) || slot < 0 || slot > 7) {
    throw new RangeError("modulation slot must be 0..7");
  }
  if (!Number.isInteger(field) || field < 0 || field > 3) {
    throw new RangeError("modulation slot field must be 0..3");
  }
  return PARAM.MOD_SLOT_BASE + slot * PARAM.MOD_SLOT_STRIDE + field;
}
