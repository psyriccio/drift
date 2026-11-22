// Scene binary and JSON codecs: header, section layout, factory names and
// parameter validation. No DOM.
import { crc32 } from "./crc.js";
import {
  HARMONIC_CAPACITY,
  LANE_COUNT,
  MACRO_COUNT,
  PERCUSSION_LANE_COUNT,
  PERCUSSION_VOICE_COUNT,
  TEXTURE_LANE_COUNT,
  VARIATION_COUNT,
} from "./parameters.js";

export const SCENE_MAGIC = 0x43535244;
export const SCENE_SCHEMA_MAJOR = 1;
export const SCENE_SCHEMA_MINOR = 1;
export const GENERATIVE_POLICY = Object.freeze({
  REPEAT: 0,
  EVOLVE: 1,
});
export const GENERATIVE_LOCK_GLOBAL = 0x8000;
export const GENERATIVE_DEFAULTS = Object.freeze({
  seed: 0x6d2b79f5,
  generation: 0,
  policy: 0,
  lockMask: 0,
  phraseBars: 4,
  density: 35,
  maxChange: 2,
  fill: 30,
  noteLow: 36,
  noteHigh: 96,
  degrees: 0x0fff,
});
export const SCENE_HEADER_SIZE = 16;
export const SCENE_MAX_BYTES = 32768;
export const SCENE_SLOT_COUNT = 8;
export const FACTORY_SCENES = Object.freeze([
  "Slow Field",
  "Shortwave Garden",
  "Rust Mechanics",
  "Falling Orbits",
  "Glass Estuary",
  "Low Tide Relay",
  "Aerial Ferrofluid",
  "Distant Chapel",
  "Solar Dust",
  "Rain on Glass",
  "Suspended Signal",
  "Granite Harmonics",
  "Polar Loom",
  "Night Reservoir",
  "Velvet Meridian",
  "Glassine Canopy",
  "Subterranean Bloom",
  "Cinder Horizon",
  "Silent Relay",
  "Opaline Drift",
  "Winter Sirens",
  "Hollow Aurora",
  "Memory Bracken",
  "Eventide Static",
  "Fracture Nursery",
  "Copper Polynomial",
  "Broken Tessellations",
  "Latency Cathedral",
  "Glass Cipher",
  "Servo Lament",
  "Violet Interrupt",
  "Asymmetric Bloom",
  "Null Pointer Dub",
  "Terminal Frost",
  "Parallax Servo",
  "Iridescent Glitch",
  "Fractal Knife",
  "Modular Torrent",
  "Cobalt Syntax",
  "Broken Vector",
  "Chrome Labyrinth",
  "Phantom Register",
  "Pixel Requiem",
  "Machine Reverie",
  "Blackboard Echo",
  "Copper Spring Dub",
  "Midnight Version",
  "Red Clay Echoes",
  "Submarine Skank",
  "Velvet One Drop",
  "Static Horizon Dub",
  "Thunderclap Tape",
  "Ghost Channel",
  "Kingston Orbital",
  "Concrete Pulse",
  "Berlin Shadows",
  "Acid Meridian",
  "Warehouse Signal",
  "Hypnotic Circuit",
  "Detroit Dawn",
  "Sub Bass Ritual",
  "Modular Pressure",
  "Iron Cathedral",
  "Rave Ghost",
  "Kinetic Bloom",
  "Midnight Motor",
  "Tunnel Vision",
  "Analog Surge",
  "Industrial Rite",
  "Strobe Memory",
  "Machine Funk",
  "Acid Rain",
  "Afterhours Relay",
  "Final Sequence",
  "Breakwater",
  "Jungle Circuit",
  "Sub Pressure",
  "Amen Signal",
  "Liquid Meridian",
  "Roller State",
  "Neuro Current",
  "Night Transit",
  "Bassline Oracle",
  "Chrome Breaks",
  "Deep Step",
  "Razor Rhythm",
  "Velvet Jungle",
  "Darkside Relay",
  "Solar Roller",
  "Ghost Amen",
  "Urban Frequency",
  "Fractal Break",
  "Low End Theory",
  "Final Drop",
  "Goa Horizon",
  "Fractal Forest",
  "Psychedelic Pulse",
  "Alien Ritual",
  "Full On Sunrise",
  "Twilight Circuit",
  "Mushroom Signal",
  "Astral Bass",
  "Sonic Mandala",
  "Lunar Trip",
  "Electric Shaman",
  "Hyperspace Relay",
  "Crystal Trance",
  "Quantum Kriya",
  "Neon Serpent",
  "Cosmic Offbeat",
  "Digital Soma",
  "Infinite Loop",
  "Desert Yantra",
  "Final Ascension",
]);
export const FACTORY_SCENE_GROUPS = Object.freeze([
  Object.freeze({ label: "Original", first: 0, last: 3 }),
  Object.freeze({ label: "Ambient / Drone", first: 4, last: 23 }),
  Object.freeze({ label: "IDM", first: 24, last: 43 }),
  Object.freeze({ label: "Dub", first: 44, last: 53 }),
  Object.freeze({ label: "Techno", first: 54, last: 73 }),
  Object.freeze({ label: "DnB", first: 74, last: 93 }),
  Object.freeze({ label: "Psy-Trance", first: 94, last: FACTORY_SCENES.length - 1 }),
]);
export const SCENE_SECTION = Object.freeze({
  TRANSPORT: 1,
  HARMONIC_FIELD: 2,
  HARMONIC_VOICES: 3,
  PATTERNS: 4,
  TEXTURE: 5,
  PERCUSSION: 6,
  DELAY: 7,
  REVERB: 8,
  MASTER: 9,
  MODULATION: 10,
  MODULATION_BASE: 11,
  MACROS: 12,
  PERFORMANCE_BASE: 13,
  QUALITY: 14,
  SEED_POLICY: 15,
});
export const SCENE_SECTION_COUNT = 15;

export class SceneReader {
  constructor(bytes, start, length) {
    this.bytes = bytes;
    this.view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
    this.position = start;
    this.end = start + length;
  }

  need(count) {
    if (this.position + count > this.end) {
      throw new Error(`scene data ends at byte ${this.position}`);
    }
  }

  u8() {
    this.need(1);
    return this.bytes[this.position++];
  }

  i8() {
    return (this.u8() << 24) >> 24;
  }

  u16() {
    this.need(2);
    const value = this.view.getUint16(this.position, true);
    this.position += 2;
    return value;
  }

  i16() {
    this.need(2);
    const value = this.view.getInt16(this.position, true);
    this.position += 2;
    return value;
  }

  u32() {
    this.need(4);
    const value = this.view.getUint32(this.position, true);
    this.position += 4;
    return value;
  }

  i32() {
    this.need(4);
    const value = this.view.getInt32(this.position, true);
    this.position += 4;
    return value;
  }

  u64() {
    const low = this.u32();
    const high = this.u32();
    return (BigInt(high) << 32n) | BigInt(low);
  }

  bool() {
    return this.u8() !== 0;
  }

  skip(count) {
    this.need(count);
    this.position += count;
  }

  remaining() {
    return this.end - this.position;
  }
}

