// State payload layout, State assembly from STATE_CHUNK frames and the
// chunked-snapshot assembler. No DOM.
import { OP, decodeFrame } from "./protocol.js";
import {
  CONTROL_STATE_BASE,
  DELAY_MODE,
  DELAY_STATE_BASE,
  GENERATIVE_STATE_BASE,
  LANE_COUNT,
  LANE_STATE_BASE,
  LANE_STATE_BYTES,
  MACRO_COUNT,
  MACRO_NEUTRAL,
  MACRO_STATE_BASE,
  MASTER_STATE_BASE,
  MOD_CC_STATE_BASE,
  MOD_DEST,
  MOD_DEST_STATE_BASE,
  MOD_LFO_STATE_BASE,
  MOD_LFO_STATE_STRIDE,
  MOD_SH_STATE_BASE,
  MOD_SH_STATE_STRIDE,
  MOD_SLOT_STATE_BASE,
  MOD_SLOT_STATE_STRIDE,
  MOD_SOURCE,
  MOD_SOURCE_STATE_BASE,
  MOD_WALK_STATE_BASE,
  MOD_WALK_STATE_STRIDE,
  PERCUSSION_DEFAULTS,
  PERCUSSION_LANE_COUNT,
  PERCUSSION_VOICE_COUNT,
  QUALITY_PROFILE,
  QUALITY_STATE_BASE,
  REVERB_STATE_BASE,
  TEXTURE_LANE_COUNT,
  VARIATION_MODE,
  VARIATION_NONE,
  VARIATION_STATE_BASE,
  qualityVoiceLimit,
} from "./parameters.js";

export const STATE_SIZE = 1024;
export const SAMPLE_RATE = 44100;

export function writeU16(view, offset, value) {
  view.setUint16(offset, value, true);
}

export function writeU32(view, offset, value) {
  view.setUint32(offset, value, true);
}

export function writeU64(view, offset, value) {
  view.setBigUint64(offset, BigInt(value), true);
}

export function readU64(view, offset) {
  return Number(view.getBigUint64(offset, true));
}

