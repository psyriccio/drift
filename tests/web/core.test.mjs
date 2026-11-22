import assert from "node:assert/strict";
import { readFile, readdir } from "node:fs/promises";
import path from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";
import * as Core from "../../web/src/core/index.js";

const here = path.dirname(fileURLToPath(import.meta.url));
const root = path.resolve(here, "..", "..");

test("protocol version and BLE identifiers are exported unchanged", () => {
  assert.equal(Core.VERSION, 23);
  assert.equal(Core.SERVICE, "44524946-5403-4a11-8a2b-445249465403");
  assert.equal(Core.COMMAND, "44524946-5404-4a11-8a2b-445249465403");
  assert.equal(Core.STATE, "44524946-5405-4a11-8a2b-445249465403");
  assert.equal(Core.STATE_SIZE, 1024);
  assert.equal(Core.OP.HELLO, 0x01);
  assert.equal(Core.OP.HELLO_REPLY, 0x80);
  assert.equal(Core.OP.STATE, 0x82);
  assert.equal(Core.OP.STATE_CHUNK, 0x83);
});

test("scene schema version is exposed from the core", () => {
  assert.equal(Core.SCENE_SCHEMA_MAJOR, 1);
  assert.equal(Core.SCENE_SCHEMA_MINOR, 1);
});

