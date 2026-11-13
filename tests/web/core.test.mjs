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
    schema: 4,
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
  const mode = payloadView(transport.frames[transport.frames.length - 2].payload);
  assert.equal(mode.getUint16(0, true), Core.PARAM.HARMONIC_MODE);
  assert.equal(mode.getInt32(2, true), 2);
  const glide = payloadView(transport.frames[transport.frames.length - 1].payload);
  assert.equal(glide.getUint16(0, true), Core.PARAM.HARMONIC_GLIDE_MS);
  assert.equal(glide.getInt32(2, true), 2750);
  assert.equal(cutoff.getInt32(2, true), 4321);

  assert.throws(() => client.noteOn(128, 1), /note and velocity/);
  assert.throws(() => client.noteOff(-1), /note must be 0\.\.127/);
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
  assert.equal(byLabel.get("Osc B").value, "Triangle 50%, +12 st -7 ct");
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
});