export function statePayload(state) {
  const buffer = new ArrayBuffer(STATE_SIZE);
  const view = new DataView(buffer);
  writeU16(view, 0, state.schema ?? 1);
  writeU16(view, 2, state.bpm ?? 120);
  writeU16(view, 4, state.level ?? 0);
  view.setUint8(6, state.flags ?? 0);
  view.setUint8(7, 0);
  writeU64(view, 8, state.clock ?? 0);
  writeU64(view, 16, state.beat ?? 0);
  writeU32(view, 24, state.clicks ?? 0);
  writeU32(view, 28, state.blocks ?? 0);
  writeU16(view, 32, state.renderAvg ?? 0);
  writeU16(view, 34, state.renderMax ?? 0);
  writeU16(view, 36, state.cpuPermille ?? 0);
  writeU16(view, 38, state.deadline ?? 0);
  writeU16(view, 40, state.underruns ?? 0);
  writeU16(view, 42, state.queueOverflows ?? 0);
  writeU16(view, 44, state.dropped ?? 0);
  writeU16(view, 46, state.coalesced ?? 0);
  writeU16(view, 48, state.pending ?? 0);
  writeU16(view, 50, state.stackAudio ?? 0);
  writeU16(view, 52, state.stackSerial ?? 0);
  writeU16(view, 54, state.stackDiag ?? 0);
  writeU16(view, 56, state.stackLink ?? 0);
  writeU32(view, 58, state.heapFree ?? 0);
  writeU32(view, 62, state.heapMin ?? 0);
  writeU32(view, 66, state.heapLargest ?? 0);
  writeU32(view, 70, state.dmaSent ?? 0);
  view.setUint8(74, state.harmonicNote ?? 255);
  view.setUint8(75, state.harmonicVelocity ?? 0);
  view.setUint8(76, state.harmonicFlags ?? 0);
  view.setUint8(77, state.osc1Wave ?? 0);
  writeU16(view, 78, state.harmonicLevel ?? 26214);
  view.setInt16(80, state.harmonicPan ?? 0, true);
  writeU16(view, 82, state.attackMs ?? 1200);
  writeU16(view, 84, state.releaseMs ?? 2500);
  writeU16(view, 86, state.osc1Level ?? 22938);
  writeU16(view, 88, state.osc2Level ?? 16384);
  view.setInt8(90, state.osc2Coarse ?? 12);
  view.setInt16(91, state.osc2FineCents ?? 0, true);
  view.setUint8(93, state.osc2Wave ?? 0);
  view.setInt16(94, state.pitchBend ?? 0, true);
  writeU16(view, 96, state.pwmWidth ?? 16384);
  view.setUint8(98, state.filterMode ?? 0);
  view.setUint8(99, state.driveEnabled ?? 0);
  view.setUint8(100, state.foldEnabled ?? 0);
  view.setUint8(101, state.syncEnabled ?? 0);
  writeU16(view, 102, state.filterCutoffHz ?? 10000);
  writeU16(view, 104, state.filterResonance ?? 9000);
  view.setInt16(106, state.filterEnvAmount ?? 0, true);
  writeU16(view, 108, state.filterAttackMs ?? 1200);
  writeU16(view, 110, state.filterDecayMs ?? 1600);
  writeU16(view, 112, state.filterSustain ?? 12000);
  writeU16(view, 114, state.filterReleaseMs ?? 2500);
  writeU16(view, 116, state.driveAmount ?? 0);
  writeU16(view, 118, state.foldAmount ?? 0);
  writeU16(view, 120, state.pitchDriftCents ?? 5);
  writeU16(view, 122, state.filterDriftCents ?? 180);
  writeU16(view, 124, state.driftRateMillihz ?? 80);
  writeU16(view, 126, state.filterEnv ?? 0);
  view.setUint8(128, state.harmonicMode ?? 0);
  view.setUint8(129, state.harmonicActiveVoices ?? 0);
  view.setUint8(130, state.harmonicCapacity ?? 2);
  view.setUint8(131, state.harmonicGateVoices ?? 0);
  writeU16(view, 132, state.harmonicGlideMs ?? 0);
  view.setUint8(134, state.osc2Ratio ?? 0);
  view.setUint8(135, state.harmonicDissonanceCents ?? 0);
  view.setUint8(136, state.harmonicRoot ?? 0);
  view.setUint8(137, state.harmonicScale ?? 0);
  view.setUint8(138, state.harmonicQuantize ?? 0);
  view.setUint8(139, state.harmonicRangeLow ?? 36);
  view.setUint8(140, state.harmonicRangeHigh ?? 96);
  writeU16(view, 141, state.harmonicUserScale ?? 0x0ab5);
  view.setUint8(143, state.laneEnabled ?? 0);
  view.setUint8(144, state.laneLength ?? 16);
  view.setUint8(145, state.laneDivision ?? 5);
  view.setUint8(146, state.laneDirection ?? 0);
  view.setUint8(147, state.laneStep ?? 0);
  view.setUint8(148, state.laneNotes ?? 0);
  writeU16(view, 149, state.laneReserved ?? 0);
  writeU16(view, 168, state.textureLevel ?? 24576);
  writeU16(view, 170, state.textureWidth ?? 16384);
  writeU16(view, 172, state.textureFxSend ?? 0);
  view.setUint8(174, state.textureColor ?? 1);
  view.setUint8(175, state.textureFilterMode ?? 1);
  view.setUint8(176, state.textureFilterRouting ?? 1);
  view.setUint8(177, 0);
  writeU16(view, 178, state.textureCutoffHz ?? 1200);
  view.setInt16(180, state.textureResonance ?? 12000, true);
  view.setInt16(182, state.textureDecorrelation ?? 24576, true);
  view.setInt16(184, state.textureDustDensity ?? 0, true);
  view.setInt16(186, state.textureDustLevel ?? 0, true);
  view.setInt16(188, state.textureAmDepth ?? 0, true);
  writeU16(view, 190, state.textureAmRateMillihz ?? 100);
  view.setUint8(192, state.textureFlags ?? 0);
  for (let lane = 0; lane < TEXTURE_LANE_COUNT; lane += 1) {
    const base = 193 + lane * 6;
    view.setUint8(base, state.textureLaneEnabled?.[lane] ?? 1);
    view.setUint8(base + 1, state.textureLaneLength?.[lane] ?? 16);
    view.setUint8(base + 2, state.textureLaneDivision?.[lane] ?? 5);
    view.setUint8(base + 3, state.textureLaneDirection?.[lane] ?? 0);
    view.setUint8(base + 4, state.textureLaneStep?.[lane] ?? 0);
    view.setUint8(base + 5, state.textureLaneFlags?.[lane] ?? 0);
  }
  for (let voice = 0; voice < PERCUSSION_VOICE_COUNT; voice += 1) {
    const base = 208 + voice * 20;
    const fallback = PERCUSSION_DEFAULTS[voice];
    writeU16(view, base, state.percussionTune?.[voice] ?? fallback.tune);
    writeU16(view, base + 2, state.percussionDecay?.[voice] ??
      fallback.decay);
    view.setUint8(base + 4, state.percussionTone?.[voice] ?? fallback.tone);
    view.setUint8(base + 5, state.percussionDirt?.[voice] ?? fallback.dirt);
    writeU16(view, base + 6, state.percussionLevel?.[voice] ??
      fallback.level);
    view.setInt16(base + 8, state.percussionPan?.[voice] ?? fallback.pan,
      true);
    writeU16(view, base + 10, state.percussionFxSend?.[voice] ?? 0);
    view.setUint8(base + 12, state.percussionFlags?.[voice] ?? 0);
    view.setUint8(base + 13, state.percussionModel?.[voice] ??
      fallback.model);
    view.setUint8(base + 14, state.percussionNote?.[voice] ?? fallback.note);
    view.setUint8(base + 15, state.percussionChokeGroup?.[voice] ??
      fallback.choke);
    view.setUint8(base + 16, state.percussionInharmonicity?.[voice] ??
      fallback.inharmonicity);
  }
  for (let lane = 0; lane < PERCUSSION_LANE_COUNT; lane += 1) {
    const base = 288 + lane * 6;
    view.setUint8(base, state.percussionLaneEnabled?.[lane] ?? 0);
    view.setUint8(base + 1, state.percussionLaneLength?.[lane] ?? 16);
    view.setUint8(base + 2, state.percussionLaneDivision?.[lane] ?? 5);
    view.setUint8(base + 3, state.percussionLaneDirection?.[lane] ?? 0);
    view.setUint8(base + 4, state.percussionLaneStep?.[lane] ?? 0);
    view.setUint8(base + 5, state.percussionLaneFlags?.[lane] ?? 0);
  }
  for (let lane = 0; lane < LANE_COUNT; lane += 1) {
    const base = LANE_STATE_BASE + lane * LANE_STATE_BYTES;
    view.setUint8(base, state.laneProbability?.[lane] ?? 100);
    view.setUint8(base + 1, state.laneVelocityVariation?.[lane] ?? 0);
    view.setUint8(base + 2, state.laneRatchet?.[lane] ?? 1);
    view.setUint8(base + 3, state.laneSwing?.[lane] ?? 0);
    view.setInt16(base + 4, state.laneMicrotiming?.[lane] ?? 0, true);
    view.setUint8(base + 6, state.laneEuclideanEnabled?.[lane] ?? 0);
    view.setUint8(base + 7, state.laneStateEnabled?.[lane] ?? 0);
    view.setUint8(base + 8, state.laneStateLength?.[lane] ?? 16);
    view.setUint8(base + 9, state.laneStateDivision?.[lane] ?? 5);
    view.setUint8(base + 10, state.laneStateDirection?.[lane] ?? 0);
    view.setUint8(base + 11, state.laneStateStep?.[lane] ?? 0);
    view.setUint32(base + 12, state.laneSeed?.[lane] ?? 0, true);
    view.setBigUint64(
      base + 16,
      BigInt(state.laneEuclideanMask?.[lane] ?? 0xffffffffffffffffn),
      true,
    );
  }
  writeU16(view, DELAY_STATE_BASE, state.delayHarmonicSend ?? 0);
  writeU16(view, DELAY_STATE_BASE + 2, state.delayTextureSend ?? 0);
  writeU16(view, DELAY_STATE_BASE + 4, state.delayPercussionSend ?? 0);
  writeU16(view, DELAY_STATE_BASE + 6, state.delayTimeMs ?? 120);
  view.setUint8(DELAY_STATE_BASE + 8, state.delayTaps ?? 4);
  view.setUint8(DELAY_STATE_BASE + 9, state.delayMode ?? DELAY_MODE.PINGPONG);
  writeU16(view, DELAY_STATE_BASE + 10, state.delayFeedback ?? 15000);
  writeU16(view, DELAY_STATE_BASE + 12, state.delayDamping ?? 12000);
  writeU16(view, DELAY_STATE_BASE + 14, state.delayWet ?? 10000);
  writeU16(view, DELAY_STATE_BASE + 16, state.delayModDepthMs ?? 2);
  writeU16(view, DELAY_STATE_BASE + 18, state.delayModRateMillihz ?? 120);
  writeU16(view, DELAY_STATE_BASE + 20, state.delaySamples ?? 0);
  view.setUint8(DELAY_STATE_BASE + 22, state.delayFlags ?? 0);
  view.setUint8(VARIATION_STATE_BASE, state.variationActive ?? 0);
  view.setUint8(VARIATION_STATE_BASE + 1, state.variationRequested ?? VARIATION_NONE);
  view.setUint8(VARIATION_STATE_BASE + 2, state.variationMode ?? VARIATION_MODE.MANUAL);
  view.setUint8(VARIATION_STATE_BASE + 3, state.variationProbability ?? 25);
  view.setUint32(VARIATION_STATE_BASE + 4, state.variationSeed ?? 0, true);
  view.setUint32(VARIATION_STATE_BASE + 8, state.variationDraws ?? 0, true);
  view.setUint32(VARIATION_STATE_BASE + 12, state.variationSwitches ?? 0, true);
  writeU16(view, REVERB_STATE_BASE, state.reverbHarmonicSend ?? 0);
  writeU16(view, REVERB_STATE_BASE + 2, state.reverbTextureSend ?? 0);
  writeU16(view, REVERB_STATE_BASE + 4, state.reverbPercussionSend ?? 0);
  writeU16(view, REVERB_STATE_BASE + 6, state.reverbSize ?? 60);
  writeU16(view, REVERB_STATE_BASE + 8, state.reverbDamping ?? 14000);
  writeU16(view, REVERB_STATE_BASE + 10, state.reverbModDepthMs ?? 3);
  writeU16(view, REVERB_STATE_BASE + 12, state.reverbModRateMillihz ?? 80);
  writeU16(view, REVERB_STATE_BASE + 14, state.reverbWet ?? 12000);
  writeU16(view, REVERB_STATE_BASE + 16, state.reverbFeedback ?? 22600);
  writeU16(view, REVERB_STATE_BASE + 18, state.reverbLineSamples ?? 12288);
  view.setUint8(REVERB_STATE_BASE + 20, state.reverbFlags ?? 0);
  writeU16(view, MASTER_STATE_BASE, state.masterVolume ?? 32767);
  writeU16(view, MASTER_STATE_BASE + 2, state.masterPeak ?? 0);
  writeU16(view, MASTER_STATE_BASE + 4, state.masterSaturated ?? 0);
  view.setUint8(MASTER_STATE_BASE + 6, state.masterFlags ?? 0);
  for (let index = 0; index < MOD_SOURCE.COUNT; index += 1) {
    writeU16(view, MOD_SOURCE_STATE_BASE + index * 2,
      state.modSourceValue?.[index] ?? 0);
  }
  for (let index = 0; index < 4; index += 1) {
    const base = MOD_LFO_STATE_BASE + index * MOD_LFO_STATE_STRIDE;
    writeU16(view, base, state.modLfoRate?.[index] ?? [50, 73, 110, 157][index]);
    writeU16(view, base + 2, state.modLfoPhase?.[index] ?? [0, 90, 180, 270][index]);
    view.setUint8(base + 4, state.modLfoShape?.[index] ?? [0, 1, 2, 4][index]);
  }
  for (let index = 0; index < 2; index += 1) {
    const base = MOD_WALK_STATE_BASE + index * MOD_WALK_STATE_STRIDE;
    writeU16(view, base, state.modWalkRate?.[index] ?? [40, 67][index]);
    view.setUint32(base + 2, state.modWalkSeed?.[index] ?? 0, true);
  }
  for (let index = 0; index < 2; index += 1) {
    view.setUint32(MOD_SH_STATE_BASE + index * MOD_SH_STATE_STRIDE,
      state.modShSeed?.[index] ?? 0, true);
  }
  for (let index = 0; index < 4; index += 1) {
    view.setUint8(MOD_CC_STATE_BASE + index,
      state.modCcController?.[index] ?? 16 + index);
    view.setUint8(MOD_CC_STATE_BASE + 4 + index,
      state.modCcReserved?.[index] ?? 0);
  }
  for (let index = 0; index < 8; index += 1) {
    const base = MOD_SLOT_STATE_BASE + index * MOD_SLOT_STATE_STRIDE;
    view.setUint8(base, state.modSlotSource?.[index] ?? MOD_SOURCE.NONE);
    view.setUint8(base + 1,
      state.modSlotDestination?.[index] ?? MOD_DEST.NONE);
    view.setInt16(base + 2, state.modSlotAmount?.[index] ?? 0, true);
    view.setUint8(base + 4, state.modSlotBipolar?.[index] ?? 0);
  }
  for (let index = 0; index < MOD_DEST.COUNT; index += 1) {
    writeU16(view, MOD_DEST_STATE_BASE + index * 2,
      state.modDestinationValue?.[index] ?? 0);
  }
  for (let index = 0; index < MACRO_COUNT; index += 1) {
    view.setUint8(MACRO_STATE_BASE + index,
      state.macros?.[index] ?? MACRO_NEUTRAL);
  }
  view.setUint8(QUALITY_STATE_BASE,
    state.qualityProfile ?? QUALITY_PROFILE.BALANCED_SPACE);
  view.setUint8(QUALITY_STATE_BASE + 1,
    qualityVoiceLimit(state.qualityProfile, state.harmonicVoiceLimit));
  writeU32(view, GENERATIVE_STATE_BASE, state.generativeSeed ?? 0);
  writeU32(view, GENERATIVE_STATE_BASE + 4, state.generativeGeneration ?? 0);
  writeU16(view, GENERATIVE_STATE_BASE + 8,
    state.generativeLockMask ?? 0);
  writeU16(view, GENERATIVE_STATE_BASE + 10,
    state.generativeDegrees ?? 0x0fff);
  view.setUint8(GENERATIVE_STATE_BASE + 12,
    state.generativePolicy ?? 0);
  view.setUint8(GENERATIVE_STATE_BASE + 13,
    state.generativePhraseBars ?? 4);
  view.setUint8(GENERATIVE_STATE_BASE + 14,
    state.generativeDensity ?? 35);
  view.setUint8(GENERATIVE_STATE_BASE + 15,
    state.generativeMaxChange ?? 2);
  view.setUint8(GENERATIVE_STATE_BASE + 16,
    state.generativeFill ?? 30);
  view.setUint8(GENERATIVE_STATE_BASE + 17,
    state.generativeNoteLow ?? 36);
  view.setUint8(GENERATIVE_STATE_BASE + 18,
    state.generativeNoteHigh ?? 96);
  writeU16(view, CONTROL_STATE_BASE, state.controlDropped ?? 0);
  writeU16(view, CONTROL_STATE_BASE + 2, state.controlCoalesced ?? 0);
  writeU16(view, CONTROL_STATE_BASE + 4, state.controlOverflows ?? 0);
  return new Uint8Array(buffer);
}