test("core modules are DOM-free and independent of controls, app and transports",
  async () => {
    const directory = path.join(root, "web", "src", "core");
    const files = (await readdir(directory))
      .filter((name) => name.endsWith(".js"));
    assert.ok(files.includes("index.js"), "core entry point must exist");
    for (const file of files) {
      const source = await readFile(path.join(directory, file), "utf8");
      assert.doesNotMatch(source,
        /\b(document|window|navigator|requestAnimationFrame|localStorage|sessionStorage)\b/,
        `${file} must not reach the DOM`);
      if (file !== "index.js") {
        assert.doesNotMatch(source, /\bglobalThis\b/,
          `${file} must not install globals`);
      }
      for (const match of source.matchAll(
        /^import[\s\S]*?from\s+["']([^"']+)["']/gm,
      )) {
        const target = match[1];
        assert.match(target, /^\.\//, `${file} must only import sibling modules`);
        assert.doesNotMatch(target, /(?:controls|app|transport)/,
          `${file} must not import controls, app or a transport module`);
      }
    }
  });

function sampleState(overrides = {}) {
  return {
    schema: 19,
    bpm: 137,
    level: 20000,
    flags: Core.FLAGS.PLAYING | Core.FLAGS.BLE_CONNECTED |
      Core.FLAGS.AUTOSTART,
    clock: 44100 * 65,
    beat: 12,
    clicks: 13,
    blocks: 9000,
    renderAvg: 107,
    renderMax: 240,
    cpuPermille: 37,
    deadline: 0,
    underruns: 0,
    queueOverflows: 0,
    dropped: 0,
    coalesced: 0,
    controlDropped: 0,
    controlCoalesced: 0,
    controlOverflows: 0,
    pending: 0,
    stackAudio: 3400,
    stackSerial: 2800,
    stackDiag: 2200,
    stackLink: 1700,
    heapFree: 200000,
    heapMin: 190000,
    heapLargest: 110000,
    dmaSent: 12000,
    harmonicNote: 60,
    harmonicVelocity: 100,
    harmonicFlags: Core.HARMONIC_FLAGS.GATE | Core.HARMONIC_FLAGS.ACTIVE,
    osc1Wave: 0,
    harmonicLevel: 26214,
    harmonicPan: -8192,
    attackMs: 1200,
    releaseMs: 2500,
    osc1Level: 22938,
    osc2Level: 16384,
    osc2Coarse: 12,
    osc2FineCents: -7,
    osc2Wave: 1,
    pitchBend: 1024,
    pwmWidth: 20000,
    filterMode: 1,
    driveEnabled: 1,
    foldEnabled: 0,
    syncEnabled: 1,
    filterCutoffHz: 4321,
    filterResonance: 18000,
    filterEnvAmount: -12000,
    filterAttackMs: 345,
    filterDecayMs: 678,
    filterSustain: 9000,
    filterReleaseMs: 1234,
    driveAmount: 21000,
    foldAmount: 13000,
    pitchDriftCents: 42,
    filterDriftCents: 777,
    driftRateMillihz: 250,
    filterEnv: 15000,
    harmonicMode: 2,
    qualityProfile: 1,
    harmonicActiveVoices: 3,
    harmonicVoiceLimit: 3,
    harmonicCapacity: 4,
    harmonicGateVoices: 1,
    harmonicGlideMs: 2750,
    osc2Ratio: 3,
    harmonicDissonanceCents: 42,
    harmonicRoot: 2,
    harmonicScale: 4,
    harmonicQuantize: 1,
    harmonicRangeLow: 40,
    harmonicRangeHigh: 88,
    harmonicUserScale: 0x0ab5,
    laneEnabled: 1,
    laneLength: 32,
    laneDivision: 5,
    laneDirection: 2,
    laneStep: 7,
    laneNotes: 3,
    laneReserved: 0,
    textureLevel: 24000,
    textureWidth: 20000,
    textureFxSend: 12000,
    textureColor: 2,
    textureFilterMode: 1,
    textureFilterRouting: 1,
    textureCutoffHz: 2400,
    textureResonance: 16000,
    textureDecorrelation: 22000,
    textureDustDensity: 9000,
    textureDustLevel: 14000,
    textureAmDepth: 8000,
    textureAmRateMillihz: 250,
    textureFlags: Core.TEXTURE_FLAGS.GATE | Core.TEXTURE_FLAGS.ACTIVE,
    textureLaneEnabled: [1, 0],
    textureLaneLength: [16, 8],
    textureLaneDivision: [5, 3],
    textureLaneDirection: [0, 2],
    textureLaneStep: [3, 1],
    textureLaneFlags: [Core.TEXTURE_STEP.GATE, Core.TEXTURE_STEP.BURST],
    percussionTune: [55, 1800, 6500, 440],
    percussionDecay: [280, 180, 180, 600],
    percussionTone: [20, 80, 100, 70],
    percussionDirt: [10, 30, 20, 10],
    percussionLevel: [26000, 24000, 19000, 22000],
    percussionPan: [-12000, 12000, -6000, 9000],
    percussionFxSend: [0, 9000, 3000, 4000],
    percussionFlags: [Core.PERCUSSION_FLAGS.ACTIVE, 0,
      Core.PERCUSSION_FLAGS.ACTIVE, 0],
    percussionModel: [0, 1, 2, 3],
    percussionNote: [36, 38, 42, 45],
    percussionChokeGroup: [0, 0, 1, 0],
    percussionInharmonicity: [64, 64, 96, 32],
    percussionLaneEnabled: [1, 0, 1, 0],
    percussionLaneLength: [16, 8, 16, 4],
    percussionLaneDivision: [5, 3, 6, 2],
    percussionLaneDirection: [0, 2, 0, 1],
    percussionLaneStep: [2, 1, 0, 3],
    percussionLaneFlags: [Core.PERCUSSION_STEP.GATE,
      Core.PERCUSSION_STEP.ACCENT, 0, Core.PERCUSSION_STEP.GATE],
    laneProbability: [100, 90, 80, 70, 60, 50, 40, 30],
    laneVelocityVariation: [0, 5, 10, 15, 20, 25, 30, 35],
    laneRatchet: [1, 2, 3, 4, 5, 6, 7, 8],
    laneSwing: [0, 10, 20, 30, 40, 50, 60, 70],
    laneMicrotiming: [0, -10, 20, -30, 40, -50, 60, -70],
    laneEuclideanEnabled: [0, 1, 0, 1, 0, 1, 0, 1],
    laneStateEnabled: [1, 0, 1, 0, 1, 0, 1, 0],
    laneStateLength: [16, 8, 32, 4, 12, 24, 48, 64],
    laneStateDivision: [5, 3, 6, 2, 7, 1, 4, 0],
    laneStateDirection: [0, 1, 2, 0, 1, 2, 0, 1],
    laneStateStep: [0, 1, 2, 3, 4, 5, 6, 7],
    laneSeed: [1, 2, 3, 4, 5, 6, 7, 0x89abcdef],
    laneEuclideanMask: [1n, 2n, 3n, 4n, 5n, 6n, 7n, 0xfedcba9876543210n],
    delayHarmonicSend: 12345,
    delayTextureSend: 23456,
    delayPercussionSend: 3456,
    delayTimeMs: 217,
    delayTaps: 3,
    delayMode: 1,
    delayFeedback: 21000,
    delayDamping: 9000,
    delayWet: 18000,
    delayModDepthMs: 7,
    delayModRateMillihz: 240,
    delaySamples: 9569,
    delayFlags: Core.DELAY_FLAGS.ACTIVE,
    variationActive: 2,
    variationRequested: 3,
    variationMode: Core.VARIATION_MODE.PROBABILITY,
    variationProbability: 64,
    variationSeed: 0x12345678,
    variationDraws: 99,
    variationSwitches: 7,
    reverbHarmonicSend: 11000,
    reverbTextureSend: 12000,
    reverbPercussionSend: 9000,
    reverbSize: 72,
    reverbDamping: 15000,
    reverbModDepthMs: 4,
    reverbModRateMillihz: 125,
    reverbWet: 17000,
    reverbFeedback: 25120,
    reverbLineSamples: 12288,
    reverbFlags: Core.REVERB_FLAGS.ACTIVE,
    masterVolume: 30000,
    masterPeak: 21000,
    masterSaturated: 33,
    masterFlags: Core.MASTER_FLAGS.ACTIVE,
    modSourceValue: Array.from({ length: Core.MOD_SOURCE.COUNT }, (_, index) =>
      index % 2 === 0 ? index * 100 : -index * 100),
    modLfoRate: [50, 73, 110, 157],
    modLfoPhase: [0, 90, 180, 270],
    modLfoShape: [0, 1, 2, 4],
    modWalkRate: [40, 67],
    modWalkSeed: [0x11111111, 0x22222222],
    modShSeed: [0x33333333, 0x44444444],
    modCcController: [16, 17, 18, 19],
    modSlotSource: [0, 4, 6, 8, 16, Core.MOD_SOURCE.NONE,
      Core.MOD_SOURCE.NONE, Core.MOD_SOURCE.NONE],
    modSlotDestination: [0, 1, 2, 7, 13, Core.MOD_DEST.NONE,
      Core.MOD_DEST.NONE, Core.MOD_DEST.NONE],
    modSlotAmount: [1000, -2000, 3000, -4000, 5000, 0, 0, 0],
    modSlotBipolar: [0, 1, 0, 1, 0, 0, 0, 0],
    modDestinationValue: [100, -200, 300, -400, 500, -600, 700,
      -800, 900, -1000, 1100, -1200, 1300, -1400],
    macros: [64, 80, 40, 96, 55, 0],
    ...overrides,
  };
}

function mockTransport() {
  return {
    frames: [],
    receiver: null,
    setReceiver(receiver) {
      this.receiver = receiver;
    },
    async send(frame) {
      const decoded = Core.decodeFrame(frame);
      assert.ok(decoded, "client must send a valid frame");
      this.frames.push(decoded);
    },
    emit(bytes) {
      assert.ok(this.receiver, "client must install a receiver");
      this.receiver(bytes);
    },
    emitFrame(opcode, seq, payload = new Uint8Array(0)) {
      this.emit(Core.encodeFrame(opcode, seq, payload));
    },
    emitState(seq, state) {
      this.emitFrame(Core.OP.STATE, seq, Core.statePayload(state));
    },
  };
}

function payloadView(payload) {
  return new DataView(payload.buffer, payload.byteOffset, payload.byteLength);
}

test("CRC and frame round trip reject corruption", () => {
  assert.equal(Core.crc8(Uint8Array.from(Buffer.from("123456789"))), 0xf4);
  const frame = Core.encodeFrame(Core.OP.GET_STATE, 7);
  const decoded = Core.decodeFrame(frame);
  assert.equal(decoded.opcode, Core.OP.GET_STATE);
  assert.equal(decoded.seq, 7);
  const corrupt = frame.slice();
  corrupt[corrupt.length - 1] ^= 1;
  assert.equal(Core.decodeFrame(corrupt), null);
});

test("stream decoder resynchronizes after text logs", () => {
  const decoder = new Core.FrameDecoder();
  const frame = Core.encodeFrame(Core.OP.HELLO_REPLY, 3, Uint8Array.of(1, 2, 3));
  const stream = Uint8Array.from([...Buffer.from("boot log\r\n"), ...frame]);
  const frames = decoder.push(stream);
  assert.equal(frames.length, 1);
  assert.equal(frames[0].opcode, Core.OP.HELLO_REPLY);
  assert.deepEqual(Array.from(frames[0].payload), [1, 2, 3]);
});

test("stream decoder reports the first undecodable frame in a burst", () => {
  const messages = [];
  const decoder = new Core.FrameDecoder({
    onError: (message) => messages.push(message),
  });
  const frame = Core.encodeFrame(Core.OP.HELLO_REPLY, 3, Uint8Array.of(1, 2, 3));
  const corrupt = frame.slice();
  corrupt[corrupt.length - 1] ^= 1;
  assert.deepEqual(decoder.push(corrupt), []);
  assert.equal(messages.length, 1,
    "a burst of undecodable bytes must produce at most one log line");
  assert.match(messages[0], /CRC error \(opcode 0x80\)/,
    "the diagnostics line must name the failure and opcode");
  assert.deepEqual(decoder.push(frame), [
    { opcode: Core.OP.HELLO_REPLY, seq: 3, payload: Uint8Array.of(1, 2, 3) },
  ], "reporting must not change decoder recovery or delivered frames");
});

test("transport and parameter controls encode stable ids", async () => {
  const transport = mockTransport();
  const client = new Core.DriftClient(transport);
  await client.play();
  await client.stop();
  await client.setTempo(240);
  await client.setLevelPercent(50);
  await client.setTone(true);

  assert.equal(transport.frames[0].opcode, Core.OP.SET_TRANSPORT);
  assert.deepEqual(Array.from(transport.frames[0].payload), [1]);
  assert.deepEqual(Array.from(transport.frames[1].payload), [0]);

  const tempo = transport.frames[2];
  assert.equal(tempo.opcode, Core.OP.SET_PARAM);
  const tempoView = payloadView(tempo.payload);
  assert.equal(tempoView.getUint16(0, true), Core.PARAM.TEMPO);
  assert.equal(tempoView.getInt32(2, true), 240);

  const levelView = payloadView(transport.frames[3].payload);
  assert.equal(levelView.getUint16(0, true), Core.PARAM.METRONOME_LEVEL);
  assert.ok(Math.abs(levelView.getInt32(2, true) - 16384) <= 1);

  const toneView = payloadView(transport.frames[4].payload);
  assert.equal(toneView.getUint16(0, true), Core.PARAM.TONE_ENABLE);
  assert.equal(toneView.getInt32(2, true), 1);
});

test("scene save and recall use explicit empty commands", async () => {
  const transport = mockTransport();
  const client = new Core.DriftClient(transport);
  await client.saveScene();
  await client.recallScene();

  assert.equal(transport.frames[0].opcode, Core.OP.SCENE_SAVE);
  assert.equal(transport.frames[0].payload.length, 0);
  assert.equal(transport.frames[1].opcode, Core.OP.SCENE_RECALL);
  assert.equal(transport.frames[1].payload.length, 0);
});

test("harmonic notes and parameters encode stable ids", async () => {
  const transport = mockTransport();
  const client = new Core.DriftClient(transport);
  await client.noteOn(60, 100);
  await client.noteOff(60);
  await client.allNotesOff();
  await client.pitchBend(-4096);
  await client.setParam(Core.PARAM.OSC2_COARSE, 12);
  await client.setParam(Core.PARAM.HARMONIC_ATTACK_MS, 5000);
  await client.setParam(Core.PARAM.FILTER_CUTOFF_HZ, 4321);
  await client.setParam(Core.PARAM.HARMONIC_MODE, 2);
  await client.setParam(Core.PARAM.HARMONIC_GLIDE_MS, 2750);
  await client.setParam(Core.PARAM.OSC2_RATIO, 3);
  await client.setParam(Core.PARAM.HARMONIC_DISSONANCE_CENTS, 42);
  await client.setParam(Core.PARAM.HARMONIC_ROOT, 2);
  await client.setParam(Core.PARAM.HARMONIC_SCALE, 4);
  await client.setParam(Core.PARAM.HARMONIC_QUANTIZE, 1);
  await client.setParam(Core.PARAM.HARMONIC_USER_SCALE, 0x0ab5);
  await client.setParam(Core.PARAM.HARMONIC_RANGE_LOW, 40);
  await client.setParam(Core.PARAM.HARMONIC_RANGE_HIGH, 88);

  assert.equal(transport.frames[0].opcode, Core.OP.NOTE_ON);
  assert.deepEqual(Array.from(transport.frames[0].payload), [60, 100]);
  assert.equal(transport.frames[1].opcode, Core.OP.NOTE_OFF);
  assert.deepEqual(Array.from(transport.frames[1].payload), [60]);
  assert.equal(transport.frames[2].opcode, Core.OP.ALL_NOTES_OFF);
  assert.equal(transport.frames[3].opcode, Core.OP.PITCH_BEND);
  assert.equal(payloadView(transport.frames[3].payload).getInt16(0, true), -4096);

  const coarse = payloadView(transport.frames[4].payload);
  assert.equal(coarse.getUint16(0, true), Core.PARAM.OSC2_COARSE);
  assert.equal(coarse.getInt32(2, true), 12);
  const attack = payloadView(transport.frames[5].payload);
  assert.equal(attack.getUint16(0, true), Core.PARAM.HARMONIC_ATTACK_MS);
  assert.equal(attack.getInt32(2, true), 5000);
  const cutoff = payloadView(transport.frames[6].payload);
  assert.equal(cutoff.getUint16(0, true), Core.PARAM.FILTER_CUTOFF_HZ);
  const mode = payloadView(transport.frames[7].payload);
  assert.equal(mode.getUint16(0, true), Core.PARAM.HARMONIC_MODE);
  assert.equal(mode.getInt32(2, true), 2);
  const glide = payloadView(transport.frames[8].payload);
  assert.equal(glide.getUint16(0, true), Core.PARAM.HARMONIC_GLIDE_MS);
  assert.equal(glide.getInt32(2, true), 2750);
  const ratio = payloadView(transport.frames[9].payload);
  assert.equal(ratio.getUint16(0, true), Core.PARAM.OSC2_RATIO);
  assert.equal(ratio.getInt32(2, true), 3);
  const dissonance = payloadView(transport.frames[10].payload);
  assert.equal(dissonance.getUint16(0, true), Core.PARAM.HARMONIC_DISSONANCE_CENTS);
  assert.equal(dissonance.getInt32(2, true), 42);
  const root = payloadView(transport.frames[11].payload);
  assert.equal(root.getUint16(0, true), Core.PARAM.HARMONIC_ROOT);
  assert.equal(root.getInt32(2, true), 2);
  const scale = payloadView(transport.frames[12].payload);
  assert.equal(scale.getUint16(0, true), Core.PARAM.HARMONIC_SCALE);
  assert.equal(scale.getInt32(2, true), 4);
  const quantize = payloadView(transport.frames[13].payload);
  assert.equal(quantize.getUint16(0, true), Core.PARAM.HARMONIC_QUANTIZE);
  assert.equal(quantize.getInt32(2, true), 1);
  const userScale = payloadView(transport.frames[14].payload);
  assert.equal(userScale.getUint16(0, true), Core.PARAM.HARMONIC_USER_SCALE);
  assert.equal(userScale.getInt32(2, true), 0x0ab5);
  const rangeLow = payloadView(transport.frames[15].payload);
  assert.equal(rangeLow.getUint16(0, true), Core.PARAM.HARMONIC_RANGE_LOW);
  assert.equal(rangeLow.getInt32(2, true), 40);
  const rangeHigh = payloadView(transport.frames[16].payload);
  assert.equal(rangeHigh.getUint16(0, true), Core.PARAM.HARMONIC_RANGE_HIGH);
  assert.equal(rangeHigh.getInt32(2, true), 88);
  assert.equal(cutoff.getInt32(2, true), 4321);

  assert.throws(() => client.noteOn(128, 1), /note and velocity/);
  assert.throws(() => client.noteOff(-1), /note must be 0\.\.127/);
});

test("lane chunks encode steps and settings", async () => {
  const transport = mockTransport();
  const client = new Core.DriftClient(transport);
  const lanes = [];
  client.handlers.onLane = (lane) => lanes.push(lane);

  await client.getLane(1, 8, 4);
  assert.equal(transport.frames[0].opcode, Core.OP.GET_LANE);
  assert.deepEqual(Array.from(transport.frames[0].payload), [1, 8, 4]);

  const steps = [
    { notes: [67, 60, 67], velocity: 100 },
    { notes: [62], velocity: 90 },
    { notes: [], velocity: 100 },
    { notes: [72, 69, 65, 60], velocity: 110 },
  ];
  await client.setLaneSteps(1, 8, steps);
  const set = transport.frames[1];
  assert.equal(set.opcode, Core.OP.SET_LANE_STEPS);
  assert.deepEqual(Array.from(set.payload.slice(0, 3)), [1, 8, 4]);
  assert.deepEqual(Array.from(set.payload.slice(3, 9)), [60, 67, 255, 255, 100, 0]);
  assert.deepEqual(Array.from(set.payload.slice(21, 27)), [60, 65, 69, 72, 110, 0]);

  await client.setLaneSetting(1, Core.LANE.LENGTH, 64);
  const setting = payloadView(transport.frames[2].payload);
  assert.equal(setting.getUint16(0, true), Core.laneParam(1, Core.LANE.LENGTH));
  assert.equal(setting.getInt32(2, true), 64);

  await client.clearLane(1);
  assert.equal(transport.frames[3].opcode, Core.OP.CLEAR_LANE);
  assert.deepEqual(Array.from(transport.frames[3].payload), [1]);

  const bytes = new Uint8Array(3 + steps.length * 6);
  bytes[0] = 1;
  bytes[1] = 8;
  bytes[2] = 4;
  steps.forEach((step, index) => bytes.set(Core.encodeLaneStep(step), 3 + index * 6));
  transport.emitFrame(Core.OP.LANE_DATA, 7, bytes);
  assert.equal(lanes.length, 1);
  assert.equal(lanes[0].lane, 1);
  assert.deepEqual(Array.from(lanes[0].steps[0].notes), [60, 67]);
  assert.deepEqual(Array.from(lanes[0].steps[3].notes), [60, 65, 69, 72]);

  assert.throws(() => client.getLane(0, 60, 8), /invalid lane chunk/);
  assert.throws(() => client.setLaneSteps(0, 0, []), /invalid lane steps/);
  assert.throws(() => Core.encodeLaneStep({ notes: [128] }), /0\.\.127/);
  assert.equal(Core.divisionName(4), "1/8T");
  assert.equal(Core.directionName(1), "Reverse");
});

test("rhythm lane parameters and euclidean masks encode", async () => {
  const transport = mockTransport();
  const client = new Core.DriftClient(transport);
  const lane = Core.LANE_HARMONIC_SECOND;

  await client.setLaneSetting(lane, Core.LANE.PROBABILITY, 55);
  const probability = payloadView(transport.frames[0].payload);
  assert.equal(probability.getUint16(0, true),
    Core.laneParam(lane, Core.LANE.PROBABILITY));
  assert.equal(probability.getInt32(2, true), 55);

  await client.setLaneSetting(lane, Core.LANE.RATCHET, 4);
  const ratchet = payloadView(transport.frames[1].payload);
  assert.equal(ratchet.getUint16(0, true),
    Core.laneParam(lane, Core.LANE.RATCHET));
  assert.equal(ratchet.getInt32(2, true), 4);

  await client.setLaneSetting(lane, Core.LANE.SWING, 40);
  await client.setLaneSetting(lane, Core.LANE.MICROTIMING, -250);
  const microtiming = payloadView(transport.frames[3].payload);
  assert.equal(microtiming.getUint16(0, true),
    Core.laneParam(lane, Core.LANE.MICROTIMING));
  assert.equal(microtiming.getInt32(2, true), -250);

  const mask = Core.euclideanMask(16, 5, 3);
  let bitCount = 0n;
  for (let value = mask; value > 0n; value >>= 1n) {
    bitCount += value & 1n;
  }
  assert.equal(bitCount, 5n);
  assert.equal(Core.euclideanMask(8, 8, 0), 0xffn);
  assert.equal(Core.euclideanMask(16, 0, 0), 0n);

  const low = Number(mask & 0xffffffffn) | 0;
  const high = Number((mask >> 32n) & 0xffffffffn) | 0;
  await client.setLaneSetting(lane, Core.LANE.EUCLID_MASK_LO, low);
  await client.setLaneSetting(lane, Core.LANE.EUCLID_MASK_HI, high);
  const maskLow = payloadView(transport.frames.at(-2).payload);
  const maskHigh = payloadView(transport.frames.at(-1).payload);
  assert.equal(maskLow.getUint16(0, true),
    Core.laneParam(lane, Core.LANE.EUCLID_MASK_LO));
  assert.equal(maskHigh.getUint16(0, true),
    Core.laneParam(lane, Core.LANE.EUCLID_MASK_HI));
  const rebuilt = (BigInt(maskHigh.getUint32(2, true)) << 32n) |
    BigInt(maskLow.getUint32(2, true));
  assert.equal(rebuilt, mask);

  assert.throws(() => Core.laneParam(8, Core.LANE.SEED), /lane must be/);
  assert.throws(() => Core.laneParam(0, 13), /lane field must be/);
});

test("texture lanes encode steps and settings", async () => {
  const transport = mockTransport();
  const client = new Core.DriftClient(transport);
  const lanes = [];
  client.handlers.onTextureLane = (lane) => lanes.push(lane);

  await client.getTextureLane(1, 8, 4);
  assert.equal(transport.frames[0].opcode, Core.OP.GET_TEXTURE_LANE);
  assert.deepEqual(Array.from(transport.frames[0].payload), [1, 8, 4]);

  const steps = [
    { flags: Core.TEXTURE_STEP.GATE, velocity: 100, cutoff: 64,
      resonance: 48, burst: 14, hold: 64 },
    { flags: Core.TEXTURE_STEP.BURST | Core.TEXTURE_STEP.FILTER,
      velocity: 90, cutoff: 80, resonance: 40, burst: 20, hold: 64 },
    { flags: 0, velocity: 100, cutoff: 64, resonance: 48, burst: 14,
      hold: 64 },
    { flags: Core.TEXTURE_STEP.HOLD, velocity: 110, cutoff: 64,
      resonance: 48, burst: 14, hold: 96 },
  ];
  await client.setTextureSteps(0, 8, steps);
  const set = transport.frames[1];
  assert.equal(set.opcode, Core.OP.SET_TEXTURE_STEPS);
  assert.deepEqual(Array.from(set.payload.slice(0, 3)), [0, 8, 4]);
  assert.deepEqual(Array.from(set.payload.slice(3, 9)),
    [Core.TEXTURE_STEP.GATE, 100, 64, 48, 14, 64]);
  assert.deepEqual(Array.from(set.payload.slice(9, 15)),
    [Core.TEXTURE_STEP.BURST | Core.TEXTURE_STEP.FILTER, 90, 80, 40, 20, 64]);

  await client.setTextureLaneSetting(1, Core.LANE.LENGTH, 8);
  const setting = payloadView(transport.frames[2].payload);
  assert.equal(setting.getUint16(0, true),
    Core.textureLaneParam(1, Core.LANE.LENGTH));
  assert.equal(setting.getInt32(2, true), 8);

  await client.clearTextureLane(1);
  assert.equal(transport.frames[3].opcode, Core.OP.CLEAR_TEXTURE_LANE);
  assert.deepEqual(Array.from(transport.frames[3].payload), [1]);

  const bytes = new Uint8Array(3 + steps.length * Core.TEXTURE_STEP_BYTES);
  bytes[0] = 1;
  bytes[1] = 8;
  bytes[2] = 4;
  steps.forEach((step, index) => bytes.set(Core.encodeTextureStep(step),
    3 + index * Core.TEXTURE_STEP_BYTES));
  transport.emitFrame(Core.OP.TEXTURE_LANE_DATA, 8, bytes);
  assert.equal(lanes.length, 1);
  assert.equal(lanes[0].lane, 1);
  assert.equal(lanes[0].steps[0].flags, Core.TEXTURE_STEP.GATE);
  assert.equal(lanes[0].steps[1].cutoff, 80);
  assert.equal(lanes[0].steps[3].hold, 96);

  assert.equal(Core.textureLaneParam(0, Core.LANE.ENABLED), 0x0310);
  assert.throws(() => client.getTextureLane(2, 0, 4), /texture lane chunk/);
  assert.throws(() => client.setTextureSteps(0, 0, []), /texture lane steps/);
  assert.throws(() => Core.encodeTextureStep({ flags: 0x20 }), /0\.\.31/);
});

test("percussion lanes encode steps, notes and settings", async () => {
  const transport = mockTransport();
  const client = new Core.DriftClient(transport);
  const lanes = [];
  client.handlers.onPercussionLane = (lane) => lanes.push(lane);

  await client.getPercussionLane(1, 8, 4);
  assert.equal(transport.frames[0].opcode, Core.OP.GET_PERCUSSION_LANE);
  assert.deepEqual(Array.from(transport.frames[0].payload), [1, 8, 4]);

  const steps = [
    { flags: Core.PERCUSSION_STEP.GATE, velocity: 110, tune: 64,
      decay: 64, tone: 64, dirt: 64 },
    { flags: Core.PERCUSSION_STEP.GATE | Core.PERCUSSION_STEP.ACCENT,
      velocity: 90, tune: 72, decay: 48, tone: 80, dirt: 32 },
    { flags: 0, velocity: 100, tune: 64, decay: 64, tone: 64, dirt: 64 },
    { flags: Core.PERCUSSION_STEP.GATE, velocity: 127, tune: 40,
      decay: 96, tone: 32, dirt: 96 },
  ];
  await client.setPercussionSteps(0, 8, steps);
  const set = transport.frames[1];
  assert.equal(set.opcode, Core.OP.SET_PERCUSSION_STEPS);
  assert.deepEqual(Array.from(set.payload.slice(0, 3)), [0, 8, 4]);
  assert.deepEqual(Array.from(set.payload.slice(3, 9)),
    [Core.PERCUSSION_STEP.GATE, 110, 64, 64, 64, 64]);
  assert.deepEqual(Array.from(set.payload.slice(9, 15)),
    [Core.PERCUSSION_STEP.GATE | Core.PERCUSSION_STEP.ACCENT,
      90, 72, 48, 80, 32]);

  await client.setPercussionLaneSetting(1, Core.LANE.LENGTH, 8);
  const setting = payloadView(transport.frames[2].payload);
  assert.equal(setting.getUint16(0, true),
    Core.percussionLaneParam(1, Core.LANE.LENGTH));
  assert.equal(setting.getInt32(2, true), 8);

  await client.percussionNoteOn(38, 111);
  assert.equal(transport.frames[3].opcode, Core.OP.PERCUSSION_NOTE_ON);
  assert.deepEqual(Array.from(transport.frames[3].payload), [38, 111]);

  await client.clearPercussionLane(1);
  assert.equal(transport.frames[4].opcode, Core.OP.CLEAR_PERCUSSION_LANE);
  assert.deepEqual(Array.from(transport.frames[4].payload), [1]);

  const bytes = new Uint8Array(3 + steps.length * Core.PERCUSSION_STEP_BYTES);
  bytes[0] = 1;
  bytes[1] = 8;
  bytes[2] = 4;
  steps.forEach((step, index) => bytes.set(Core.encodePercussionStep(step),
    3 + index * Core.PERCUSSION_STEP_BYTES));
  transport.emitFrame(Core.OP.PERCUSSION_LANE_DATA, 9, bytes);
  assert.equal(lanes.length, 1);
  assert.equal(lanes[0].lane, 1);
  assert.equal(lanes[0].steps[1].tune, 72);
  assert.equal(lanes[0].steps[3].dirt, 96);

  assert.equal(Core.percussionLaneParam(0, Core.LANE.ENABLED), 0x0330);
  assert.equal(Core.percussionParam(1, Core.PERCUSSION_PARAM.TUNE_HZ), 0x0510);
  assert.equal(Core.percussionParam(3, Core.PERCUSSION_PARAM.CHOKE_GROUP),
    0x0539);
  assert.equal(Core.percussionParam(3,
    Core.PERCUSSION_PARAM.INHARMONICITY), 0x053a);
  assert.equal(Core.PERCUSSION_VOICE_COUNT, 4);
  assert.equal(Core.PERCUSSION_MODEL.MODAL, 3);
  assert.throws(() => client.getPercussionLane(4, 0, 4), /percussion lane chunk/);
  assert.throws(() => client.setPercussionSteps(0, 0, []), /percussion lane steps/);
  assert.throws(() => Core.encodePercussionStep({ flags: 0x04 }), /0\.\.3/);
});

test("delay parameters encode stable ids", async () => {
  const transport = mockTransport();
  const client = new Core.DriftClient(transport);
  const entries = [
    [Core.PARAM.DELAY_HARMONIC_SEND, 32767],
    [Core.PARAM.DELAY_TEXTURE_SEND, 12000],
    [Core.PARAM.DELAY_PERCUSSION_SEND, 9000],
    [Core.PARAM.DELAY_TIME_MS, 217],
    [Core.PARAM.DELAY_TAPS, 3],
    [Core.PARAM.DELAY_MODE, Core.DELAY_MODE.MULTITAP],
    [Core.PARAM.DELAY_FEEDBACK, 21000],
    [Core.PARAM.DELAY_DAMPING, 17000],
    [Core.PARAM.DELAY_WET, 18000],
    [Core.PARAM.DELAY_MOD_DEPTH_MS, 7],
    [Core.PARAM.DELAY_MOD_RATE_MILLIHZ, 240],
  ];
  for (const [param, value] of entries) {
    await client.setParam(param, value);
    const frame = transport.frames.at(-1);
    assert.equal(frame.opcode, Core.OP.SET_PARAM);
    const view = payloadView(frame.payload);
    assert.equal(view.getUint16(0, true), param);
    assert.equal(view.getInt32(2, true), value);
  }
  assert.equal(Core.PARAM.DELAY_HARMONIC_SEND, 0x0600);
  assert.equal(Core.PARAM.DELAY_MOD_RATE_MILLIHZ, 0x060a);
  assert.equal(Core.DELAY_MODE.PINGPONG, 0);
  assert.equal(Core.DELAY_MODE.MULTITAP, 1);
});

test("reverb and master parameters encode stable ids", async () => {
  const transport = mockTransport();
  const client = new Core.DriftClient(transport);
  const entries = [
    [Core.PARAM.REVERB_HARMONIC_SEND, 32767],
    [Core.PARAM.REVERB_TEXTURE_SEND, 12000],
    [Core.PARAM.REVERB_PERCUSSION_SEND, 9000],
    [Core.PARAM.REVERB_SIZE, 72],
    [Core.PARAM.REVERB_DAMPING, 15000],
    [Core.PARAM.REVERB_MOD_DEPTH_MS, 4],
    [Core.PARAM.REVERB_MOD_RATE_MILLIHZ, 125],
    [Core.PARAM.REVERB_WET, 17000],
    [Core.PARAM.MASTER_VOLUME, 30000],
  ];
  for (const [param, value] of entries) {
    await client.setParam(param, value);
    const frame = transport.frames.at(-1);
    assert.equal(frame.opcode, Core.OP.SET_PARAM);
    const view = payloadView(frame.payload);
    assert.equal(view.getUint16(0, true), param);
    assert.equal(view.getInt32(2, true), value);
  }
  assert.equal(Core.PARAM.REVERB_HARMONIC_SEND, 0x0800);
  assert.equal(Core.PARAM.REVERB_WET, 0x0807);
  assert.equal(Core.PARAM.MASTER_VOLUME, 0x0900);
  assert.equal(Core.REVERB_STATE_BASE, 576);
  assert.equal(Core.MASTER_STATE_BASE, 616);
  assert.equal(Core.REVERB_FLAGS.ACTIVE, 1);
  assert.equal(Core.MASTER_FLAGS.ACTIVE, 1);

  const defaults = Core.decodeState(Core.statePayload({}));
  assert.equal(defaults.reverbSize, 60);
  assert.equal(defaults.reverbDamping, 14000);
  assert.equal(defaults.reverbModDepthMs, 3);
  assert.equal(defaults.reverbModRateMillihz, 80);
  assert.equal(defaults.reverbWet, 12000);
  assert.equal(defaults.reverbFeedback, 22600);
  assert.equal(defaults.reverbLineSamples, 12288);
  assert.equal(defaults.masterVolume, 32767);
  assert.deepEqual(Array.from(defaults.macros), [64, 64, 64, 64, 64, 64]);
  assert.equal(defaults.modLfoRate[0], 50);
  assert.equal(defaults.modLfoPhase[1], 90);
  assert.equal(defaults.modLfoShape[3], 4);
  assert.equal(defaults.modWalkRate[1], 67);
  assert.equal(defaults.modCcController[0], 16);
  assert.equal(defaults.modSlotSource[0], Core.MOD_SOURCE.NONE);
  assert.equal(defaults.modSlotDestination[0], Core.MOD_DEST.NONE);
});

test("modulation parameters encode stable ids", async () => {
  const transport = mockTransport();
  const client = new Core.DriftClient(transport);
  const entries = [
    [Core.modLfoParam(3, Core.PARAM.MOD_LFO_RATE), 157],
    [Core.modLfoParam(2, Core.PARAM.MOD_LFO_SHAPE), 4],
    [Core.modLfoParam(1, Core.PARAM.MOD_LFO_PHASE), 270],
    [Core.modWalkParam(1, Core.PARAM.MOD_WALK_RATE), 67],
    [Core.modWalkParam(0, Core.PARAM.MOD_WALK_SEED), 0x12345678],
    [Core.modShParam(1), 0x23456789],
    [Core.modCcParam(2), 74],
    [Core.modSlotParam(7, Core.PARAM.MOD_SLOT_SOURCE),
      Core.MOD_SOURCE.CC4],
    [Core.modSlotParam(7, Core.PARAM.MOD_SLOT_DEST),
      Core.MOD_DEST.MASTER_VOLUME],
    [Core.modSlotParam(7, Core.PARAM.MOD_SLOT_AMOUNT), -12000],
    [Core.modSlotParam(7, Core.PARAM.MOD_SLOT_BIPOLAR), 1],
  ];
  for (const [param, value] of entries) {
    await client.setParam(param, value);
    const frame = transport.frames.at(-1);
    assert.equal(frame.opcode, Core.OP.SET_PARAM);
    const view = payloadView(frame.payload);
    assert.equal(view.getUint16(0, true), param);
    assert.equal(view.getInt32(2, true), value);
  }
  assert.equal(Core.modLfoParam(0, Core.PARAM.MOD_LFO_RATE), 0x0a00);
  assert.equal(Core.modWalkParam(0, Core.PARAM.MOD_WALK_RATE), 0x0a40);
  assert.equal(Core.modShParam(0), 0x0a60);
  assert.equal(Core.modCcParam(0), 0x0a80);
  assert.equal(Core.modSlotParam(0, Core.PARAM.MOD_SLOT_SOURCE), 0x0b00);
  assert.equal(Core.modSlotParam(7, Core.PARAM.MOD_SLOT_BIPOLAR), 0x0b73);
  assert.equal(Core.MOD_SOURCE.NONE, 0xff);
  assert.equal(Core.MOD_DEST.NONE, 0xff);
  assert.equal(Core.MOD_SOURCE.COUNT, 20);
  assert.equal(Core.MOD_DEST.COUNT, 14);
  assert.throws(() => Core.modLfoParam(4, 0), /LFO must be/);
  assert.throws(() => Core.modWalkParam(2, 0), /random walk must be/);
  assert.throws(() => Core.modShParam(2), /sample and hold must be/);
  assert.throws(() => Core.modCcParam(4), /MIDI CC source must be/);
  assert.throws(() => Core.modSlotParam(8, 0), /modulation slot must be/);
});

test("performance macros encode stable ids and state", async () => {
  const transport = mockTransport();
  const client = new Core.DriftClient(transport);
  for (let index = 0; index < Core.MACRO_COUNT; index += 1) {
    await client.setParam(Core.macroParam(index), 64 + index);
    const frame = transport.frames.at(-1);
    assert.equal(frame.opcode, Core.OP.SET_PARAM);
    const view = payloadView(frame.payload);
    assert.equal(view.getUint16(0, true), Core.macroParam(index));
    assert.equal(view.getInt32(2, true), 64 + index);
  }
  assert.equal(Core.macroParam(0), 0x0c00);
  assert.equal(Core.macroParam(5), 0x0c50);
  assert.equal(Core.MACRO_COUNT, 6);
  assert.equal(Core.MACRO_NEUTRAL, 64);
  assert.equal(Core.macroPercent(0), 0);
  assert.equal(Core.macroPercent(64), 50);
  assert.equal(Core.macroPercent(127), 100);
  assert.equal(Core.macroToWire(0), 0);
  assert.equal(Core.macroToWire(50), 64);
  assert.equal(Core.macroToWire(100), 127);
  assert.throws(() => Core.macroParam(6), /macro must be/);
  assert.equal(Core.MACRO_NAMES[0], "Density");
  assert.equal(Core.MACRO_NAMES[5], "Chaos");

  const state = sampleState();
  const decoded = Core.decodeState(Core.statePayload(state));
  assert.deepEqual(Array.from(decoded.macros), state.macros);
  const payload = Core.statePayload({ macros: [0, 127, 1, 2, 3, 4] });
  const view = payloadView(payload);
  assert.equal(view.getUint8(Core.MACRO_STATE_BASE), 0);
  assert.equal(view.getUint8(Core.MACRO_STATE_BASE + 1), 127);
});

test("quality profiles encode voice limits and state", async () => {
  const transport = mockTransport();
  const client = new Core.DriftClient(transport);
  await client.setParam(Core.PARAM.QUALITY_PROFILE,
    Core.QUALITY_PROFILE.WIDE_HARMONY);
  let view = payloadView(transport.frames.at(-1).payload);
  assert.equal(view.getUint16(0, true), Core.PARAM.QUALITY_PROFILE);
  assert.equal(view.getInt32(2, true), Core.QUALITY_PROFILE.WIDE_HARMONY);
  await client.setParam(Core.PARAM.HARMONIC_VOICE_LIMIT, 3);
  view = payloadView(transport.frames.at(-1).payload);
  assert.equal(view.getUint16(0, true), Core.PARAM.HARMONIC_VOICE_LIMIT);
  assert.equal(view.getInt32(2, true), 3);

  assert.equal(Core.qualityMaxVoices(Core.QUALITY_PROFILE.BALANCED_SPACE), 2);
  assert.equal(Core.qualityMaxVoices(Core.QUALITY_PROFILE.WIDE_HARMONY), 3);
  assert.equal(Core.qualityVoiceLimit(Core.QUALITY_PROFILE.BALANCED_SPACE, 4), 2);
  assert.equal(Core.qualityVoiceLimit(Core.QUALITY_PROFILE.WIDE_HARMONY, 3), 3);
  assert.equal(Core.qualityVoiceLimit(Core.QUALITY_PROFILE.WIDE_HARMONY, 9), 3);
  assert.equal(Core.qualityProfileName(Core.QUALITY_PROFILE.WIDE_HARMONY),
    "Wide Harmony");

  const state = sampleState({ qualityProfile: 1, harmonicVoiceLimit: 3 });
  const decoded = Core.decodeState(Core.statePayload(state));
  assert.equal(decoded.qualityProfile, 1);
  assert.equal(decoded.harmonicVoiceLimit, 3);
  const payload = Core.statePayload({ qualityProfile: 1,
    harmonicVoiceLimit: 3 });
  view = payloadView(payload);
  assert.equal(view.getUint8(Core.QUALITY_STATE_BASE), 1);
  assert.equal(view.getUint8(Core.QUALITY_STATE_BASE + 1), 3);
});

test("variation parameters encode stable ids", async () => {
  const transport = mockTransport();
  const client = new Core.DriftClient(transport);
  const entries = [
    [Core.PARAM.VARIATION_SELECT, 3],
    [Core.PARAM.VARIATION_MODE, Core.VARIATION_MODE.PROBABILITY],
    [Core.PARAM.VARIATION_PROBABILITY, 64],
    [Core.PARAM.VARIATION_SEED, 0x12345678],
  ];
  for (const [param, value] of entries) {
    await client.setParam(param, value);
    const frame = transport.frames.at(-1);
    assert.equal(frame.opcode, Core.OP.SET_PARAM);
    const view = payloadView(frame.payload);
    assert.equal(view.getUint16(0, true), param);
    assert.equal(view.getInt32(2, true), value);
  }
  assert.equal(Core.PARAM.VARIATION_SELECT, 0x0700);
  assert.equal(Core.PARAM.VARIATION_SEED, 0x0703);
  assert.equal(Core.VARIATION_COUNT, 4);
  assert.equal(Core.VARIATION_MODE.MANUAL, 0);
  assert.equal(Core.VARIATION_MODE.PROBABILITY, 1);
});

test("generative parameters and state expose seed policy", async () => {
  const transport = mockTransport();
  const client = new Core.DriftClient(transport);
  const entries = [
    [Core.PARAM.GENERATIVE_SEED, 0x12345678],
    [Core.PARAM.GENERATIVE_LOCK_MASK, 0x8103],
    [Core.PARAM.GENERATIVE_POLICY, Core.GENERATIVE_POLICY.EVOLVE],
    [Core.PARAM.GENERATIVE_PHRASE_BARS, 8],
    [Core.PARAM.GENERATIVE_DENSITY, 66],
    [Core.PARAM.GENERATIVE_MAX_CHANGE, 5],
    [Core.PARAM.GENERATIVE_FILL, 44],
    [Core.PARAM.GENERATIVE_NOTE_LOW, 40],
    [Core.PARAM.GENERATIVE_NOTE_HIGH, 88],
    [Core.PARAM.GENERATIVE_DEGREES, 0x0ab5],
    [Core.PARAM.GENERATIVE_REGENERATE, 1],
  ];
  for (const [param, value] of entries) {
    await client.setParam(param, value);
    const frame = transport.frames.at(-1);
    assert.equal(frame.opcode, Core.OP.SET_PARAM);
    const view = payloadView(frame.payload);
    assert.equal(view.getUint16(0, true), param);
    assert.equal(view.getInt32(2, true), value);
  }
  const state = sampleState({
    schema: 17,
    generativeSeed: 0x12345678,
    generativeGeneration: 4,
    generativeLockMask: 0x8103,
    generativePolicy: Core.GENERATIVE_POLICY.EVOLVE,
    generativePhraseBars: 8,
    generativeDensity: 66,
    generativeMaxChange: 5,
    generativeFill: 44,
    generativeNoteLow: 40,
    generativeNoteHigh: 88,
    generativeDegrees: 0x0ab5,
  });
  const decoded = Core.decodeState(Core.statePayload(state));
  assert.equal(decoded.generativeSeed, 0x12345678);
  assert.equal(decoded.generativeGeneration, 4);
  assert.equal(decoded.generativeLockMask, 0x8103);
  assert.equal(decoded.generativePolicy, Core.GENERATIVE_POLICY.EVOLVE);
  assert.equal(decoded.generativePhraseBars, 8);
  assert.equal(decoded.generativeDensity, 66);
  assert.equal(decoded.generativeMaxChange, 5);
  assert.equal(decoded.generativeFill, 44);
  assert.equal(decoded.generativeNoteLow, 40);
  assert.equal(decoded.generativeNoteHigh, 88);
  assert.equal(decoded.generativeDegrees, 0x0ab5);
  assert.equal(Core.GENERATIVE_LOCK_GLOBAL, 0x8000);
});

test("scene JSON preserves generative seed policy", async () => {
  const fixture = Core.decodeSceneBinary(
    await loadSceneFixture("scene-default.bin"));
  fixture.schemaMinor = 1;
  fixture.seedPolicy = {
    policy: Core.GENERATIVE_POLICY.EVOLVE,
    lockMask: 0x8103,
    seed: 0x2468ace0,
    generation: 7,
    phraseBars: 8,
    density: 61,
    maxChange: 5,
    fill: 47,
    noteLow: 41,
    noteHigh: 83,
    degrees: 0x0a95,
  };
  const encoded = Core.encodeSceneJson(fixture);
  const decoded = Core.decodeSceneBinary(encoded);
  assert.equal(decoded.schemaMinor, 1);
  for (const key of ["policy", "lockMask", "seed", "generation",
    "phraseBars", "density", "maxChange", "fill", "noteLow", "noteHigh",
    "degrees"]) {
    assert.equal(decoded.seedPolicy[key], fixture.seedPolicy[key]);
  }
  assert.equal(Core.validateSceneJson(decoded), null);
});

test("state frames update diagnostics without polling", () => {
  const transport = mockTransport();
  const states = [];
  const client = new Core.DriftClient(transport, { onState: (state) => states.push(state) });
  transport.emitState(1, sampleState());
  assert.equal(states.length, 1);
  assert.equal(states[0].bpm, 137);
  assert.equal(states[0].clock, 44100 * 65);
  assert.ok(states[0].flags & Core.FLAGS.PLAYING);
  assert.equal(states[0].harmonicNote, 60);
  assert.equal(states[0].harmonicPan, -8192);
  assert.equal(states[0].osc2Coarse, 12);
  assert.equal(states[0].osc2FineCents, -7);
  assert.equal(states[0].pitchBend, 1024);
  assert.equal(states[0].pwmWidth, 20000);
  assert.equal(states[0].filterMode, 1);
  assert.equal(states[0].filterCutoffHz, 4321);
  assert.equal(states[0].filterEnvAmount, -12000);
  assert.equal(states[0].filterEnv, 15000);
  assert.equal(states[0].harmonicMode, 2);
  assert.equal(states[0].harmonicActiveVoices, 3);
  assert.equal(states[0].harmonicVoiceLimit, 3);
  assert.equal(states[0].qualityProfile, 1);
  assert.equal(states[0].harmonicCapacity, 4);
  assert.equal(states[0].harmonicGateVoices, 1);
  assert.equal(states[0].harmonicGlideMs, 2750);
  assert.equal(states[0].osc2Ratio, 3);
  assert.equal(states[0].harmonicDissonanceCents, 42);
  assert.equal(states[0].harmonicRoot, 2);
  assert.equal(states[0].harmonicScale, 4);
  assert.equal(states[0].harmonicQuantize, 1);
  assert.equal(states[0].harmonicRangeLow, 40);
  assert.equal(states[0].harmonicRangeHigh, 88);
  assert.equal(states[0].harmonicUserScale, 0x0ab5);
  assert.equal(states[0].laneEnabled, 1);
  assert.equal(states[0].laneLength, 32);
  assert.equal(states[0].laneDivision, 5);
  assert.equal(states[0].laneDirection, 2);
  assert.equal(states[0].laneStep, 7);
  assert.equal(states[0].laneNotes, 3);
  assert.equal(states[0].textureLevel, 24000);
  assert.equal(states[0].textureWidth, 20000);
  assert.equal(states[0].textureFxSend, 12000);
  assert.equal(states[0].textureColor, 2);
  assert.equal(states[0].textureFilterMode, 1);
  assert.equal(states[0].textureFilterRouting, 1);
  assert.equal(states[0].textureCutoffHz, 2400);
  assert.equal(states[0].textureResonance, 16000);
  assert.equal(states[0].textureDecorrelation, 22000);
  assert.equal(states[0].textureDustDensity, 9000);
  assert.equal(states[0].textureDustLevel, 14000);
  assert.equal(states[0].textureAmDepth, 8000);
  assert.equal(states[0].textureAmRateMillihz, 250);
  assert.equal(states[0].textureFlags, Core.TEXTURE_FLAGS.GATE |
    Core.TEXTURE_FLAGS.ACTIVE);
  assert.deepEqual(Array.from(states[0].textureLaneEnabled), [1, 0]);
  assert.deepEqual(Array.from(states[0].textureLaneLength), [16, 8]);
  assert.deepEqual(Array.from(states[0].textureLaneStep), [3, 1]);
  assert.equal(states[0].percussionTune[0], 55);
  assert.equal(states[0].percussionTune[1], 1800);
  assert.equal(states[0].percussionTune[2], 6500);
  assert.equal(states[0].percussionTune[3], 440);
  assert.equal(states[0].percussionDecay[1], 180);
  assert.equal(states[0].percussionFlags[0] & Core.PERCUSSION_FLAGS.ACTIVE, 1);
  assert.equal(states[0].percussionFlags[2] & Core.PERCUSSION_FLAGS.ACTIVE, 1);
  assert.equal(states[0].percussionNote[1], 38);
  assert.equal(states[0].percussionModel[2], Core.PERCUSSION_MODEL.METAL);
  assert.equal(states[0].percussionChokeGroup[2], 1);
  assert.equal(states[0].percussionInharmonicity[3], 32);
  assert.deepEqual(Array.from(states[0].percussionLaneLength), [16, 8, 16, 4]);
  assert.deepEqual(Array.from(states[0].percussionLaneStep), [2, 1, 0, 3]);
  assert.deepEqual(Array.from(states[0].laneProbability),
    [100, 90, 80, 70, 60, 50, 40, 30]);
  assert.deepEqual(Array.from(states[0].laneRatchet),
    [1, 2, 3, 4, 5, 6, 7, 8]);
  assert.deepEqual(Array.from(states[0].laneMicrotiming),
    [0, -10, 20, -30, 40, -50, 60, -70]);
  assert.deepEqual(Array.from(states[0].laneStateLength),
    [16, 8, 32, 4, 12, 24, 48, 64]);
  assert.equal(states[0].laneSeed[7], 0x89abcdef);
  assert.equal(states[0].laneEuclideanMask[7], 0xfedcba9876543210n);
  assert.equal(states[0].delayHarmonicSend, 12345);
  assert.equal(states[0].delayTextureSend, 23456);
  assert.equal(states[0].delayPercussionSend, 3456);
  assert.equal(states[0].delayTimeMs, 217);
  assert.equal(states[0].delayTaps, 3);
  assert.equal(states[0].delayMode, Core.DELAY_MODE.MULTITAP);
  assert.equal(states[0].delayFeedback, 21000);
  assert.equal(states[0].delayDamping, 9000);
  assert.equal(states[0].delayWet, 18000);
  assert.equal(states[0].delayModDepthMs, 7);
  assert.equal(states[0].delayModRateMillihz, 240);
  assert.equal(states[0].delaySamples, 9569);
  assert.equal(states[0].delayFlags, Core.DELAY_FLAGS.ACTIVE);
  assert.equal(states[0].variationActive, 2);
  assert.equal(states[0].variationRequested, 3);
  assert.equal(states[0].variationMode, Core.VARIATION_MODE.PROBABILITY);
  assert.equal(states[0].variationProbability, 64);
  assert.equal(states[0].variationSeed, 0x12345678);
  assert.equal(states[0].variationDraws, 99);
  assert.equal(states[0].variationSwitches, 7);
  assert.equal(states[0].reverbHarmonicSend, 11000);
  assert.equal(states[0].reverbTextureSend, 12000);
  assert.equal(states[0].reverbPercussionSend, 9000);
  assert.equal(states[0].reverbSize, 72);
  assert.equal(states[0].reverbDamping, 15000);
  assert.equal(states[0].reverbModDepthMs, 4);
  assert.equal(states[0].reverbModRateMillihz, 125);
  assert.equal(states[0].reverbWet, 17000);
  assert.equal(states[0].reverbFeedback, 25120);
  assert.equal(states[0].reverbLineSamples, 12288);
  assert.equal(states[0].reverbFlags, Core.REVERB_FLAGS.ACTIVE);
  assert.equal(states[0].masterVolume, 30000);
  assert.equal(states[0].masterPeak, 21000);
  assert.equal(states[0].masterSaturated, 33);
  assert.equal(states[0].masterFlags, Core.MASTER_FLAGS.ACTIVE);
  assert.equal(states[0].modSourceValue[19], -1900);
  assert.equal(states[0].modLfoRate[3], 157);
  assert.equal(states[0].modLfoPhase[2], 180);
  assert.equal(states[0].modLfoShape[1], 1);
  assert.equal(states[0].modWalkSeed[1], 0x22222222);
  assert.equal(states[0].modShSeed[0], 0x33333333);
  assert.equal(states[0].modCcController[2], 18);
  assert.equal(states[0].modSlotSource[4], 16);
  assert.equal(states[0].modSlotDestination[3], 7);
  assert.equal(states[0].modSlotAmount[1], -2000);
  assert.equal(states[0].modSlotBipolar[1], 1);
  assert.equal(states[0].modDestinationValue[13], -1400);
  assert.deepEqual(Array.from(states[0].macros), [64, 80, 40, 96, 55, 0]);
  assert.equal(Core.STATE_SIZE, 1024);
  assert.equal(Core.MAX_PAYLOAD, 1024);
  assert.equal(Core.VERSION, 23);
  assert.equal(Core.FLAGS.AUTOSTART, 0x40);
  assert.equal(Core.FLAGS.AUTOSTART & states[0].flags, 0x40);
  const controlState = Core.decodeState(Core.statePayload(sampleState({
    controlDropped: 3, controlCoalesced: 5, controlOverflows: 2,
  })));
  assert.equal(controlState.controlDropped, 3);
  assert.equal(controlState.controlCoalesced, 5);
  assert.equal(controlState.controlOverflows, 2);
});

test("state assembler accepts low-MTU chunk counts above 64", () => {
  const transport = mockTransport();
  const states = [];
  new Core.DriftClient(transport, { onState: (state) => states.push(state) });
  const frame = Core.encodeFrame(Core.OP.STATE, 1,
    Core.statePayload(sampleState({ bpm: 191 })));
  const maxData = 8;
  const count = Math.ceil(frame.length / maxData);
  assert.ok(count > 64);
  for (let index = 0; index < count; index += 1) {
    const part = frame.slice(index * maxData, (index + 1) * maxData);
    const chunk = new Uint8Array(4 + part.length);
    chunk[0] = 1;
    chunk[1] = index;
    chunk[2] = count;
    chunk[3] = 0;
    chunk.set(part, 4);
    transport.emitFrame(Core.OP.STATE_CHUNK, index & 0xff, chunk);
  }
  assert.equal(states.length, 1);
  assert.equal(states[0].bpm, 191);
});

test("chunked notifications reassemble out of order and recover", () => {
  const transport = mockTransport();
  const states = [];
  new Core.DriftClient(transport, { onState: (state) => states.push(state) });
  const payload = Core.statePayload(sampleState({ bpm: 180 }));
  const full = Core.encodeFrame(Core.OP.STATE, 9, payload);
  const data = full;
  const size = 40;
  const count = Math.ceil(data.length / size);

  transport.emitFrame(Core.OP.STATE_CHUNK, 1, Uint8Array.from([
    41, 1, count, 0, ...data.slice(size, size * 2),
  ]));
  assert.equal(states.length, 0);
  transport.emitFrame(Core.OP.STATE_CHUNK, 1, Uint8Array.from([
    41, 0, count, 0, ...data.slice(0, size),
  ]));
  for (let index = 2; index < count; index += 1) {
    transport.emitFrame(Core.OP.STATE_CHUNK, 1, Uint8Array.from([
      41, index, count, 0, ...data.slice(size * index, size * (index + 1)),
    ]));
  }
  assert.equal(states.length, 1);
  assert.equal(states[0].bpm, 180);

  transport.emitFrame(Core.OP.STATE_CHUNK, 1, Uint8Array.from([
    42, 0, 2, 0, ...data.slice(0, size),
  ]));
  assert.equal(states.length, 1);
  transport.emitState(2, sampleState({ bpm: 90 }));
  assert.equal(states.length, 2);
  assert.equal(states[1].bpm, 90);
});

test("panic uses a dedicated opcode without stopping transport", async () => {
  const transport = mockTransport();
  const client = new Core.DriftClient(transport);
  await client.panic();
  assert.equal(transport.frames[0].opcode, Core.OP.PANIC);
  assert.equal(transport.frames[0].payload.length, 0);
});

test("diagnostics formatting reports health and faults", () => {
  const state = sampleState({ underruns: 2, queueOverflows: 1, deadline: 3,
    controlDropped: 2, controlCoalesced: 4, controlOverflows: 1 });
  const groups = Core.diagnosticGroups(state);
  const rows = groups.flatMap((group) =>
    group.rows.map((row) => ({ ...row, group: group.title })),
  );
  const byLabel = new Map(rows.map((row) => [row.label, row]));
  assert.equal(byLabel.get("State").value, "Playing");
  assert.equal(byLabel.get("Tempo").value, "137 BPM");
  assert.equal(byLabel.get("Running for").value, "1m 05.0s");
  assert.equal(byLabel.get("Note").value, "C4 (60)");
  assert.equal(byLabel.get("Osc B").value, "Triangle 50%, 3:2 +12 st -7 ct");
  assert.equal(byLabel.get("Dissonance").value, "42 ct");
  assert.equal(byLabel.get("Field").value, "D Minor, quantized");
  assert.equal(byLabel.get("Register").value, "E2..E6");
  assert.equal(byLabel.get("Lane").value, "Enabled");
  assert.equal(byLabel.get("Pattern").value, "8/32");
  assert.equal(byLabel.get("Division").value, "1/16");
  assert.equal(byLabel.get("Direction").value, "Ping-pong");
  assert.equal(byLabel.get("Colour").value, "Brown");
  assert.equal(byLabel.get("Filter").value, "BP parallel");
  assert.equal(byLabel.get("Texture lane 1").value, "on, 4/16");
  assert.equal(byLabel.get("Taps").value, "3");
  assert.equal(byLabel.get("Wet mix").value, "55%");
  assert.equal(byLabel.get("Underruns").value, "2");
  assert.equal(byLabel.get("Underruns").bad, true);
  assert.equal(byLabel.get("Queue overflows").value, "1");
  assert.equal(byLabel.get("Control drops").value, "2");
  assert.equal(byLabel.get("Control drops").bad, true);
  assert.equal(byLabel.get("Control coalesced").value, "4");
  assert.equal(byLabel.get("Control overflows").bad, true);
  assert.equal(byLabel.get("Deadline misses").bad, true);
  assert.equal(byLabel.get("Heap free").value, "195.3 kB");
});

test("reconnect replaces the transport without sending Stop", async () => {
  const first = mockTransport();
  const second = mockTransport();
  const states = [];
  const client = new Core.DriftClient(first, { onState: (state) => states.push(state) });
  first.emitState(1, sampleState());
  client.attach(second);
  await client.requestState();
  await client.play();
  second.emitState(2, sampleState({ beat: 99 }));

  assert.equal(first.frames.some((frame) => frame.opcode === Core.OP.SET_TRANSPORT), false);
  assert.equal(second.frames[0].opcode, Core.OP.GET_STATE);
  assert.equal(second.frames[1].opcode, Core.OP.SET_TRANSPORT);
  assert.deepEqual(Array.from(second.frames[1].payload), [1]);
  assert.equal(states.at(-1).beat, 99);
});

test("tempo and level reject invalid local values", () => {
  const transport = mockTransport();
  const client = new Core.DriftClient(transport);
  assert.throws(() => client.setTempo(301), /tempo must be 30\.\.300/);
  assert.equal(Core.levelPercent(32767), 100);
  assert.equal(Core.levelPercent(0), 0);
  assert.equal(Core.ratioName(3), "3:2");
  assert.equal(Core.scaleName(6), "User");
});

async function loadSceneFixture(name) {
  return new Uint8Array(await readFile(
    path.join(root, "tests", "web", "fixtures", name)));
}

test("CRC-32 and base64 match their reference vectors", () => {
  assert.equal(Core.crc32(Uint8Array.from(Buffer.from("123456789"))),
    0xcbf43926);
  const bytes = Uint8Array.from([0, 1, 2, 253, 254, 255, 42]);
  const text = Core.base64Encode(bytes);
  assert.equal(text, "AAEC/f7/Kg==");
  assert.deepEqual(Array.from(Core.base64Decode(text)), Array.from(bytes));
  assert.throws(() => Core.base64Decode("abc"), /multiple of four/);
});

test("scene binary decodes and re-encodes losslessly", async () => {
  for (const name of ["scene-default.bin", "scene-a.bin"]) {
    const bytes = await loadSceneFixture(name);
    const scene = Core.decodeSceneBinary(bytes);
    assert.equal(scene.format, "DRIFT-scene");
    assert.equal(scene.schema, 1);
    assert.equal(scene.schemaMinor, 0);
    const encoded = Core.encodeSceneJson(JSON.parse(JSON.stringify(scene)));
    assert.equal(encoded.length, bytes.length);
    assert.deepEqual(Array.from(encoded), Array.from(bytes));
    assert.equal(Core.validateSceneJson(scene), null);
  }
});

test("scene JSON reports incompatible versions and invalid values", async () => {
  const scene = Core.decodeSceneBinary(await loadSceneFixture("scene-a.bin"));
  assert.match(Core.validateSceneJson({ ...scene, schema: 2 }),
    /unsupported scene schema 2/);
  assert.match(Core.validateSceneJson({ ...scene, format: "other" }),
    /not a DRIFT scene/);
  const badBpm = JSON.parse(JSON.stringify(scene));
  badBpm.transport.bpm = 500;
  assert.equal(Core.validateSceneJson(badBpm), "invalid scene value: transport.bpm");
  const badNote = JSON.parse(JSON.stringify(scene));
  badNote.variations.banks[0].harmonic[0].steps[0].notes =
    [60, 60, 255, 255];
  assert.match(Core.validateSceneJson(badNote),
    /variations\.banks\[0\]\.harmonic\[0\]\.steps\[0\]\.notes\[1\] duplicate/);
  assert.throws(() => Core.encodeSceneJson(badBpm), /transport\.bpm/);
});

function sceneDevice(transport, fixture, options = {}) {
  transport.active = false;
  transport.received = 0;
  transport.applied = null;
  transport.downloadCalls = 0;
  transport.failChunkAt = options.failChunkAt ?? -1;
  transport.send = async function send(frame) {
    const decoded = Core.decodeFrame(frame);
    assert.ok(decoded, "device received a valid frame");
    this.frames.push(decoded);
    const seq = decoded.seq;
    const payload = decoded.payload;
    const ack = (result, detail = 0) => this.emitFrame(Core.OP.ACK, seq,
      Uint8Array.from([decoded.opcode, result, detail & 0xff,
        (detail >> 8) & 0xff]));
    if (decoded.opcode === Core.OP.GET_SCENE) {
      ack(0);
      return;
    }
    if (decoded.opcode === Core.OP.GET_SCENE_CHUNK) {
      if (this.downloadCalls++ === 0) {
        ack(3);
        return;
      }
      const offset = payloadView(payload).getUint16(0, true);
      const max = payloadView(payload).getUint16(2, true);
      const data = fixture.subarray(offset, Math.min(offset + max,
        fixture.length));
      const reply = new Uint8Array(8 + data.length);
      const view = payloadView(reply);
      view.setUint16(0, fixture.length, true);
      view.setUint32(2, Core.crc32(fixture), true);
      view.setUint16(6, offset, true);
      reply.set(data, 8);
      this.emitFrame(Core.OP.SCENE_DATA, seq, reply);
      return;
    }
    if (decoded.opcode === Core.OP.SCENE_BEGIN) {
      const view = payloadView(payload);
      this.active = true;
      this.total = view.getUint16(0, true);
      this.checksum = view.getUint32(2, true);
      this.received = 0;
      this.data = new Uint8Array(this.total);
      ack(0);
      return;
    }
    if (decoded.opcode === Core.OP.SCENE_CHUNK ||
        decoded.opcode === Core.OP.SCENE_BASE64_CHUNK) {
      const offset = payloadView(payload).getUint16(0, true);
      const chunk = decoded.opcode === Core.OP.SCENE_CHUNK
        ? payload.slice(2)
        : Core.base64Decode(String.fromCharCode(...payload.slice(2)));
      if (!this.active || offset !== this.received) {
        ack(1, 3);
        return;
      }
      if (this.failChunkAt === offset) {
        ack(1, 3);
        return;
      }
      if (offset + chunk.length > this.total) {
        ack(1, 2);
        return;
      }
      this.data.set(chunk, offset);
      this.received += chunk.length;
      ack(0);
      return;
    }
    if (decoded.opcode === Core.OP.SCENE_ABORT) {
      this.active = false;
      ack(0);
      return;
    }
    if (decoded.opcode === Core.OP.SCENE_COMMIT) {
      if (!this.active || this.received !== this.total) {
        ack(1, 2);
        return;
      }
      if (Core.crc32(this.data) !== this.checksum) {
        ack(1, 4);
        return;
      }
      this.applied = this.data.slice();
      this.active = false;
      ack(0);
    }
  };
  return transport;
}

function slotDevice(transport, mask = 0) {
  transport.mask = mask;
  transport.saved = new Set();
  transport.send = async function send(frame) {
    const decoded = Core.decodeFrame(frame);
    assert.ok(decoded, "device received a valid frame");
    this.frames.push(decoded);
    const seq = decoded.seq;
    const payload = decoded.payload;
    const ack = (result, detail = 0) => this.emitFrame(Core.OP.ACK, seq,
      Uint8Array.from([decoded.opcode, result, detail & 0xff,
        (detail >> 8) & 0xff]));
    if (decoded.opcode === Core.OP.SCENE_SLOT_SAVE) {
      this.saved.add(payload[0]);
      this.mask |= 1 << payload[0];
      ack(0);
      return;
    }
    if (decoded.opcode === Core.OP.SCENE_SLOT_LOAD) {
      ack(this.saved.has(payload[0]) ? 0 : 1, 1);
      return;
    }
    if (decoded.opcode === Core.OP.SCENE_FACTORY_LOAD) {
      this.factoryLoaded = payload[0];
      ack(0);
      return;
    }
    if (decoded.opcode === Core.OP.SCENE_FACTORY_COPY) {
      this.factoryCopied = [payload[0], payload[1]];
      this.saved.add(payload[1]);
      this.mask |= 1 << payload[1];
      ack(0);
      return;
    }
    if (decoded.opcode === Core.OP.SCENE_SLOT_INFO) {
      this.emitFrame(Core.OP.SCENE_SLOT_DATA, seq, Uint8Array.of(this.mask));
    }
  };
  return transport;
}

test("scene slot commands save, load and report the occupied mask", async () => {
  const transport = slotDevice(mockTransport());
  const masks = [];
  const client = new Core.DriftClient(transport, {
    onSlotMask: (mask) => masks.push(mask),
  });
  assert.equal(await client.requestSceneSlots(), 0);
  const saved = await client.saveSceneSlot(2);
  assert.equal(saved.result, 0);
  assert.equal(transport.frames[1].opcode, Core.OP.SCENE_SLOT_SAVE);
  assert.deepEqual(Array.from(transport.frames[1].payload), [2]);
  assert.equal(await client.requestSceneSlots(), 0x04);
  assert.deepEqual(masks, [0, 0x04]);
  const loaded = await client.loadSceneSlot(2);
  assert.equal(loaded.result, 0);
  const missing = await client.loadSceneSlot(1);
  assert.equal(missing.result, 1);
  assert.match(Core.sceneSlotAckError(missing).message, /no scene is saved/);
  assert.throws(() => client.saveSceneSlot(8), /scene slot/);
});

test("factory scenes load and copy without touching the user mask", async () => {
  const transport = slotDevice(mockTransport());
  const client = new Core.DriftClient(transport);
  const expectedNames = [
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
  ];
  assert.equal(Core.FACTORY_SCENES.length, 114);
  assert.deepEqual(Array.from(Core.FACTORY_SCENES), expectedNames);
  assert.equal(new Set(Core.FACTORY_SCENES).size, expectedNames.length);
  const expectedGroups = [
    ["Original", 0, 3],
    ["Ambient / Drone", 4, 23],
    ["IDM", 24, 43],
    ["Dub", 44, 53],
    ["Techno", 54, 73],
    ["DnB", 74, 93],
    ["Psy-Trance", 94, 113],
  ];
  const groups = Array.from(Core.FACTORY_SCENE_GROUPS,
    (group) => [group.label, group.first, group.last]);
  assert.deepEqual(groups, expectedGroups);
  const groupedIds = Core.FACTORY_SCENE_GROUPS.flatMap((group) =>
    Array.from({ length: group.last - group.first + 1 },
      (_, offset) => group.first + offset));
  assert.deepEqual(Array.from(groupedIds),
    Array.from({ length: Core.FACTORY_SCENES.length }, (_, index) => index));
  const loaded = await client.loadFactoryScene(113);
  assert.equal(loaded.result, 0);
  assert.equal(transport.factoryLoaded, 113);
  assert.equal(transport.frames[0].opcode, Core.OP.SCENE_FACTORY_LOAD);
  assert.deepEqual(Array.from(transport.frames[0].payload), [113]);
  assert.equal(await client.requestSceneSlots(), 0);
  const copied = await client.copyFactoryScene(113, 5);
  assert.equal(copied.result, 0);
  assert.deepEqual(transport.factoryCopied, [113, 5]);
  assert.equal(transport.frames[2].opcode, Core.OP.SCENE_FACTORY_COPY);
  assert.deepEqual(Array.from(transport.frames[2].payload), [113, 5]);
  assert.equal(await client.requestSceneSlots(), 0x20);
  assert.throws(() => client.loadFactoryScene(114), /factory scene must be 0\.\.113/);
  assert.throws(() => client.copyFactoryScene(114, 0), /factory scene must be 0\.\.113/);
  assert.throws(() => client.copyFactoryScene(113, 8), /scene slot must be 0\.\.7/);
});

test("autostart is a persistent parameter and state flag", async () => {
  const transport = mockTransport();
  const client = new Core.DriftClient(transport);
  await client.setParam(Core.PARAM.AUTOSTART, 0);
  const frame = transport.frames[0];
  assert.equal(frame.opcode, Core.OP.SET_PARAM);
  assert.equal(frame.payload[0] | (frame.payload[1] << 8),
    Core.PARAM.AUTOSTART);
  assert.equal(frame.payload[2] | (frame.payload[3] << 8) |
    (frame.payload[4] << 16) | (frame.payload[5] << 24), 0);
});

test("scene download reassembles chunks and retries while DRIFT is busy",
  async () => {
    const fixture = await loadSceneFixture("scene-a.bin");
    const transport = sceneDevice(mockTransport(), fixture);
    const client = new Core.DriftClient(transport);
    const bytes = await client.downloadScene();
    assert.deepEqual(Array.from(bytes), Array.from(fixture));
    assert.equal(transport.downloadCalls > 1, true);
  });

test("scene download rejects a corrupted stream", async () => {
  const fixture = await loadSceneFixture("scene-a.bin");
  const transport = sceneDevice(mockTransport(), fixture);
  transport.send = async function send(frame) {
    const decoded = Core.decodeFrame(frame);
    if (decoded.opcode === Core.OP.GET_SCENE) {
      this.emitFrame(Core.OP.ACK, decoded.seq,
        Uint8Array.from([decoded.opcode, 0]));
      return;
    }
    const chunk = fixture.subarray(0, 16);
    const reply = new Uint8Array(8 + chunk.length);
    const view = payloadView(reply);
    view.setUint16(0, fixture.length, true);
    view.setUint32(2, Core.crc32(fixture), true);
    view.setUint16(6, 32, true);
    reply.set(chunk, 8);
    this.emitFrame(Core.OP.SCENE_DATA, decoded.seq, reply);
  };
  const client = new Core.DriftClient(transport);
  await assert.rejects(client.downloadScene(), /instead of 0/);
});

test("binary scene upload applies exactly and recovers mid-transfer",
  async () => {
    const fixture = await loadSceneFixture("scene-a.bin");
    const transport = sceneDevice(mockTransport(), fixture, {
      failChunkAt: 480,
    });
    const client = new Core.DriftClient(transport);
    await assert.rejects(client.uploadScene(fixture), /out of order/);
    assert.equal(transport.applied, null);
    transport.failChunkAt = -1;
    await client.uploadScene(fixture);
    assert.deepEqual(Array.from(transport.applied), Array.from(fixture));
  });

test("scene upload completes cleanly after reconnecting", async () => {
  const fixture = await loadSceneFixture("scene-a.bin");
  const first = sceneDevice(mockTransport(), fixture, { failChunkAt: 160 });
  const client = new Core.DriftClient(first);
  await assert.rejects(client.uploadScene(fixture), /out of order/);
  assert.equal(first.applied, null);
  assert.equal(first.active, false);
  const second = sceneDevice(mockTransport(), fixture);
  client.attach(second);
  await client.uploadScene(fixture);
  assert.deepEqual(Array.from(second.applied), Array.from(fixture));
});

test("serial scene upload uses base64 chunks", async () => {
  const fixture = await loadSceneFixture("scene-default.bin");
  const transport = mockTransport();
  transport.kind = "serial";
  transport.maxSceneChunk = 384;
  sceneDevice(transport, fixture);
  const client = new Core.DriftClient(transport);
  await client.uploadScene(fixture);
  assert.deepEqual(Array.from(transport.applied), Array.from(fixture));
  assert.equal(transport.frames.some((frame) =>
    frame.opcode === Core.OP.SCENE_BASE64_CHUNK), true);
  assert.equal(transport.frames.some((frame) =>
    frame.opcode === Core.OP.SCENE_CHUNK), false);
});
