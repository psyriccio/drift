// Public core entry point. Re-exports the DOM-free core modules and installs
// the frozen DriftCore global that the built artifact has always exposed.
export {
  DriftClient,
} from "./client.js";
export {
  crc8, crc32,
} from "./crc.js";
export {
  diagnosticGroups, formatDuration, formatBytes, levelPercent, noteName, waveName,
  ratioName, scaleName, divisionName, directionName,
} from "./format.js";
export {
  PARAM, FLAGS, HARMONIC_FLAGS, TEXTURE_FLAGS, TEXTURE_STEP, PERCUSSION_FLAGS,
  PERCUSSION_STEP, PERCUSSION_PARAM, MOD_SOURCE, MOD_DEST, modLfoParam, modWalkParam,
  modShParam, modCcParam, modSlotParam, macroParam, macroPercent, macroToWire,
  qualityMaxVoices, qualityProfileName, qualityVoiceLimit, QUALITY_PROFILE, HARMONIC_CAPACITY, HARMONIC_VOICE_LIMIT_MAX,
  MACRO_COUNT, MACRO_NEUTRAL, MACRO_NAMES, laneParam, euclideanMask, textureLaneParam,
  percussionLaneParam, percussionParam, LANE, LANE_COUNT, LANE_MAX_STEPS, LANE_MAX_CHUNK,
  LANE_HARMONIC_SECOND, TEXTURE_LANE_COUNT, TEXTURE_MAX_STEPS, TEXTURE_MAX_CHUNK, TEXTURE_STEP_BYTES, PERCUSSION_VOICE_COUNT,
  PERCUSSION_LANE_COUNT, PERCUSSION_MODEL, PERCUSSION_DEFAULTS, PERCUSSION_MAX_STEPS, PERCUSSION_MAX_CHUNK, PERCUSSION_STEP_BYTES,
  PERCUSSION_PARAM_BASE, PERCUSSION_PARAM_STRIDE, DELAY_MODE, DELAY_FLAGS, REVERB_FLAGS, MASTER_FLAGS,
  REVERB_STATE_BASE, MASTER_STATE_BASE, MOD_SOURCE_STATE_BASE, MOD_LFO_STATE_BASE, MOD_WALK_STATE_BASE, MOD_SH_STATE_BASE,
  MOD_CC_STATE_BASE, MOD_SLOT_STATE_BASE, MOD_DEST_STATE_BASE, MACRO_STATE_BASE, MACRO_STATE_BYTES, QUALITY_STATE_BASE,
  VARIATION_STATE_BASE, VARIATION_COUNT, VARIATION_NONE, VARIATION_MODE, DIVISION_NAMES, DIRECTION_NAMES,
} from "./parameters.js";
export {
  VERSION, MAX_PAYLOAD, OP, SERVICE, COMMAND, STATE,
  encodeFrame, decodeFrame, FrameDecoder,
} from "./protocol.js";
export {
  base64Encode, base64Decode, sceneAckError, sceneSlotAckError,
} from "./scene-transfer.js";
export {
  GENERATIVE_POLICY, GENERATIVE_LOCK_GLOBAL, GENERATIVE_DEFAULTS, decodeSceneBinary, encodeSceneJson, validateSceneJson,
  SCENE_SECTION, SCENE_HEADER_SIZE, SCENE_MAX_BYTES, SCENE_SLOT_COUNT, FACTORY_SCENES, FACTORY_SCENE_GROUPS,
  SCENE_SCHEMA_MAJOR, SCENE_SCHEMA_MINOR,
} from "./scene.js";
export {
  STATE_SIZE, StateAssembler, statePayload, decodeState,
} from "./state.js";
export {
  encodeLaneStep, decodeLaneStep, encodeTextureStep, decodeTextureStep, encodePercussionStep, decodePercussionStep,
} from "./steps.js";

import {
  DriftClient,
} from "./client.js";
import {
  crc8, crc32,
} from "./crc.js";
import {
  diagnosticGroups, formatDuration, formatBytes, levelPercent, noteName, waveName,
  ratioName, scaleName, divisionName, directionName,
} from "./format.js";
import {
  PARAM, FLAGS, HARMONIC_FLAGS, TEXTURE_FLAGS, TEXTURE_STEP, PERCUSSION_FLAGS,
  PERCUSSION_STEP, PERCUSSION_PARAM, MOD_SOURCE, MOD_DEST, modLfoParam, modWalkParam,
  modShParam, modCcParam, modSlotParam, macroParam, macroPercent, macroToWire,
  qualityMaxVoices, qualityProfileName, qualityVoiceLimit, QUALITY_PROFILE, HARMONIC_CAPACITY, HARMONIC_VOICE_LIMIT_MAX,
  MACRO_COUNT, MACRO_NEUTRAL, MACRO_NAMES, laneParam, euclideanMask, textureLaneParam,
  percussionLaneParam, percussionParam, LANE, LANE_COUNT, LANE_MAX_STEPS, LANE_MAX_CHUNK,
  LANE_HARMONIC_SECOND, TEXTURE_LANE_COUNT, TEXTURE_MAX_STEPS, TEXTURE_MAX_CHUNK, TEXTURE_STEP_BYTES, PERCUSSION_VOICE_COUNT,
  PERCUSSION_LANE_COUNT, PERCUSSION_MODEL, PERCUSSION_DEFAULTS, PERCUSSION_MAX_STEPS, PERCUSSION_MAX_CHUNK, PERCUSSION_STEP_BYTES,
  PERCUSSION_PARAM_BASE, PERCUSSION_PARAM_STRIDE, DELAY_MODE, DELAY_FLAGS, REVERB_FLAGS, MASTER_FLAGS,
  REVERB_STATE_BASE, MASTER_STATE_BASE, MOD_SOURCE_STATE_BASE, MOD_LFO_STATE_BASE, MOD_WALK_STATE_BASE, MOD_SH_STATE_BASE,
  MOD_CC_STATE_BASE, MOD_SLOT_STATE_BASE, MOD_DEST_STATE_BASE, MACRO_STATE_BASE, MACRO_STATE_BYTES, QUALITY_STATE_BASE,
  VARIATION_STATE_BASE, VARIATION_COUNT, VARIATION_NONE, VARIATION_MODE, DIVISION_NAMES, DIRECTION_NAMES,
} from "./parameters.js";
import {
  VERSION, MAX_PAYLOAD, OP, SERVICE, COMMAND, STATE,
  encodeFrame, decodeFrame, FrameDecoder,
} from "./protocol.js";
import {
  base64Encode, base64Decode, sceneAckError, sceneSlotAckError,
} from "./scene-transfer.js";
import {
  GENERATIVE_POLICY, GENERATIVE_LOCK_GLOBAL, GENERATIVE_DEFAULTS, decodeSceneBinary, encodeSceneJson, validateSceneJson,
  SCENE_SECTION, SCENE_HEADER_SIZE, SCENE_MAX_BYTES, SCENE_SLOT_COUNT, FACTORY_SCENES, FACTORY_SCENE_GROUPS,
  SCENE_SCHEMA_MAJOR, SCENE_SCHEMA_MINOR,
} from "./scene.js";
import {
  STATE_SIZE, StateAssembler, statePayload, decodeState,
} from "./state.js";
import {
  encodeLaneStep, decodeLaneStep, encodeTextureStep, decodeTextureStep, encodePercussionStep, decodePercussionStep,
} from "./steps.js";

