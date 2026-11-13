import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import path from "node:path";
import test from "node:test";
import vm from "node:vm";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
const root = path.resolve(here, "..", "..");

async function loadCore() {
  const html = await readFile(path.join(root, "web", "index.html"), "utf8");
  const match = html.match(/<script id="drift-core">([\s\S]*?)<\/script>/);
  assert.ok(match, "inline DriftCore script must exist");
  const context = { console };
  vm.createContext(context);
  vm.runInContext(match[1], context);
  assert.ok(context.DriftCore, "DriftCore must be exported");
  return context.DriftCore;
}

const Core = await loadCore();

function sampleState(overrides = {}) {
  return {
    schema: 8,
    bpm: 137,
    level: 20000,
    flags: Core.FLAGS.PLAYING | Core.FLAGS.BLE_CONNECTED,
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
    harmonicActiveVoices: 2,
    harmonicCapacity: 2,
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
  assert.equal(states[0].harmonicActiveVoices, 2);
  assert.equal(states[0].harmonicCapacity, 2);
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

test("diagnostics formatting reports health and faults", () => {
  const state = sampleState({ underruns: 2, queueOverflows: 1, deadline: 3 });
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
  assert.equal(byLabel.get("Underruns").value, "2");
  assert.equal(byLabel.get("Underruns").bad, true);
  assert.equal(byLabel.get("Queue overflows").value, "1");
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