export class SceneWriter {
  constructor() {
    this.bytes = new Uint8Array(SCENE_MAX_BYTES);
    this.view = new DataView(this.bytes.buffer);
    this.position = 0;
  }

  u8(value) {
    this.bytes[this.position++] = value & 0xff;
  }

  i8(value) {
    this.u8(value < 0 ? value + 0x100 : value);
  }

  u16(value) {
    this.view.setUint16(this.position, value & 0xffff, true);
    this.position += 2;
  }

  i16(value) {
    this.view.setInt16(this.position, value, true);
    this.position += 2;
  }

  u32(value) {
    this.view.setUint32(this.position, value >>> 0, true);
    this.position += 4;
  }

  i32(value) {
    this.view.setInt32(this.position, value | 0, true);
    this.position += 4;
  }

  u64(value) {
    const big = BigInt(value);
    this.u32(Number(big & 0xffffffffn));
    this.u32(Number((big >> 32n) & 0xffffffffn));
  }

  bool(value) {
    this.u8(value ? 1 : 0);
  }

  beginSection(id) {
    this.u16(id);
    const lengthPosition = this.position;
    this.u16(0);
    return lengthPosition;
  }

  endSection(lengthPosition) {
    this.view.setUint16(lengthPosition, this.position - lengthPosition - 2,
      true);
  }

  bytesView() {
    return this.bytes.slice(0, this.position);
  }
}

export function readHarmonicParams(reader) {
  return {
    pwmWidth: reader.u16(),
    level: reader.i32(),
    pan: reader.i16(),
    attackMs: reader.u32(),
    releaseMs: reader.u32(),
    osc1Level: reader.i32(),
    osc2Level: reader.i32(),
    osc2Coarse: reader.i8(),
    osc2FineCents: reader.i16(),
    osc2Ratio: reader.u8(),
    dissonanceCents: reader.u8(),
    osc1Wave: reader.u8(),
    osc2Wave: reader.u8(),
    pitchBendRange: reader.u8(),
    filterCutoffHz: reader.u32(),
    filterResonance: reader.i32(),
    filterMode: reader.u8(),
    filterEnvAmount: reader.i32(),
    filterAttackMs: reader.u32(),
    filterDecayMs: reader.u32(),
    filterSustain: reader.i32(),
    filterReleaseMs: reader.u32(),
    driveAmount: reader.i32(),
    driveEnabled: reader.bool() ? 1 : 0,
    foldAmount: reader.i32(),
    foldEnabled: reader.bool() ? 1 : 0,
    syncEnabled: reader.bool() ? 1 : 0,
    pitchDriftCents: reader.u16(),
    filterDriftCents: reader.u16(),
    driftRateMillihz: reader.u16(),
  };
}

export function writeHarmonicParams(writer, params) {
  writer.u16(params.pwmWidth);
  writer.i32(params.level);
  writer.i16(params.pan);
  writer.u32(params.attackMs);
  writer.u32(params.releaseMs);
  writer.i32(params.osc1Level);
  writer.i32(params.osc2Level);
  writer.i8(params.osc2Coarse);
  writer.i16(params.osc2FineCents);
  writer.u8(params.osc2Ratio);
  writer.u8(params.dissonanceCents);
  writer.u8(params.osc1Wave);
  writer.u8(params.osc2Wave);
  writer.u8(params.pitchBendRange);
  writer.u32(params.filterCutoffHz);
  writer.i32(params.filterResonance);
  writer.u8(params.filterMode);
  writer.i32(params.filterEnvAmount);
  writer.u32(params.filterAttackMs);
  writer.u32(params.filterDecayMs);
  writer.i32(params.filterSustain);
  writer.u32(params.filterReleaseMs);
  writer.i32(params.driveAmount);
  writer.bool(params.driveEnabled);
  writer.i32(params.foldAmount);
  writer.bool(params.foldEnabled);
  writer.bool(params.syncEnabled);
  writer.u16(params.pitchDriftCents);
  writer.u16(params.filterDriftCents);
  writer.u16(params.driftRateMillihz);
}

export function readSequencerPattern(reader) {
  const steps = [];
  for (let step = 0; step < 64; step += 1) {
    steps.push({
      notes: [reader.u8(), reader.u8(), reader.u8(), reader.u8()],
      velocity: reader.u8(),
      flags: reader.u8(),
    });
  }
  const mask = reader.u64();
  return {
    euclideanMask: `0x${mask.toString(16).padStart(16, "0")}`,
    seed: reader.u32(),
    length: reader.u8(),
    division: reader.u8(),
    direction: reader.u8(),
    probability: reader.u8(),
    velocityVariation: reader.u8(),
    ratchet: reader.u8(),
    swing: reader.u8(),
    microtiming: reader.i16(),
    euclideanEnabled: reader.bool(),
    enabled: reader.bool(),
    steps,
  };
}

export function writeSequencerPattern(writer, pattern) {
  for (let step = 0; step < 64; step += 1) {
    const entry = pattern.steps[step];
    for (let note = 0; note < 4; note += 1) {
      writer.u8(entry.notes[note]);
    }
    writer.u8(entry.velocity);
    writer.u8(entry.flags);
  }
  writer.u64(BigInt(pattern.euclideanMask));
  writer.u32(pattern.seed);
  writer.u8(pattern.length);
  writer.u8(pattern.division);
  writer.u8(pattern.direction);
  writer.u8(pattern.probability);
  writer.u8(pattern.velocityVariation);
  writer.u8(pattern.ratchet);
  writer.u8(pattern.swing);
  writer.i16(pattern.microtiming);
  writer.bool(pattern.euclideanEnabled);
  writer.bool(pattern.enabled);
}

export function readTexturePattern(reader) {
  const steps = [];
  for (let step = 0; step < 64; step += 1) {
    steps.push({
      flags: reader.u8(),
      velocity: reader.u8(),
      cutoff: reader.u8(),
      resonance: reader.u8(),
      burst: reader.u8(),
      hold: reader.u8(),
    });
  }
  return { steps };
}

export function writeTexturePattern(writer, pattern) {
  for (let step = 0; step < 64; step += 1) {
    const entry = pattern.steps[step];
    writer.u8(entry.flags);
    writer.u8(entry.velocity);
    writer.u8(entry.cutoff);
    writer.u8(entry.resonance);
    writer.u8(entry.burst);
    writer.u8(entry.hold);
  }
}

export function readPercussionPattern(reader) {
  const steps = [];
  for (let step = 0; step < 64; step += 1) {
    steps.push({
      flags: reader.u8(),
      velocity: reader.u8(),
      tune: reader.u8(),
      decay: reader.u8(),
      tone: reader.u8(),
      dirt: reader.u8(),
    });
  }
  return { steps };
}

export function writePercussionPattern(writer, pattern) {
  for (let step = 0; step < 64; step += 1) {
    const entry = pattern.steps[step];
    writer.u8(entry.flags);
    writer.u8(entry.velocity);
    writer.u8(entry.tune);
    writer.u8(entry.decay);
    writer.u8(entry.tone);
    writer.u8(entry.dirt);
  }
}