export function decodeState(payload) {
  if (!payload || payload.length !== STATE_SIZE) {
    return null;
  }
  const bytes = payload instanceof Uint8Array ? payload : Uint8Array.from(payload);
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  return {
    schema: view.getUint16(0, true),
    bpm: view.getUint16(2, true),
    level: view.getUint16(4, true),
    flags: view.getUint8(6),
    clock: readU64(view, 8),
    beat: readU64(view, 16),
    clicks: view.getUint32(24, true),
    blocks: view.getUint32(28, true),
    renderAvg: view.getUint16(32, true),
    renderMax: view.getUint16(34, true),
    cpuPermille: view.getUint16(36, true),
    deadline: view.getUint16(38, true),
    underruns: view.getUint16(40, true),
    queueOverflows: view.getUint16(42, true),
    dropped: view.getUint16(44, true),
    coalesced: view.getUint16(46, true),
    pending: view.getUint16(48, true),
    stackAudio: view.getUint16(50, true),
    stackSerial: view.getUint16(52, true),
    stackDiag: view.getUint16(54, true),
    stackLink: view.getUint16(56, true),
    heapFree: view.getUint32(58, true),
    heapMin: view.getUint32(62, true),
    heapLargest: view.getUint32(66, true),
    dmaSent: view.getUint32(70, true),
    harmonicNote: view.getUint8(74),
    harmonicVelocity: view.getUint8(75),
    harmonicFlags: view.getUint8(76),
    osc1Wave: view.getUint8(77),
    harmonicLevel: view.getUint16(78, true),
    harmonicPan: view.getInt16(80, true),
    attackMs: view.getUint16(82, true),
    releaseMs: view.getUint16(84, true),
    osc1Level: view.getUint16(86, true),
    osc2Level: view.getUint16(88, true),
    osc2Coarse: view.getInt8(90),
    osc2FineCents: view.getInt16(91, true),
    osc2Wave: view.getUint8(93),
    pitchBend: view.getInt16(94, true),
    pwmWidth: view.getUint16(96, true),
    filterMode: view.getUint8(98),
    driveEnabled: view.getUint8(99),
    foldEnabled: view.getUint8(100),
    syncEnabled: view.getUint8(101),
    filterCutoffHz: view.getUint16(102, true),
    filterResonance: view.getUint16(104, true),
    filterEnvAmount: view.getInt16(106, true),
    filterAttackMs: view.getUint16(108, true),
    filterDecayMs: view.getUint16(110, true),
    filterSustain: view.getUint16(112, true),
    filterReleaseMs: view.getUint16(114, true),
    driveAmount: view.getUint16(116, true),
    foldAmount: view.getUint16(118, true),
    pitchDriftCents: view.getUint16(120, true),
    filterDriftCents: view.getUint16(122, true),
    driftRateMillihz: view.getUint16(124, true),
    filterEnv: view.getUint16(126, true),
    harmonicMode: view.getUint8(128),
    harmonicActiveVoices: view.getUint8(129),
    harmonicCapacity: view.getUint8(130),
    harmonicGateVoices: view.getUint8(131),
    harmonicGlideMs: view.getUint16(132, true),
    osc2Ratio: view.getUint8(134),
    harmonicDissonanceCents: view.getUint8(135),
    harmonicRoot: view.getUint8(136),
    harmonicScale: view.getUint8(137),
    harmonicQuantize: view.getUint8(138),
    harmonicRangeLow: view.getUint8(139),
    harmonicRangeHigh: view.getUint8(140),
    harmonicUserScale: view.getUint16(141, true),
    laneEnabled: view.getUint8(143),
    laneLength: view.getUint8(144),
    laneDivision: view.getUint8(145),
    laneDirection: view.getUint8(146),
    laneStep: view.getUint8(147),
    laneNotes: view.getUint8(148),
    laneReserved: view.getUint16(149, true),
    textureLevel: view.getUint16(168, true),
    textureWidth: view.getUint16(170, true),
    textureFxSend: view.getUint16(172, true),
    textureColor: view.getUint8(174),
    textureFilterMode: view.getUint8(175),
    textureFilterRouting: view.getUint8(176),
    textureCutoffHz: view.getUint16(178, true),
    textureResonance: view.getInt16(180, true),
    textureDecorrelation: view.getInt16(182, true),
    textureDustDensity: view.getInt16(184, true),
    textureDustLevel: view.getInt16(186, true),
    textureAmDepth: view.getInt16(188, true),
    textureAmRateMillihz: view.getUint16(190, true),
    textureFlags: view.getUint8(192),
    textureLaneEnabled: [view.getUint8(193), view.getUint8(199)],
    textureLaneLength: [view.getUint8(194), view.getUint8(200)],
    textureLaneDivision: [view.getUint8(195), view.getUint8(201)],
    textureLaneDirection: [view.getUint8(196), view.getUint8(202)],
    textureLaneStep: [view.getUint8(197), view.getUint8(203)],
    textureLaneFlags: [view.getUint8(198), view.getUint8(204)],
    percussionTune: [208, 228, 248, 268].map((offset) =>
      view.getUint16(offset, true)),
    percussionDecay: [210, 230, 250, 270].map((offset) =>
      view.getUint16(offset, true)),
    percussionTone: [212, 232, 252, 272].map((offset) =>
      view.getUint8(offset)),
    percussionDirt: [213, 233, 253, 273].map((offset) =>
      view.getUint8(offset)),
    percussionLevel: [214, 234, 254, 274].map((offset) =>
      view.getUint16(offset, true)),
    percussionPan: [216, 236, 256, 276].map((offset) =>
      view.getInt16(offset, true)),
    percussionFxSend: [218, 238, 258, 278].map((offset) =>
      view.getUint16(offset, true)),
    percussionFlags: [220, 240, 260, 280].map((offset) =>
      view.getUint8(offset)),
    percussionModel: [221, 241, 261, 281].map((offset) =>
      view.getUint8(offset)),
    percussionNote: [222, 242, 262, 282].map((offset) =>
      view.getUint8(offset)),
    percussionChokeGroup: [223, 243, 263, 283].map((offset) =>
      view.getUint8(offset)),
    percussionInharmonicity: [224, 244, 264, 284].map((offset) =>
      view.getUint8(offset)),
    percussionLaneEnabled: [288, 294, 300, 306].map((offset) =>
      view.getUint8(offset)),
    percussionLaneLength: [289, 295, 301, 307].map((offset) =>
      view.getUint8(offset)),
    percussionLaneDivision: [290, 296, 302, 308].map((offset) =>
      view.getUint8(offset)),
    percussionLaneDirection: [291, 297, 303, 309].map((offset) =>
      view.getUint8(offset)),
    percussionLaneStep: [292, 298, 304, 310].map((offset) =>
      view.getUint8(offset)),
    percussionLaneFlags: [293, 299, 305, 311].map((offset) =>
      view.getUint8(offset)),
    laneProbability: Array.from({ length: LANE_COUNT }, (_, lane) =>
      view.getUint8(LANE_STATE_BASE + lane * LANE_STATE_BYTES)),
    laneVelocityVariation: Array.from({ length: LANE_COUNT }, (_, lane) =>
      view.getUint8(LANE_STATE_BASE + lane * LANE_STATE_BYTES + 1)),
    laneRatchet: Array.from({ length: LANE_COUNT }, (_, lane) =>
      view.getUint8(LANE_STATE_BASE + lane * LANE_STATE_BYTES + 2)),
    laneSwing: Array.from({ length: LANE_COUNT }, (_, lane) =>
      view.getUint8(LANE_STATE_BASE + lane * LANE_STATE_BYTES + 3)),
    laneMicrotiming: Array.from({ length: LANE_COUNT }, (_, lane) =>
      view.getInt16(LANE_STATE_BASE + lane * LANE_STATE_BYTES + 4, true)),
    laneEuclideanEnabled: Array.from({ length: LANE_COUNT }, (_, lane) =>
      view.getUint8(LANE_STATE_BASE + lane * LANE_STATE_BYTES + 6)),
    laneStateEnabled: Array.from({ length: LANE_COUNT }, (_, lane) =>
      view.getUint8(LANE_STATE_BASE + lane * LANE_STATE_BYTES + 7)),
    laneStateLength: Array.from({ length: LANE_COUNT }, (_, lane) =>
      view.getUint8(LANE_STATE_BASE + lane * LANE_STATE_BYTES + 8)),
    laneStateDivision: Array.from({ length: LANE_COUNT }, (_, lane) =>
      view.getUint8(LANE_STATE_BASE + lane * LANE_STATE_BYTES + 9)),
    laneStateDirection: Array.from({ length: LANE_COUNT }, (_, lane) =>
      view.getUint8(LANE_STATE_BASE + lane * LANE_STATE_BYTES + 10)),
    laneStateStep: Array.from({ length: LANE_COUNT }, (_, lane) =>
      view.getUint8(LANE_STATE_BASE + lane * LANE_STATE_BYTES + 11)),
    laneSeed: Array.from({ length: LANE_COUNT }, (_, lane) =>
      view.getUint32(LANE_STATE_BASE + lane * LANE_STATE_BYTES + 12,
        true)),
    laneEuclideanMask: Array.from({ length: LANE_COUNT }, (_, lane) =>
      view.getBigUint64(LANE_STATE_BASE + lane * LANE_STATE_BYTES + 16,
        true)),
    delayHarmonicSend: view.getUint16(DELAY_STATE_BASE, true),
    delayTextureSend: view.getUint16(DELAY_STATE_BASE + 2, true),
    delayPercussionSend: view.getUint16(DELAY_STATE_BASE + 4, true),
    delayTimeMs: view.getUint16(DELAY_STATE_BASE + 6, true),
    delayTaps: view.getUint8(DELAY_STATE_BASE + 8),
    delayMode: view.getUint8(DELAY_STATE_BASE + 9),
    delayFeedback: view.getUint16(DELAY_STATE_BASE + 10, true),
    delayDamping: view.getUint16(DELAY_STATE_BASE + 12, true),
    delayWet: view.getUint16(DELAY_STATE_BASE + 14, true),
    delayModDepthMs: view.getUint16(DELAY_STATE_BASE + 16, true),
    delayModRateMillihz: view.getUint16(DELAY_STATE_BASE + 18, true),
    delaySamples: view.getUint16(DELAY_STATE_BASE + 20, true),
    delayFlags: view.getUint8(DELAY_STATE_BASE + 22),
    variationActive: view.getUint8(VARIATION_STATE_BASE),
    variationRequested: view.getUint8(VARIATION_STATE_BASE + 1),
    variationMode: view.getUint8(VARIATION_STATE_BASE + 2),
    variationProbability: view.getUint8(VARIATION_STATE_BASE + 3),
    variationSeed: view.getUint32(VARIATION_STATE_BASE + 4, true),
    variationDraws: view.getUint32(VARIATION_STATE_BASE + 8, true),
    variationSwitches: view.getUint32(VARIATION_STATE_BASE + 12, true),
    generativeSeed: view.getUint32(GENERATIVE_STATE_BASE, true),
    generativeGeneration:
      view.getUint32(GENERATIVE_STATE_BASE + 4, true),
    generativeLockMask: view.getUint16(GENERATIVE_STATE_BASE + 8, true),
    generativeDegrees: view.getUint16(GENERATIVE_STATE_BASE + 10, true),
    generativePolicy: view.getUint8(GENERATIVE_STATE_BASE + 12),
    generativePhraseBars: view.getUint8(GENERATIVE_STATE_BASE + 13),
    generativeDensity: view.getUint8(GENERATIVE_STATE_BASE + 14),
    generativeMaxChange: view.getUint8(GENERATIVE_STATE_BASE + 15),
    generativeFill: view.getUint8(GENERATIVE_STATE_BASE + 16),
    generativeNoteLow: view.getUint8(GENERATIVE_STATE_BASE + 17),
    generativeNoteHigh: view.getUint8(GENERATIVE_STATE_BASE + 18),
    controlDropped: view.getUint16(CONTROL_STATE_BASE, true),
    controlCoalesced: view.getUint16(CONTROL_STATE_BASE + 2, true),
    controlOverflows: view.getUint16(CONTROL_STATE_BASE + 4, true),
    reverbHarmonicSend: view.getUint16(REVERB_STATE_BASE, true),
    reverbTextureSend: view.getUint16(REVERB_STATE_BASE + 2, true),
    reverbPercussionSend: view.getUint16(REVERB_STATE_BASE + 4, true),
    reverbSize: view.getUint16(REVERB_STATE_BASE + 6, true),
    reverbDamping: view.getUint16(REVERB_STATE_BASE + 8, true),
    reverbModDepthMs: view.getUint16(REVERB_STATE_BASE + 10, true),
    reverbModRateMillihz: view.getUint16(REVERB_STATE_BASE + 12, true),
    reverbWet: view.getUint16(REVERB_STATE_BASE + 14, true),
    reverbFeedback: view.getUint16(REVERB_STATE_BASE + 16, true),
    reverbLineSamples: view.getUint16(REVERB_STATE_BASE + 18, true),
    reverbFlags: view.getUint8(REVERB_STATE_BASE + 20),
    masterVolume: view.getUint16(MASTER_STATE_BASE, true),
    masterPeak: view.getUint16(MASTER_STATE_BASE + 2, true),
    masterSaturated: view.getUint16(MASTER_STATE_BASE + 4, true),
    masterFlags: view.getUint8(MASTER_STATE_BASE + 6),
    modSourceValue: Array.from({ length: MOD_SOURCE.COUNT }, (_, index) =>
      view.getInt16(MOD_SOURCE_STATE_BASE + index * 2, true)),
    modLfoRate: Array.from({ length: 4 }, (_, index) =>
      view.getUint16(MOD_LFO_STATE_BASE +
        index * MOD_LFO_STATE_STRIDE, true)),
    modLfoPhase: Array.from({ length: 4 }, (_, index) =>
      view.getUint16(MOD_LFO_STATE_BASE +
        index * MOD_LFO_STATE_STRIDE + 2, true)),
    modLfoShape: Array.from({ length: 4 }, (_, index) =>
      view.getUint8(MOD_LFO_STATE_BASE +
        index * MOD_LFO_STATE_STRIDE + 4)),
    modWalkRate: Array.from({ length: 2 }, (_, index) =>
      view.getUint16(MOD_WALK_STATE_BASE +
        index * MOD_WALK_STATE_STRIDE, true)),
    modWalkSeed: Array.from({ length: 2 }, (_, index) =>
      view.getUint32(MOD_WALK_STATE_BASE +
        index * MOD_WALK_STATE_STRIDE + 2, true)),
    modShSeed: Array.from({ length: 2 }, (_, index) =>
      view.getUint32(MOD_SH_STATE_BASE +
        index * MOD_SH_STATE_STRIDE, true)),
    modCcController: Array.from({ length: 4 }, (_, index) =>
      view.getUint8(MOD_CC_STATE_BASE + index)),
    modSlotSource: Array.from({ length: 8 }, (_, index) =>
      view.getUint8(MOD_SLOT_STATE_BASE +
        index * MOD_SLOT_STATE_STRIDE)),
    modSlotDestination: Array.from({ length: 8 }, (_, index) =>
      view.getUint8(MOD_SLOT_STATE_BASE +
        index * MOD_SLOT_STATE_STRIDE + 1)),
    modSlotAmount: Array.from({ length: 8 }, (_, index) =>
      view.getInt16(MOD_SLOT_STATE_BASE +
        index * MOD_SLOT_STATE_STRIDE + 2, true)),
    modSlotBipolar: Array.from({ length: 8 }, (_, index) =>
      view.getUint8(MOD_SLOT_STATE_BASE +
        index * MOD_SLOT_STATE_STRIDE + 4)),
    modDestinationValue: Array.from({ length: MOD_DEST.COUNT }, (_, index) =>
      view.getInt16(MOD_DEST_STATE_BASE + index * 2, true)),
    macros: Array.from({ length: MACRO_COUNT }, (_, index) =>
      view.getUint8(MACRO_STATE_BASE + index)),
    qualityProfile: view.getUint8(QUALITY_STATE_BASE),
    harmonicVoiceLimit: view.getUint8(QUALITY_STATE_BASE + 1),
  };
}

export class StateAssembler {
  constructor() {
    this.snapshot = -1;
    this.parts = new Map();
    this.count = 0;
  }

  reset() {
    this.snapshot = -1;
    this.parts.clear();
    this.count = 0;
  }

  push(payload) {
    if (!payload || payload.length < 4) {
      return null;
    }
    const snapshot = payload[0];
    const index = payload[1];
    const count = payload[2];
    if (count < 1 || count > 255 || index >= count) {
      return null;
    }
    if (snapshot !== this.snapshot) {
      this.snapshot = snapshot;
      this.parts.clear();
      this.count = count;
    }
    this.parts.set(index, payload.slice(4));
    if (this.parts.size !== this.count) {
      return null;
    }
    let total = 0;
    for (let i = 0; i < this.count; i += 1) {
      total += this.parts.get(i).length;
    }
    const raw = new Uint8Array(total);
    let offset = 0;
    for (let i = 0; i < this.count; i += 1) {
      const part = this.parts.get(i);
      raw.set(part, offset);
      offset += part.length;
    }
    this.reset();
    const frame = decodeFrame(raw);
    if (!frame || frame.opcode !== OP.STATE) {
      return null;
    }
    return decodeState(frame.payload);
  }
}