const core = Object.freeze({
  VERSION,
  MAX_PAYLOAD,
  STATE_SIZE,
  OP,
  PARAM,
  FLAGS,
  HARMONIC_FLAGS,
  TEXTURE_FLAGS,
  TEXTURE_STEP,
  PERCUSSION_FLAGS,
  PERCUSSION_STEP,
  PERCUSSION_PARAM,
  MOD_SOURCE,
  MOD_DEST,
  modLfoParam,
  modWalkParam,
  modShParam,
  modCcParam,
  modSlotParam,
  macroParam,
  macroPercent,
  macroToWire,
  qualityMaxVoices,
  qualityProfileName,
  qualityVoiceLimit,
  QUALITY_PROFILE,
  GENERATIVE_POLICY,
  GENERATIVE_LOCK_GLOBAL,
  GENERATIVE_DEFAULTS,
  HARMONIC_CAPACITY,
  HARMONIC_VOICE_LIMIT_MAX,
  MACRO_COUNT,
  MACRO_NEUTRAL,
  MACRO_NAMES,
  SERVICE,
  COMMAND,
  STATE,
  crc8,
  crc32,
  base64Encode,
  base64Decode,
  decodeSceneBinary,
  encodeSceneJson,
  validateSceneJson,
  sceneAckError,
  sceneSlotAckError,
  SCENE_SECTION,
  SCENE_HEADER_SIZE,
  SCENE_MAX_BYTES,
  SCENE_SLOT_COUNT,
  FACTORY_SCENES,
  FACTORY_SCENE_GROUPS,
  SCENE_SCHEMA_MAJOR,
  SCENE_SCHEMA_MINOR,
  encodeFrame,
  decodeFrame,
  FrameDecoder,
  StateAssembler,
  DriftClient,
  statePayload,
  decodeState,
  diagnosticGroups,
  formatDuration,
  formatBytes,
  levelPercent,
  noteName,
  waveName,
  ratioName,
  scaleName,
  laneParam,
  euclideanMask,
  textureLaneParam,
  percussionLaneParam,
  percussionParam,
  encodeLaneStep,
  decodeLaneStep,
  encodeTextureStep,
  decodeTextureStep,
  encodePercussionStep,
  decodePercussionStep,
  divisionName,
  directionName,
  LANE,
  LANE_COUNT,
  LANE_MAX_STEPS,
  LANE_MAX_CHUNK,
  LANE_HARMONIC_SECOND,
  TEXTURE_LANE_COUNT,
  TEXTURE_MAX_STEPS,
  TEXTURE_MAX_CHUNK,
  TEXTURE_STEP_BYTES,
  PERCUSSION_VOICE_COUNT,
  PERCUSSION_LANE_COUNT,
  PERCUSSION_MODEL,
  PERCUSSION_DEFAULTS,
  PERCUSSION_MAX_STEPS,
  PERCUSSION_MAX_CHUNK,
  PERCUSSION_STEP_BYTES,
  PERCUSSION_PARAM_BASE,
  PERCUSSION_PARAM_STRIDE,
  DELAY_MODE,
  DELAY_FLAGS,
  REVERB_FLAGS,
  MASTER_FLAGS,
  REVERB_STATE_BASE,
  MASTER_STATE_BASE,
  MOD_SOURCE_STATE_BASE,
  MOD_LFO_STATE_BASE,
  MOD_WALK_STATE_BASE,
  MOD_SH_STATE_BASE,
  MOD_CC_STATE_BASE,
  MOD_SLOT_STATE_BASE,
  MOD_DEST_STATE_BASE,
  MACRO_STATE_BASE,
  MACRO_STATE_BYTES,
  QUALITY_STATE_BASE,
  VARIATION_STATE_BASE,
  VARIATION_COUNT,
  VARIATION_NONE,
  VARIATION_MODE,
  DIVISION_NAMES,
  DIRECTION_NAMES,
});

globalThis.DriftCore = core;