export function readPercussionParams(reader) {
  return {
    tuneHz: reader.u16(),
    decayMs: reader.u16(),
    tone: reader.u8(),
    dirt: reader.u8(),
    level: reader.u16(),
    pan: reader.i16(),
    fxSend: reader.u16(),
    model: reader.u8(),
    note: reader.u8(),
    chokeGroup: reader.u8(),
    inharmonicity: reader.u8(),
  };
}

export function writePercussionParams(writer, params) {
  writer.u16(params.tuneHz);
  writer.u16(params.decayMs);
  writer.u8(params.tone);
  writer.u8(params.dirt);
  writer.u16(params.level);
  writer.i16(params.pan);
  writer.u16(params.fxSend);
  writer.u8(params.model);
  writer.u8(params.note);
  writer.u8(params.chokeGroup);
  writer.u8(params.inharmonicity);
}

export function readScenePatternBank(reader) {
  const bank = { harmonic: [], texture: [], percussion: [] };
  for (let lane = 0; lane < LANE_COUNT; lane += 1) {
    bank.harmonic.push(readSequencerPattern(reader));
  }
  for (let lane = 0; lane < TEXTURE_LANE_COUNT; lane += 1) {
    bank.texture.push(readTexturePattern(reader));
  }
  for (let lane = 0; lane < PERCUSSION_LANE_COUNT; lane += 1) {
    bank.percussion.push(readPercussionPattern(reader));
  }
  return bank;
}

export function writeScenePatternBank(writer, bank) {
  for (let lane = 0; lane < LANE_COUNT; lane += 1) {
    writeSequencerPattern(writer, bank.harmonic[lane]);
  }
  for (let lane = 0; lane < TEXTURE_LANE_COUNT; lane += 1) {
    writeTexturePattern(writer, bank.texture[lane]);
  }
  for (let lane = 0; lane < PERCUSSION_LANE_COUNT; lane += 1) {
    writePercussionPattern(writer, bank.percussion[lane]);
  }
}

export function readSceneModulation(reader) {
  const scene = { lfo: [], walk: [], sampleHold: [], cc: [], slots: [] };
  for (let i = 0; i < 4; i += 1) {
    scene.lfo.push({
      rateMillihz: reader.u16(),
      phaseDegrees: reader.u16(),
      shape: reader.u8(),
    });
  }
  for (let i = 0; i < 2; i += 1) {
    scene.walk.push({ rateMillihz: reader.u16(), seed: reader.u32() });
  }
  for (let i = 0; i < 2; i += 1) {
    scene.sampleHold.push({ seed: reader.u32() });
  }
  for (let i = 0; i < 4; i += 1) {
    scene.cc.push({ controller: reader.u8() });
  }
  for (let i = 0; i < 8; i += 1) {
    scene.slots.push({
      source: reader.u8(),
      destination: reader.u8(),
      amount: reader.i16(),
      bipolar: reader.u8(),
    });
  }
  return scene;
}

export function writeSceneModulation(writer, modulation) {
  for (const lfo of modulation.lfo) {
    writer.u16(lfo.rateMillihz);
    writer.u16(lfo.phaseDegrees);
    writer.u8(lfo.shape);
  }
  for (const walk of modulation.walk) {
    writer.u16(walk.rateMillihz);
    writer.u32(walk.seed);
  }
  for (const hold of modulation.sampleHold) {
    writer.u32(hold.seed);
  }
  for (const cc of modulation.cc) {
    writer.u8(cc.controller);
  }
  for (const slot of modulation.slots) {
    writer.u8(slot.source);
    writer.u8(slot.destination);
    writer.i16(slot.amount);
    writer.u8(slot.bipolar);
  }
}

export function readModulationBase(reader) {
  const base = {
    harmonicCutoffHz: reader.u16(),
    textureCutoffHz: reader.u16(),
    textureResonance: reader.i16(),
    percussionTuneHz: [],
    percussionDecayMs: [],
    percussionDirt: [],
  };
  for (let i = 0; i < 4; i += 1) {
    base.percussionTuneHz.push(reader.u16());
  }
  for (let i = 0; i < 4; i += 1) {
    base.percussionDecayMs.push(reader.u16());
  }
  for (let i = 0; i < 4; i += 1) {
    base.percussionDirt.push(reader.u8());
  }
  base.delayTimeMs = reader.u16();
  base.delayFeedback = reader.u16();
  base.delayWet = reader.u16();
  base.reverbSize = reader.u16();
  base.reverbDamping = reader.u16();
  base.reverbWet = reader.u16();
  base.masterVolume = reader.u16();
  return base;
}

export function writeModulationBase(writer, base) {
  writer.u16(base.harmonicCutoffHz);
  writer.u16(base.textureCutoffHz);
  writer.i16(base.textureResonance);
  for (const value of base.percussionTuneHz) {
    writer.u16(value);
  }
  for (const value of base.percussionDecayMs) {
    writer.u16(value);
  }
  for (const value of base.percussionDirt) {
    writer.u8(value);
  }
  writer.u16(base.delayTimeMs);
  writer.u16(base.delayFeedback);
  writer.u16(base.delayWet);
  writer.u16(base.reverbSize);
  writer.u16(base.reverbDamping);
  writer.u16(base.reverbWet);
  writer.u16(base.masterVolume);
}

export function readPerformanceBase(reader) {
  const base = {
    harmonicResonance: reader.u16(),
    harmonicDrive: reader.u16(),
    harmonicFold: reader.u16(),
    harmonicDriveEnabled: reader.u8(),
    harmonicFoldEnabled: reader.u8(),
    harmonicDissonanceCents: reader.u8(),
    harmonicPitchDriftCents: reader.u16(),
    harmonicFilterDriftCents: reader.u16(),
    textureWidth: reader.u16(),
    percussionInharmonicity: [],
  };
  for (let i = 0; i < 4; i += 1) {
    base.percussionInharmonicity.push(reader.u8());
  }
  base.delayHarmonicSend = reader.u16();
  base.delayTextureSend = reader.u16();
  base.delayPercussionSend = reader.u16();
  base.reverbHarmonicSend = reader.u16();
  base.reverbTextureSend = reader.u16();
  base.reverbPercussionSend = reader.u16();
  base.delayModDepthMs = reader.u16();
  base.reverbModDepthMs = reader.u16();
  return base;
}

export function writePerformanceBase(writer, base) {
  writer.u16(base.harmonicResonance);
  writer.u16(base.harmonicDrive);
  writer.u16(base.harmonicFold);
  writer.u8(base.harmonicDriveEnabled);
  writer.u8(base.harmonicFoldEnabled);
  writer.u8(base.harmonicDissonanceCents);
  writer.u16(base.harmonicPitchDriftCents);
  writer.u16(base.harmonicFilterDriftCents);
  writer.u16(base.textureWidth);
  for (const value of base.percussionInharmonicity) {
    writer.u8(value);
  }
  writer.u16(base.delayHarmonicSend);
  writer.u16(base.delayTextureSend);
  writer.u16(base.delayPercussionSend);
  writer.u16(base.reverbHarmonicSend);
  writer.u16(base.reverbTextureSend);
  writer.u16(base.reverbPercussionSend);
  writer.u16(base.delayModDepthMs);
  writer.u16(base.reverbModDepthMs);
}

export function readSceneSections(bytes, payloadLength) {
  const scene = {
    format: "DRIFT-scene",
    schema: SCENE_SCHEMA_MAJOR,
    schemaMinor: SCENE_SCHEMA_MINOR,
  };
  const reader = new SceneReader(bytes, SCENE_HEADER_SIZE, payloadLength);
  const seen = new Set();
  while (reader.remaining() > 0) {
    if (reader.remaining() < 4) {
      throw new Error("scene section header is truncated");
    }
    const id = reader.u16();
    const length = reader.u16();
    if (length > reader.remaining()) {
      throw new Error(`scene section ${id} is truncated`);
    }
    const sub = new SceneReader(bytes, reader.position, length);
    reader.skip(length);
    seen.add(id);
    switch (id) {
      case SCENE_SECTION.TRANSPORT: {
        const bpm = sub.u16();
        const metronomeLevel = sub.u16();
        const flags = sub.u8();
        scene.transport = {
          bpm,
          metronomeLevel,
          running: (flags & 0x01) !== 0,
          toneEnabled: (flags & 0x02) !== 0,
        };
        break;
      }
      case SCENE_SECTION.HARMONIC_FIELD:
        scene.harmonicField = {
          root: sub.u8(),
          scale: sub.u8(),
          rangeLow: sub.u8(),
          rangeHigh: sub.u8(),
          userDegrees: sub.u16(),
          quantize: sub.bool(),
        };
        break;
      case SCENE_SECTION.HARMONIC_VOICES: {
        const mode = sub.u8();
        const glideMs = sub.u16();
        const voices = [];
        for (let i = 0; i < HARMONIC_CAPACITY; i += 1) {
          voices.push(readHarmonicParams(sub));
        }
        scene.harmonic = { mode, glideMs, voices };
        break;
      }
      case SCENE_SECTION.PATTERNS: {
        const active = sub.u8();
        const mode = sub.u8();
        const probability = sub.u8();
        const seed = sub.u32();
        const banks = [];
        for (let i = 0; i < VARIATION_COUNT; i += 1) {
          banks.push(readScenePatternBank(sub));
        }
        scene.variations = { active, mode, probability, seed, banks };
        break;
      }
      case SCENE_SECTION.TEXTURE:
        scene.texture = {
          level: sub.u16(),
          width: sub.u16(),
          fxSend: sub.u16(),
          color: sub.u8(),
          filterMode: sub.u8(),
          filterRouting: sub.u8(),
          cutoffHz: sub.u32(),
          resonance: sub.i32(),
          decorrelation: sub.i32(),
          dustDensity: sub.i32(),
          dustLevel: sub.i32(),
          amDepth: sub.i32(),
          amRateMillihz: sub.u32(),
          burstMs: sub.u32(),
        };
        break;
      case SCENE_SECTION.PERCUSSION: {
        const voices = [];
        for (let i = 0; i < PERCUSSION_VOICE_COUNT; i += 1) {
          voices.push(readPercussionParams(sub));
        }
        scene.percussion = voices;
        break;
      }
      case SCENE_SECTION.DELAY:
        scene.delay = {
          harmonicSend: sub.u16(),
          textureSend: sub.u16(),
          percussionSend: sub.u16(),
          timeMs: sub.u16(),
          taps: sub.u8(),
          mode: sub.u8(),
          feedback: sub.u16(),
          damping: sub.u16(),
          wet: sub.u16(),
          modDepthMs: sub.u16(),
          modRateMillihz: sub.u16(),
        };
        break;
      case SCENE_SECTION.REVERB:
        scene.reverb = {
          harmonicSend: sub.u16(),
          textureSend: sub.u16(),
          percussionSend: sub.u16(),
          size: sub.u16(),
          damping: sub.u16(),
          modDepthMs: sub.u16(),
          modRateMillihz: sub.u16(),
          wet: sub.u16(),
        };
        break;
      case SCENE_SECTION.MASTER:
        scene.master = { volume: sub.u16() };
        break;
      case SCENE_SECTION.MODULATION:
        scene.modulation = readSceneModulation(sub);
        break;
      case SCENE_SECTION.MODULATION_BASE:
        scene.modulationBase = readModulationBase(sub);
        break;
      case SCENE_SECTION.MACROS:
        scene.macros = [];
        for (let i = 0; i < MACRO_COUNT; i += 1) {
          scene.macros.push(sub.u8());
        }
        break;
      case SCENE_SECTION.PERFORMANCE_BASE:
        scene.performanceBase = readPerformanceBase(sub);
        break;
      case SCENE_SECTION.QUALITY:
        scene.quality = { profile: sub.u8(), voiceLimit: sub.u8() };
        break;
      case SCENE_SECTION.SEED_POLICY: {
        const policy = sub.u8();
        const lockMask = sub.u16();
        const seedPolicy = {
          policy,
          lockMask,
          seed: GENERATIVE_DEFAULTS.seed,
          generation: GENERATIVE_DEFAULTS.generation,
          phraseBars: GENERATIVE_DEFAULTS.phraseBars,
          density: GENERATIVE_DEFAULTS.density,
          maxChange: GENERATIVE_DEFAULTS.maxChange,
          fill: GENERATIVE_DEFAULTS.fill,
          noteLow: GENERATIVE_DEFAULTS.noteLow,
          noteHigh: GENERATIVE_DEFAULTS.noteHigh,
          degrees: GENERATIVE_DEFAULTS.degrees,
        };
        if (sub.remaining() >= 16) {
          seedPolicy.seed = sub.u32();
          seedPolicy.generation = sub.u32();
          seedPolicy.phraseBars = sub.u8();
          seedPolicy.density = sub.u8();
          seedPolicy.maxChange = sub.u8();
          seedPolicy.fill = sub.u8();
          seedPolicy.noteLow = sub.u8();
          seedPolicy.noteHigh = sub.u8();
          seedPolicy.degrees = sub.u16();
        }
        scene.seedPolicy = seedPolicy;
        break;
      }
      default:
        break;
    }
  }
  if (seen.size !== SCENE_SECTION_COUNT) {
    throw new Error(`scene is missing ${SCENE_SECTION_COUNT - seen.size} section(s)`);
  }
  return scene;
}

export function decodeSceneBinary(input) {
  const bytes = input instanceof Uint8Array ? input : Uint8Array.from(input);
  if (bytes.length < SCENE_HEADER_SIZE) {
    throw new Error("scene file is shorter than its header");
  }
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  if (view.getUint32(0, true) !== SCENE_MAGIC) {
    throw new Error("not a DRIFT scene file (magic mismatch)");
  }
  const schema = view.getUint16(4, true);
  if ((schema >> 8) !== SCENE_SCHEMA_MAJOR) {
    throw new Error(
      `unsupported scene schema ${schema >> 8}.${schema & 0xff}; ` +
      `this UI supports ${SCENE_SCHEMA_MAJOR}.x`);
  }
  if (view.getUint16(6, true) !== SCENE_HEADER_SIZE) {
    throw new Error("scene header size is not supported");
  }
  const payloadLength = view.getUint32(8, true);
  if (payloadLength > SCENE_MAX_BYTES - SCENE_HEADER_SIZE ||
      payloadLength > bytes.length - SCENE_HEADER_SIZE) {
    throw new Error("scene payload length is out of range");
  }
  if (crc32(bytes.subarray(SCENE_HEADER_SIZE,
    SCENE_HEADER_SIZE + payloadLength)) !== view.getUint32(12, true)) {
    throw new Error("scene checksum does not match");
  }
  const scene = readSceneSections(bytes, payloadLength);
  scene.schemaMinor = schema & 0xff;
  const error = validateSceneJson(scene);
  if (error) {
    throw new Error(error);
  }
  return scene;
}

export function encodeSceneJson(scene) {
  const error = validateSceneJson(scene);
  if (error) {
    throw new Error(error);
  }
  const writer = new SceneWriter();
  writer.u32(SCENE_MAGIC);
  writer.u16((SCENE_SCHEMA_MAJOR << 8) |
    (scene.schemaMinor ?? SCENE_SCHEMA_MINOR));
  writer.u16(SCENE_HEADER_SIZE);
  writer.u32(0);
  writer.u32(0);

  let section = writer.beginSection(SCENE_SECTION.TRANSPORT);
  writer.u16(scene.transport.bpm);
  writer.u16(scene.transport.metronomeLevel);
  writer.u8((scene.transport.running ? 0x01 : 0) |
    (scene.transport.toneEnabled ? 0x02 : 0));
  writer.endSection(section);

  section = writer.beginSection(SCENE_SECTION.HARMONIC_FIELD);
  writer.u8(scene.harmonicField.root);
  writer.u8(scene.harmonicField.scale);
  writer.u8(scene.harmonicField.rangeLow);
  writer.u8(scene.harmonicField.rangeHigh);
  writer.u16(scene.harmonicField.userDegrees);
  writer.bool(scene.harmonicField.quantize);
  writer.endSection(section);

  section = writer.beginSection(SCENE_SECTION.HARMONIC_VOICES);
  writer.u8(scene.harmonic.mode);
  writer.u16(scene.harmonic.glideMs);
  for (const voice of scene.harmonic.voices) {
    writeHarmonicParams(writer, voice);
  }
  writer.endSection(section);

  section = writer.beginSection(SCENE_SECTION.PATTERNS);
  writer.u8(scene.variations.active);
  writer.u8(scene.variations.mode);
  writer.u8(scene.variations.probability);
  writer.u32(scene.variations.seed);
  for (const bank of scene.variations.banks) {
    writeScenePatternBank(writer, bank);
  }
  writer.endSection(section);

  section = writer.beginSection(SCENE_SECTION.TEXTURE);
  writer.u16(scene.texture.level);
  writer.u16(scene.texture.width);
  writer.u16(scene.texture.fxSend);
  writer.u8(scene.texture.color);
  writer.u8(scene.texture.filterMode);
  writer.u8(scene.texture.filterRouting);
  writer.u32(scene.texture.cutoffHz);
  writer.i32(scene.texture.resonance);
  writer.i32(scene.texture.decorrelation);
  writer.i32(scene.texture.dustDensity);
  writer.i32(scene.texture.dustLevel);
  writer.i32(scene.texture.amDepth);
  writer.u32(scene.texture.amRateMillihz);
  writer.u32(scene.texture.burstMs);
  writer.endSection(section);

  section = writer.beginSection(SCENE_SECTION.PERCUSSION);
  for (const voice of scene.percussion) {
    writePercussionParams(writer, voice);
  }
  writer.endSection(section);

  section = writer.beginSection(SCENE_SECTION.DELAY);
  writer.u16(scene.delay.harmonicSend);
  writer.u16(scene.delay.textureSend);
  writer.u16(scene.delay.percussionSend);
  writer.u16(scene.delay.timeMs);
  writer.u8(scene.delay.taps);
  writer.u8(scene.delay.mode);
  writer.u16(scene.delay.feedback);
  writer.u16(scene.delay.damping);
  writer.u16(scene.delay.wet);
  writer.u16(scene.delay.modDepthMs);
  writer.u16(scene.delay.modRateMillihz);
  writer.endSection(section);

  section = writer.beginSection(SCENE_SECTION.REVERB);
  writer.u16(scene.reverb.harmonicSend);
  writer.u16(scene.reverb.textureSend);
  writer.u16(scene.reverb.percussionSend);
  writer.u16(scene.reverb.size);
  writer.u16(scene.reverb.damping);
  writer.u16(scene.reverb.modDepthMs);
  writer.u16(scene.reverb.modRateMillihz);
  writer.u16(scene.reverb.wet);
  writer.endSection(section);

  section = writer.beginSection(SCENE_SECTION.MASTER);
  writer.u16(scene.master.volume);
  writer.endSection(section);

  section = writer.beginSection(SCENE_SECTION.MODULATION);
  writeSceneModulation(writer, scene.modulation);
  writer.endSection(section);

  section = writer.beginSection(SCENE_SECTION.MODULATION_BASE);
  writeModulationBase(writer, scene.modulationBase);
  writer.endSection(section);

  section = writer.beginSection(SCENE_SECTION.MACROS);
  for (const macro of scene.macros) {
    writer.u8(macro);
  }
  writer.endSection(section);

  section = writer.beginSection(SCENE_SECTION.PERFORMANCE_BASE);
  writePerformanceBase(writer, scene.performanceBase);
  writer.endSection(section);

  section = writer.beginSection(SCENE_SECTION.QUALITY);
  writer.u8(scene.quality.profile);
  writer.u8(scene.quality.voiceLimit);
  writer.endSection(section);

  section = writer.beginSection(SCENE_SECTION.SEED_POLICY);
  writer.u8(scene.seedPolicy.policy);
  writer.u16(scene.seedPolicy.lockMask);
  if ((scene.schemaMinor ?? SCENE_SCHEMA_MINOR) >= 1) {
    writer.u32(scene.seedPolicy.seed ?? GENERATIVE_DEFAULTS.seed);
    writer.u32(scene.seedPolicy.generation ??
      GENERATIVE_DEFAULTS.generation);
    writer.u8(scene.seedPolicy.phraseBars ??
      GENERATIVE_DEFAULTS.phraseBars);
    writer.u8(scene.seedPolicy.density ?? GENERATIVE_DEFAULTS.density);
    writer.u8(scene.seedPolicy.maxChange ??
      GENERATIVE_DEFAULTS.maxChange);
    writer.u8(scene.seedPolicy.fill ?? GENERATIVE_DEFAULTS.fill);
    writer.u8(scene.seedPolicy.noteLow ?? GENERATIVE_DEFAULTS.noteLow);
    writer.u8(scene.seedPolicy.noteHigh ?? GENERATIVE_DEFAULTS.noteHigh);
    writer.u16(scene.seedPolicy.degrees ?? GENERATIVE_DEFAULTS.degrees);
  }
  writer.endSection(section);

  const payloadLength = writer.position - SCENE_HEADER_SIZE;
  if (payloadLength > SCENE_MAX_BYTES - SCENE_HEADER_SIZE) {
    throw new Error("scene does not fit the firmware buffer");
  }
  const bytes = writer.bytesView();
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  view.setUint32(8, payloadLength, true);
  view.setUint32(12, crc32(bytes.subarray(SCENE_HEADER_SIZE)), true);
  return bytes;
}

export function sceneValidateError(errors, path, condition) {
  if (!condition && !errors.length) {
    errors.push(path);
  }
}

export function isInteger(value) {
  return Number.isInteger(value);
}

export function validateSceneJson(scene) {
  const errors = [];
  const check = (path, condition) => sceneValidateError(errors, path,
    condition);
  const range = (path, value, min, max) =>
    check(path, isInteger(value) && value >= min && value <= max);
  if (!scene || typeof scene !== "object") {
    return "scene JSON must be an object";
  }
  if (scene.format !== "DRIFT-scene") {
    return "not a DRIFT scene (format must be \"DRIFT-scene\")";
  }
  if (scene.schema !== SCENE_SCHEMA_MAJOR) {
    return `unsupported scene schema ${scene.schema}; this UI supports ` +
      `${SCENE_SCHEMA_MAJOR} (minor ${SCENE_SCHEMA_MINOR})`;
  }
  const section = (name) => {
    const value = scene[name];
    if (!value || typeof value !== "object") {
      errors.push(name);
      return {};
    }
    return value;
  };
  const transport = section("transport");
  range("transport.bpm", transport.bpm, 30, 300);
  range("transport.metronomeLevel", transport.metronomeLevel, 0, 32767);
  check("transport.running", typeof transport.running === "boolean");
  check("transport.toneEnabled", typeof transport.toneEnabled === "boolean");

  const field = section("harmonicField");
  range("harmonicField.root", field.root, 0, 11);
  range("harmonicField.scale", field.scale, 0, 8);
  range("harmonicField.rangeLow", field.rangeLow, 0, 116);
  range("harmonicField.rangeHigh", field.rangeHigh, 0, 127);
  if (isInteger(field.rangeLow) && isInteger(field.rangeHigh)) {
    check("harmonicField.rangeHigh",
      field.rangeHigh >= field.rangeLow + 12);
  }
  range("harmonicField.userDegrees", field.userDegrees, 1, 4095);
  check("harmonicField.quantize", typeof field.quantize === "boolean");

  const harmonic = section("harmonic");
  range("harmonic.mode", harmonic.mode, 0, 2);
  range("harmonic.glideMs", harmonic.glideMs, 0, 5000);
  if (!Array.isArray(harmonic.voices) ||
      harmonic.voices.length !== HARMONIC_CAPACITY) {
    errors.push(`harmonic.voices (${HARMONIC_CAPACITY} entries)`);
  } else {
    harmonic.voices.forEach((voice, index) => {
      const prefix = `harmonic.voices[${index}]`;
      range(`${prefix}.pwmWidth`, voice.pwmWidth, 0, 32767);
      range(`${prefix}.level`, voice.level, 0, 32767);
      range(`${prefix}.pan`, voice.pan, -32768, 32767);
      range(`${prefix}.attackMs`, voice.attackMs, 1, 20000);
      range(`${prefix}.releaseMs`, voice.releaseMs, 1, 20000);
      range(`${prefix}.osc1Level`, voice.osc1Level, 0, 32767);
      range(`${prefix}.osc2Level`, voice.osc2Level, 0, 32767);
      range(`${prefix}.osc2Coarse`, voice.osc2Coarse, -24, 24);
      range(`${prefix}.osc2FineCents`, voice.osc2FineCents, -100, 100);
      range(`${prefix}.osc2Ratio`, voice.osc2Ratio, 0, 8);
      range(`${prefix}.dissonanceCents`, voice.dissonanceCents, 0, 100);
      range(`${prefix}.osc1Wave`, voice.osc1Wave, 0, 3);
      range(`${prefix}.osc2Wave`, voice.osc2Wave, 0, 3);
      range(`${prefix}.pitchBendRange`, voice.pitchBendRange, 0, 24);
      range(`${prefix}.filterCutoffHz`, voice.filterCutoffHz, 20, 18000);
      range(`${prefix}.filterResonance`, voice.filterResonance, 0, 32767);
      range(`${prefix}.filterMode`, voice.filterMode, 0, 2);
      range(`${prefix}.filterEnvAmount`, voice.filterEnvAmount,
        -32768, 32767);
      range(`${prefix}.filterAttackMs`, voice.filterAttackMs, 1, 20000);
      range(`${prefix}.filterDecayMs`, voice.filterDecayMs, 1, 20000);
      range(`${prefix}.filterSustain`, voice.filterSustain, 0, 32767);
      range(`${prefix}.filterReleaseMs`, voice.filterReleaseMs, 1, 20000);
      range(`${prefix}.driveAmount`, voice.driveAmount, 0, 32767);
      range(`${prefix}.driveEnabled`, voice.driveEnabled, 0, 1);
      range(`${prefix}.foldAmount`, voice.foldAmount, 0, 32767);
      range(`${prefix}.foldEnabled`, voice.foldEnabled, 0, 1);
      range(`${prefix}.syncEnabled`, voice.syncEnabled, 0, 1);
      range(`${prefix}.pitchDriftCents`, voice.pitchDriftCents, 0, 100);
      range(`${prefix}.filterDriftCents`, voice.filterDriftCents, 0, 4800);
      range(`${prefix}.driftRateMillihz`, voice.driftRateMillihz, 10, 2000);
    });
  }

  const variations = section("variations");
  range("variations.active", variations.active, 0, VARIATION_COUNT - 1);
  range("variations.mode", variations.mode, 0, 1);
  range("variations.probability", variations.probability, 0, 100);
  range("variations.seed", variations.seed, 0, 0xffffffff);
  if (!Array.isArray(variations.banks) ||
      variations.banks.length !== VARIATION_COUNT) {
    errors.push(`variations.banks (${VARIATION_COUNT} entries)`);
  } else {
    variations.banks.forEach((bank, bankIndex) => {
      validateBank(errors, bank, bankIndex);
    });
  }

  const texture = section("texture");
  range("texture.level", texture.level, 0, 32767);
  range("texture.width", texture.width, 0, 32767);
  range("texture.fxSend", texture.fxSend, 0, 32767);
  range("texture.color", texture.color, 0, 2);
  range("texture.filterMode", texture.filterMode, 0, 2);
  range("texture.filterRouting", texture.filterRouting, 0, 1);
  range("texture.cutoffHz", texture.cutoffHz, 20, 18000);
  range("texture.resonance", texture.resonance, 0, 32767);
  range("texture.decorrelation", texture.decorrelation, 0, 32767);
  range("texture.dustDensity", texture.dustDensity, 0, 32767);
  range("texture.dustLevel", texture.dustLevel, 0, 32767);
  range("texture.amDepth", texture.amDepth, 0, 32767);
  range("texture.amRateMillihz", texture.amRateMillihz, 10, 5000);
  range("texture.burstMs", texture.burstMs, 10, 2000);

  if (!Array.isArray(scene.percussion) ||
      scene.percussion.length !== PERCUSSION_VOICE_COUNT) {
    errors.push(`percussion (${PERCUSSION_VOICE_COUNT} entries)`);
  } else {
    scene.percussion.forEach((voice, index) => {
      const prefix = `percussion[${index}]`;
      range(`${prefix}.tuneHz`, voice.tuneHz, 20, 12000);
      range(`${prefix}.decayMs`, voice.decayMs, 20, 3000);
      range(`${prefix}.tone`, voice.tone, 0, 127);
      range(`${prefix}.dirt`, voice.dirt, 0, 127);
      range(`${prefix}.level`, voice.level, 0, 32767);
      range(`${prefix}.pan`, voice.pan, -32768, 32767);
      range(`${prefix}.fxSend`, voice.fxSend, 0, 32767);
      range(`${prefix}.model`, voice.model, 0, 3);
      range(`${prefix}.note`, voice.note, 0, 127);
      range(`${prefix}.chokeGroup`, voice.chokeGroup, 0, 2);
      range(`${prefix}.inharmonicity`, voice.inharmonicity, 0, 127);
    });
  }

  const delay = section("delay");
  range("delay.harmonicSend", delay.harmonicSend, 0, 32767);
  range("delay.textureSend", delay.textureSend, 0, 32767);
  range("delay.percussionSend", delay.percussionSend, 0, 32767);
  range("delay.timeMs", delay.timeMs, 1, 279);
  range("delay.taps", delay.taps, 1, 4);
  range("delay.mode", delay.mode, 0, 1);
  range("delay.feedback", delay.feedback, 0, 30000);
  range("delay.damping", delay.damping, 0, 32767);
  range("delay.wet", delay.wet, 0, 32767);
  range("delay.modDepthMs", delay.modDepthMs, 0, 20);
  range("delay.modRateMillihz", delay.modRateMillihz, 0, 5000);

  const reverb = section("reverb");
  range("reverb.harmonicSend", reverb.harmonicSend, 0, 32767);
  range("reverb.textureSend", reverb.textureSend, 0, 32767);
  range("reverb.percussionSend", reverb.percussionSend, 0, 32767);
  range("reverb.size", reverb.size, 0, 100);
  range("reverb.damping", reverb.damping, 0, 32767);
  range("reverb.modDepthMs", reverb.modDepthMs, 0, 10);
  range("reverb.modRateMillihz", reverb.modRateMillihz, 0, 1000);
  range("reverb.wet", reverb.wet, 0, 32767);

  range("master.volume", section("master").volume, 0, 32767);

  const modulation = section("modulation");
  const checkList = (name, list, count) => {
    if (!Array.isArray(list) || list.length !== count) {
      errors.push(`${name} (${count} entries)`);
      return false;
    }
    return true;
  };
  if (checkList("modulation.lfo", modulation.lfo, 4)) {
    modulation.lfo.forEach((lfo, index) => {
      range(`modulation.lfo[${index}].rateMillihz`, lfo.rateMillihz, 1, 40000);
      range(`modulation.lfo[${index}].phaseDegrees`, lfo.phaseDegrees, 0, 359);
      range(`modulation.lfo[${index}].shape`, lfo.shape, 0, 4);
    });
  }
  if (checkList("modulation.walk", modulation.walk, 2)) {
    modulation.walk.forEach((walk, index) => {
      range(`modulation.walk[${index}].rateMillihz`, walk.rateMillihz, 1, 10000);
      range(`modulation.walk[${index}].seed`, walk.seed, 0, 0xffffffff);
    });
  }
  if (checkList("modulation.sampleHold", modulation.sampleHold, 2)) {
    modulation.sampleHold.forEach((hold, index) => {
      range(`modulation.sampleHold[${index}].seed`, hold.seed, 0, 0xffffffff);
    });
  }
  if (checkList("modulation.cc", modulation.cc, 4)) {
    modulation.cc.forEach((cc, index) => {
      range(`modulation.cc[${index}].controller`, cc.controller, 0, 127);
    });
  }
  if (checkList("modulation.slots", modulation.slots, 8)) {
    modulation.slots.forEach((slot, index) => {
      const prefix = `modulation.slots[${index}]`;
      check(`${prefix}.source`, isInteger(slot.source) &&
        ((slot.source >= 0 && slot.source < 20) || slot.source === 255));
      check(`${prefix}.destination`, isInteger(slot.destination) &&
        ((slot.destination >= 0 && slot.destination < 14) ||
          slot.destination === 255));
      range(`${prefix}.amount`, slot.amount, -32767, 32767);
      range(`${prefix}.bipolar`, slot.bipolar, 0, 1);
    });
  }

  const base = section("modulationBase");
  range("modulationBase.harmonicCutoffHz", base.harmonicCutoffHz, 20, 18000);
  range("modulationBase.textureCutoffHz", base.textureCutoffHz, 20, 18000);
  range("modulationBase.textureResonance", base.textureResonance, 0, 32767);
  range("modulationBase.delayTimeMs", base.delayTimeMs, 1, 279);
  range("modulationBase.delayFeedback", base.delayFeedback, 0, 30000);
  range("modulationBase.delayWet", base.delayWet, 0, 32767);
  range("modulationBase.reverbSize", base.reverbSize, 0, 100);
  range("modulationBase.reverbDamping", base.reverbDamping, 0, 32767);
  range("modulationBase.reverbWet", base.reverbWet, 0, 32767);
  range("modulationBase.masterVolume", base.masterVolume, 0, 32767);
  checkList("modulationBase.percussionTuneHz", base.percussionTuneHz, 4);
  checkList("modulationBase.percussionDecayMs", base.percussionDecayMs, 4);
  checkList("modulationBase.percussionDirt", base.percussionDirt, 4);
  if (Array.isArray(base.percussionTuneHz)) {
    base.percussionTuneHz.forEach((value, index) => {
      range(`modulationBase.percussionTuneHz[${index}]`, value, 20, 12000);
    });
  }
  if (Array.isArray(base.percussionDecayMs)) {
    base.percussionDecayMs.forEach((value, index) => {
      range(`modulationBase.percussionDecayMs[${index}]`, value, 20, 3000);
    });
  }
  if (Array.isArray(base.percussionDirt)) {
    base.percussionDirt.forEach((value, index) => {
      range(`modulationBase.percussionDirt[${index}]`, value, 0, 127);
    });
  }

  if (!Array.isArray(scene.macros) || scene.macros.length !== MACRO_COUNT) {
    errors.push(`macros (${MACRO_COUNT} entries)`);
  } else {
    scene.macros.forEach((value, index) => {
      range(`macros[${index}]`, value, 0, 127);
    });
  }

  const performance = section("performanceBase");
  range("performanceBase.harmonicResonance",
    performance.harmonicResonance, 0, 32767);
  range("performanceBase.harmonicDrive", performance.harmonicDrive, 0, 32767);
  range("performanceBase.harmonicFold", performance.harmonicFold, 0, 32767);
  range("performanceBase.harmonicDriveEnabled",
    performance.harmonicDriveEnabled, 0, 1);
  range("performanceBase.harmonicFoldEnabled",
    performance.harmonicFoldEnabled, 0, 1);
  range("performanceBase.harmonicDissonanceCents",
    performance.harmonicDissonanceCents, 0, 100);
  range("performanceBase.harmonicPitchDriftCents",
    performance.harmonicPitchDriftCents, 0, 100);
  range("performanceBase.harmonicFilterDriftCents",
    performance.harmonicFilterDriftCents, 0, 4800);
  range("performanceBase.textureWidth", performance.textureWidth, 0, 32767);
  checkList("performanceBase.percussionInharmonicity",
    performance.percussionInharmonicity, 4);
  if (Array.isArray(performance.percussionInharmonicity)) {
    performance.percussionInharmonicity.forEach((value, index) => {
      range(`performanceBase.percussionInharmonicity[${index}]`,
        value, 0, 127);
    });
  }
  for (const name of [
    "delayHarmonicSend", "delayTextureSend", "delayPercussionSend",
    "reverbHarmonicSend", "reverbTextureSend", "reverbPercussionSend",
  ]) {
    range(`performanceBase.${name}`, performance[name], 0, 32767);
  }
  range("performanceBase.delayModDepthMs",
    performance.delayModDepthMs, 0, 20);
  range("performanceBase.reverbModDepthMs",
    performance.reverbModDepthMs, 0, 10);

  const quality = section("quality");
  range("quality.profile", quality.profile, 0, 1);
  range("quality.voiceLimit", quality.voiceLimit, 2,
    quality.profile === 1 ? 3 : 2);

  const seed = section("seedPolicy");
  const seedDefaults = GENERATIVE_DEFAULTS;
  range("seedPolicy.policy", seed.policy, 0, 1);
  range("seedPolicy.lockMask", seed.lockMask, 0, 65535);
  range("seedPolicy.seed", seed.seed ?? seedDefaults.seed, 0,
    0xffffffff);
  range("seedPolicy.generation", seed.generation ??
    seedDefaults.generation, 0, 0xffffffff);
  range("seedPolicy.phraseBars", seed.phraseBars ??
    seedDefaults.phraseBars, 1, 16);
  range("seedPolicy.density", seed.density ?? seedDefaults.density, 0, 100);
  range("seedPolicy.maxChange", seed.maxChange ??
    seedDefaults.maxChange, 1, 8);
  range("seedPolicy.fill", seed.fill ?? seedDefaults.fill, 0, 100);
  range("seedPolicy.noteLow", seed.noteLow ?? seedDefaults.noteLow, 0, 127);
  range("seedPolicy.noteHigh", seed.noteHigh ??
    seedDefaults.noteHigh, 0, 127);
  check("seedPolicy.noteLow <= seedPolicy.noteHigh",
    (seed.noteLow ?? seedDefaults.noteLow) <=
    (seed.noteHigh ?? seedDefaults.noteHigh));
  const degrees = seed.degrees ?? seedDefaults.degrees;
  range("seedPolicy.degrees", degrees, 1, 0x0fff);

  return errors.length ? `invalid scene value: ${errors[0]}` : null;
}

export function validatePattern(errors, pattern, path) {
  const range = (name, value, min, max) => {
    if (!isInteger(value) || value < min || value > max) {
      errors.push(`${path}.${name}`);
    }
  };
  range("length", pattern.length, 1, 64);
  range("division", pattern.division, 0, 7);
  range("direction", pattern.direction, 0, 2);
  range("probability", pattern.probability, 0, 100);
  range("velocityVariation", pattern.velocityVariation, 0, 127);
  range("ratchet", pattern.ratchet, 1, 8);
  range("swing", pattern.swing, 0, 100);
  range("microtiming", pattern.microtiming, -1000, 1000);
  range("seed", pattern.seed, 0, 0xffffffff);
  if (!Array.isArray(pattern.steps) || pattern.steps.length !== 64) {
    errors.push(`${path}.steps (64 entries)`);
    return;
  }
  pattern.steps.forEach((step, index) => {
    if (!Array.isArray(step.notes) || step.notes.length !== 4) {
      errors.push(`${path}.steps[${index}].notes (4 entries)`);
      return;
    }
    if (!isInteger(step.velocity) || step.velocity < 1 || step.velocity > 127) {
      errors.push(`${path}.steps[${index}].velocity`);
    }
    if (step.flags !== 0) {
      errors.push(`${path}.steps[${index}].flags`);
    }
    const notes = step.notes;
    notes.forEach((note, noteIndex) => {
      if (!isInteger(note) || (note > 127 && note !== 255)) {
        errors.push(`${path}.steps[${index}].notes[${noteIndex}]`);
      }
    });
    for (let i = 0; i < notes.length; i += 1) {
      for (let j = 0; j < i; j += 1) {
        if (notes[i] !== 255 && notes[i] === notes[j]) {
          errors.push(`${path}.steps[${index}].notes[${i}] duplicate`);
        }
      }
    }
  });
}

export const CoreStepFlags = Object.freeze({ texture: 0x1f, percussion: 0x03 });

export function validateBank(errors, bank, index) {
  const path = `variations.banks[${index}]`;
  const checkSteps = (steps, count, mask, name, fields) => {
    if (!Array.isArray(steps) || steps.length !== count) {
      errors.push(`${path}.${name} (${count} steps)`);
      return;
    }
    steps.forEach((step, stepIndex) => {
      if (!isInteger(step.flags) || (step.flags & ~mask) !== 0) {
        errors.push(`${path}.${name}[${stepIndex}].flags`);
      }
      if (!isInteger(step.velocity) || step.velocity < 1 ||
          step.velocity > 127) {
        errors.push(`${path}.${name}[${stepIndex}].velocity`);
      }
      for (const field of fields) {
        if (!isInteger(step[field]) || step[field] < 0 ||
            step[field] > 127) {
          errors.push(`${path}.${name}[${stepIndex}].${field}`);
        }
      }
    });
  };
  if (!bank || typeof bank !== "object") {
    errors.push(path);
    return;
  }
  if (!Array.isArray(bank.harmonic) || bank.harmonic.length !== LANE_COUNT) {
    errors.push(`${path}.harmonic (${LANE_COUNT} lanes)`);
  } else {
    bank.harmonic.forEach((pattern, lane) => {
      validatePattern(errors, pattern, `${path}.harmonic[${lane}]`);
    });
  }
  if (!Array.isArray(bank.texture) ||
      bank.texture.length !== TEXTURE_LANE_COUNT) {
    errors.push(`${path}.texture (${TEXTURE_LANE_COUNT} lanes)`);
  } else {
    bank.texture.forEach((pattern, lane) => {
      checkSteps(pattern && pattern.steps, 64, CoreStepFlags.texture,
        `texture[${lane}]`, ["cutoff", "resonance", "burst", "hold"]);
    });
  }
  if (!Array.isArray(bank.percussion) ||
      bank.percussion.length !== PERCUSSION_LANE_COUNT) {
    errors.push(`${path}.percussion (${PERCUSSION_LANE_COUNT} lanes)`);
  } else {
    bank.percussion.forEach((pattern, lane) => {
      checkSteps(pattern && pattern.steps, 64, CoreStepFlags.percussion,
        `percussion[${lane}]`, ["tune", "decay", "tone", "dirt"]);
    });
  }
}
