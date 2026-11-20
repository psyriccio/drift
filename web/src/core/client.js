// Protocol client. It drives an injected control transport through the
// ControlTransport contract but does not import any transport module.
import { MAX_PAYLOAD, OP, FrameDecoder, encodeFrame } from "./protocol.js";
import {
  PERCUSSION_LANE_COUNT,
  PERCUSSION_MAX_CHUNK,
  PERCUSSION_MAX_STEPS,
  PERCUSSION_STEP_BYTES,
  LANE_COUNT,
  LANE_MAX_CHUNK,
  LANE_MAX_STEPS,
  LANE_STEP_BYTES,
  PARAM,
  TEXTURE_LANE_COUNT,
  TEXTURE_MAX_CHUNK,
  TEXTURE_MAX_STEPS,
  TEXTURE_STEP_BYTES,
  laneParam,
  percussionLaneParam,
  percussionParam,
  textureLaneParam,
} from "./parameters.js";
import { SCENE_HEADER_SIZE, SCENE_MAX_BYTES, SCENE_SLOT_COUNT, FACTORY_SCENES } from "./scene.js";
import { base64Encode, sceneAckError, sceneSlotAckError, sleep } from "./scene-transfer.js";
import { crc32 } from "./crc.js";
import { StateAssembler, decodeState } from "./state.js";
import {
  decodeLaneStep,
  decodePercussionStep,
  decodeTextureStep,
  encodeLaneStep,
  encodePercussionStep,
  encodeTextureStep,
} from "./steps.js";

export class DriftClient {
  constructor(transport, handlers = {}) {
    this.transport = null;
    this.decoder = new FrameDecoder({
      onError: (message) => this.reportDecodeError(message),
    });
    this.assembler = new StateAssembler();
    this.seq = 1;
    this.handlers = handlers;
    this.pending = new Map();
    this.attach(transport);
  }

  attach(transport) {
    if (this.transport && this.transport !== transport && this.transport.setReceiver) {
      this.transport.setReceiver(null);
    }
    this.transport = transport;
    this.decoder.reset();
    this.assembler.reset();
    this.cancelPending("transport changed");
    if (transport) {
      transport.setReceiver((bytes) => this.receive(bytes));
    }
  }

  cancelPending(reason) {
    for (const entry of this.pending.values()) {
      entry.reject(new Error(reason));
    }
    this.pending.clear();
  }

  registerPending(seq, timeoutMs = 6000) {
    const entry = { resolve: null, reject: null, timer: null };
    const promise = new Promise((resolve, reject) => {
      entry.resolve = resolve;
      entry.reject = reject;
    });
    if (typeof setTimeout === "function" && timeoutMs > 0) {
      entry.timer = setTimeout(() => {
        if (this.pending.get(seq) === entry) {
          this.pending.delete(seq);
        }
        entry.reject(new Error("DRIFT did not answer in time"));
      }, timeoutMs);
      if (entry.timer && entry.timer.unref) {
        entry.timer.unref();
      }
    }
    this.pending.set(seq, entry);
    return { promise, entry };
  }

  settlePending(seq, value) {
    const entry = this.pending.get(seq);
    if (!entry) {
      return false;
    }
    this.pending.delete(seq);
    if (entry.timer) {
      clearTimeout(entry.timer);
    }
    entry.resolve(value);
    return true;
  }

  rejectPending(seq, error) {
    const entry = this.pending.get(seq);
    if (!entry) {
      return false;
    }
    this.pending.delete(seq);
    if (entry.timer) {
      clearTimeout(entry.timer);
    }
    entry.reject(error);
    return true;
  }

  async request(seq, frame) {
    const { promise } = this.registerPending(seq);
    try {
      await this.send(frame);
    } catch (error) {
      this.rejectPending(seq, error);
    }
    return promise;
  }

  async sendAndWaitAck(opcode, payload = null, timeoutMs = 6000) {
    const seq = this.nextSeq();
    const frame = encodeFrame(opcode, seq,
      payload === null ? new Uint8Array(0) : payload);
    const outcome = await this.request(seq, frame);
    if (!outcome.ack) {
      throw new Error("unexpected scene reply");
    }
    return outcome.ack;
  }

  nextSeq() {
    const value = this.seq;
    this.seq = this.seq >= 255 ? 1 : this.seq + 1;
    return value;
  }

  async send(frame) {
    if (!this.transport) {
      throw new Error("not connected");
    }
    await this.transport.send(frame);
  }

  receive(bytes) {
    for (const frame of this.decoder.push(bytes)) {
      this.handleFrame(frame);
    }
  }

  reportDecodeError(message) {
    if (typeof this.handlers.onDecodeError === "function") {
      this.handlers.onDecodeError(message);
    }
  }

  handleFrame(frame) {
    if (frame.opcode === OP.STATE) {
      const state = decodeState(frame.payload);
      if (state && this.handlers.onState) {
        this.handlers.onState(state);
      }
      return;
    }
    if (frame.opcode === OP.STATE_CHUNK) {
      const state = this.assembler.push(frame.payload);
      if (state && this.handlers.onState) {
        this.handlers.onState(state);
      }
      return;
    }
    if (frame.opcode === OP.HELLO_REPLY) {
      const payload = frame.payload;
      if (payload.length >= 12 && this.handlers.onHello) {
        const view = new DataView(payload.buffer, payload.byteOffset, payload.byteLength);
        this.handlers.onHello({
          protocolMin: view.getUint16(0, true),
          protocolMax: view.getUint16(2, true),
          major: view.getUint16(4, true),
          minor: view.getUint16(6, true),
          patch: view.getUint16(8, true),
          maxPayload: view.getUint16(10, true),
        });
      }
      return;
    }
    if (frame.opcode === OP.LANE_DATA) {
      const lane = this.decodeLaneData(frame.payload);
      if (lane && this.handlers.onLane) {
        this.handlers.onLane(lane);
      }
      return;
    }
    if (frame.opcode === OP.TEXTURE_LANE_DATA) {
      const lane = this.decodeTextureLaneData(frame.payload);
      if (lane && this.handlers.onTextureLane) {
        this.handlers.onTextureLane(lane);
      }
      return;
    }
    if (frame.opcode === OP.PERCUSSION_LANE_DATA) {
      const lane = this.decodePercussionLaneData(frame.payload);
      if (lane && this.handlers.onPercussionLane) {
        this.handlers.onPercussionLane(lane);
      }
      return;
    }
    if (frame.opcode === OP.SCENE_DATA) {
      const payload = frame.payload;
      if (payload.length >= 8) {
        const view = new DataView(payload.buffer, payload.byteOffset,
          payload.byteLength);
        this.settlePending(frame.seq, {
          scene: {
            total: view.getUint16(0, true),
            crc: view.getUint32(2, true),
            offset: view.getUint16(6, true),
            data: payload.slice(8),
          },
        });
      }
      return;
    }
    if (frame.opcode === OP.SCENE_SLOT_DATA) {
      if (frame.payload.length >= 1) {
        const mask = frame.payload[0];
        this.settlePending(frame.seq, { slotMask: mask });
        if (this.handlers.onSlotMask) {
          this.handlers.onSlotMask(mask);
        }
      }
      return;
    }
    if (frame.opcode === OP.ACK) {
      const payload = frame.payload;
      if (payload.length < 2) {
        return;
      }
      const ack = {
        opcode: payload[0],
        result: payload[1],
        detail: payload.length >= 4 ? payload[2] | (payload[3] << 8) : 0,
      };
      this.settlePending(frame.seq, { ack });
      if (this.handlers.onAck) {
        this.handlers.onAck(ack);
      }
    }
  }

  hello() {
    return this.send(encodeFrame(OP.HELLO, this.nextSeq()));
  }

  requestState() {
    return this.send(encodeFrame(OP.GET_STATE, this.nextSeq()));
  }

  play() {
    return this.send(encodeFrame(OP.SET_TRANSPORT, this.nextSeq(), Uint8Array.of(1)));
  }

  stop() {
    return this.send(encodeFrame(OP.SET_TRANSPORT, this.nextSeq(), Uint8Array.of(0)));
  }

  saveScene() {
    return this.send(encodeFrame(OP.SCENE_SAVE, this.nextSeq()));
  }

  recallScene() {
    return this.send(encodeFrame(OP.SCENE_RECALL, this.nextSeq()));
  }

  saveSceneSlot(slot) {
    const index = Math.round(Number(slot));
    if (!Number.isFinite(index) || index < 0 || index >= SCENE_SLOT_COUNT) {
      throw new RangeError(`scene slot must be 0..${SCENE_SLOT_COUNT - 1}`);
    }
    return this.sendAndWaitAck(OP.SCENE_SLOT_SAVE, Uint8Array.of(index));
  }

  loadSceneSlot(slot) {
    const index = Math.round(Number(slot));
    if (!Number.isFinite(index) || index < 0 || index >= SCENE_SLOT_COUNT) {
      throw new RangeError(`scene slot must be 0..${SCENE_SLOT_COUNT - 1}`);
    }
    return this.sendAndWaitAck(OP.SCENE_SLOT_LOAD, Uint8Array.of(index));
  }

  loadFactoryScene(factory) {
    const index = Math.round(Number(factory));
    if (!Number.isFinite(index) || index < 0 ||
        index >= FACTORY_SCENES.length) {
      throw new RangeError(`factory scene must be 0..${FACTORY_SCENES.length - 1}`);
    }
    return this.sendAndWaitAck(OP.SCENE_FACTORY_LOAD, Uint8Array.of(index));
  }

  copyFactoryScene(factory, slot) {
    const index = Math.round(Number(factory));
    const target = Math.round(Number(slot));
    if (!Number.isFinite(index) || index < 0 ||
        index >= FACTORY_SCENES.length) {
      throw new RangeError(`factory scene must be 0..${FACTORY_SCENES.length - 1}`);
    }
    if (!Number.isFinite(target) || target < 0 ||
        target >= SCENE_SLOT_COUNT) {
      throw new RangeError(`scene slot must be 0..${SCENE_SLOT_COUNT - 1}`);
    }
    return this.sendAndWaitAck(OP.SCENE_FACTORY_COPY,
      Uint8Array.of(index, target));
  }

  async requestSceneSlots() {
    const seq = this.nextSeq();
    const outcome = await this.request(seq,
      encodeFrame(OP.SCENE_SLOT_INFO, seq));
    if (Number.isInteger(outcome.slotMask)) {
      return outcome.slotMask;
    }
    if (outcome.ack) {
      throw sceneSlotAckError(outcome.ack);
    }
    throw new Error("unexpected scene slot reply");
  }

  sceneChunkSize() {
    const size = this.transport && Number(this.transport.maxSceneChunk);
    if (!Number.isFinite(size) || size < 1) {
      return 160;
    }
    return Math.min(size, MAX_PAYLOAD - 8);
  }

  async downloadScene(options = {}) {
    const onProgress = typeof options.onProgress === "function"
      ? options.onProgress
      : null;
    const start = await this.sendAndWaitAck(OP.GET_SCENE);
    if (start.result !== 0) {
      throw sceneAckError(start);
    }
    const chunkSize = this.sceneChunkSize();
    let buffer = null;
    let total = 0;
    let checksum = 0;
    let offset = 0;
    let busyRetries = 0;
    while (offset < (buffer ? total : 1)) {
      const seq = this.nextSeq();
      const request = new Uint8Array(4);
      const view = new DataView(request.buffer);
      view.setUint16(0, offset, true);
      view.setUint16(2, chunkSize, true);
      let outcome;
      try {
        outcome = await this.request(seq,
          encodeFrame(OP.GET_SCENE_CHUNK, seq, request));
      } catch (error) {
        throw error;
      }
      if (outcome.ack) {
        if (outcome.ack.result === 3 && busyRetries < 100) {
          busyRetries += 1;
          await sleep(50);
          continue;
        }
        throw sceneAckError(outcome.ack);
      }
      if (!outcome.scene) {
        throw new Error("unexpected scene download reply");
      }
      const chunk = outcome.scene;
      if (!buffer) {
        total = chunk.total;
        checksum = chunk.crc;
        if (total < 1 || total > SCENE_MAX_BYTES) {
          throw new Error(`scene download reported ${total} bytes`);
        }
        buffer = new Uint8Array(total);
      }
      if (chunk.offset !== offset) {
        throw new Error(
          `scene chunk arrived at ${chunk.offset} instead of ${offset}`);
      }
      if (chunk.data.length === 0) {
        throw new Error("scene chunk is empty");
      }
      buffer.set(chunk.data, offset);
      offset += chunk.data.length;
      busyRetries = 0;
      if (onProgress) {
        try {
          onProgress(offset, total);
        } catch (ignored) {
          // Progress reporting must never break the transfer.
        }
      }
    }
    if (crc32(buffer) !== checksum) {
      throw new Error("downloaded scene failed its end-to-end checksum");
    }
    return buffer;
  }

  async uploadScene(bytes, options = {}) {
    const onProgress = typeof options.onProgress === "function"
      ? options.onProgress
      : null;
    const data = bytes instanceof Uint8Array ? bytes : Uint8Array.from(bytes);
    if (data.length < SCENE_HEADER_SIZE || data.length > SCENE_MAX_BYTES) {
      throw new Error(`scene must be ${SCENE_HEADER_SIZE}..` +
        `${SCENE_MAX_BYTES} bytes`);
    }
    const checksum = crc32(data);
    const serial = this.transport && this.transport.kind === "serial";
    const chunkSize = serial ? 384 : this.sceneChunkSize();
    try {
      const begin = new Uint8Array(6);
      const beginView = new DataView(begin.buffer);
      beginView.setUint16(0, data.length, true);
      beginView.setUint32(2, checksum, true);
      const beginAck = await this.sendAndWaitAck(OP.SCENE_BEGIN, begin);
      if (beginAck.result !== 0) {
        throw sceneAckError(beginAck);
      }
      for (let offset = 0; offset < data.length; offset += chunkSize) {
        const end = Math.min(offset + chunkSize, data.length);
        const chunk = data.subarray(offset, end);
        let frame;
        let opcode;
        if (serial) {
          const text = base64Encode(chunk);
          const payload = new Uint8Array(2 + text.length);
          const view = new DataView(payload.buffer);
          view.setUint16(0, offset, true);
          for (let i = 0; i < text.length; i += 1) {
            payload[2 + i] = text.charCodeAt(i);
          }
          opcode = OP.SCENE_BASE64_CHUNK;
          frame = payload;
        } else {
          const payload = new Uint8Array(2 + chunk.length);
          const view = new DataView(payload.buffer);
          view.setUint16(0, offset, true);
          payload.set(chunk, 2);
          opcode = OP.SCENE_CHUNK;
          frame = payload;
        }
        const ack = await this.sendAndWaitAck(opcode, frame);
        if (ack.result !== 0) {
          throw sceneAckError(ack);
        }
        if (onProgress) {
          try {
            onProgress(end, data.length);
          } catch (ignored) {
            // Progress reporting must never break the transfer.
          }
        }
      }
      const commit = await this.sendAndWaitAck(OP.SCENE_COMMIT);
      if (commit.result !== 0) {
        throw sceneAckError(commit);
      }
      return true;
    } catch (error) {
      try {
        await this.sendAndWaitAck(OP.SCENE_ABORT);
      } catch (ignored) {
        // the link may already be gone
      }
      throw error;
    }
  }

  setTempo(bpm) {
    const value = Math.round(Number(bpm));
    if (!Number.isFinite(value) || value < 30 || value > 300) {
      throw new RangeError("tempo must be 30..300");
    }
    const payload = new Uint8Array(6);
    const view = new DataView(payload.buffer);
    view.setUint16(0, PARAM.TEMPO, true);
    view.setInt32(2, value, true);
    return this.send(encodeFrame(OP.SET_PARAM, this.nextSeq(), payload));
  }

  setLevelPercent(percent) {
    const value = Math.max(0, Math.min(100, Number(percent)));
    const q15 = Math.round((value * 32767) / 100);
    const payload = new Uint8Array(6);
    const view = new DataView(payload.buffer);
    view.setUint16(0, PARAM.METRONOME_LEVEL, true);
    view.setInt32(2, q15, true);
    return this.send(encodeFrame(OP.SET_PARAM, this.nextSeq(), payload));
  }

  setTone(enabled) {
    const payload = new Uint8Array(6);
    const view = new DataView(payload.buffer);
    view.setUint16(0, PARAM.TONE_ENABLE, true);
    view.setInt32(2, enabled ? 1 : 0, true);
    return this.send(encodeFrame(OP.SET_PARAM, this.nextSeq(), payload));
  }

  decodeTextureLaneData(payload) {
    if (!payload || payload.length < 9) {
      return null;
    }
    const lane = payload[0];
    const start = payload[1];
    const count = payload[2];
    if (lane >= TEXTURE_LANE_COUNT || count < 1 ||
        count > TEXTURE_MAX_CHUNK ||
        start + count > TEXTURE_MAX_STEPS ||
        payload.length !== 3 + count * TEXTURE_STEP_BYTES) {
      return null;
    }
    const steps = [];
    for (let index = 0; index < count; index += 1) {
      steps.push(decodeTextureStep(payload,
                                  3 + index * TEXTURE_STEP_BYTES));
    }
    return { lane, start, count, steps };
  }

  decodePercussionLaneData(payload) {
    if (!payload || payload.length < 9) {
      return null;
    }
    const lane = payload[0];
    const start = payload[1];
    const count = payload[2];
    if (lane >= PERCUSSION_LANE_COUNT || count < 1 ||
        count > PERCUSSION_MAX_CHUNK ||
        start + count > PERCUSSION_MAX_STEPS ||
        payload.length !== 3 + count * PERCUSSION_STEP_BYTES) {
      return null;
    }
    const steps = [];
    for (let index = 0; index < count; index += 1) {
      steps.push(decodePercussionStep(payload,
                                      3 + index * PERCUSSION_STEP_BYTES));
    }
    return { lane, start, count, steps };
  }

  decodeLaneData(payload) {
    if (!payload || payload.length < 9) {
      return null;
    }
    const lane = payload[0];
    const start = payload[1];
    const count = payload[2];
    if (lane >= LANE_COUNT || count < 1 || count > LANE_MAX_CHUNK ||
        start + count > LANE_MAX_STEPS ||
        payload.length !== 3 + count * LANE_STEP_BYTES) {
      return null;
    }
    const steps = [];
    for (let index = 0; index < count; index += 1) {
      const offset = 3 + index * LANE_STEP_BYTES;
      steps.push(decodeLaneStep(payload, offset));
    }
    return { lane, start, count, steps };
  }

  setLaneSetting(lane, field, value) {
    return this.setParam(laneParam(lane, field), value);
  }

  getLane(lane = 0, start = 0, count = 16) {
    const l = Math.round(Number(lane));
    const s = Math.round(Number(start));
    const c = Math.round(Number(count));
    if (!Number.isInteger(l) || l < 0 || l >= LANE_COUNT ||
        !Number.isInteger(s) || s < 0 || !Number.isInteger(c) ||
        c < 1 || c > LANE_MAX_CHUNK || s + c > LANE_MAX_STEPS) {
      throw new RangeError("invalid lane chunk");
    }
    return this.send(encodeFrame(OP.GET_LANE, this.nextSeq(),
      Uint8Array.of(l, s, c)));
  }

  setLaneSteps(lane, start, steps) {
    const l = Math.round(Number(lane));
    const s = Math.round(Number(start));
    if (!Number.isInteger(l) || l < 0 || l >= LANE_COUNT ||
        !Number.isInteger(s) || s < 0 || !Array.isArray(steps) ||
        steps.length < 1 || steps.length > LANE_MAX_CHUNK ||
        s + steps.length > LANE_MAX_STEPS) {
      throw new RangeError("invalid lane steps");
    }
    const payload = new Uint8Array(3 + steps.length * LANE_STEP_BYTES);
    payload[0] = l;
    payload[1] = s;
    payload[2] = steps.length;
    for (let index = 0; index < steps.length; index += 1) {
      payload.set(encodeLaneStep(steps[index]), 3 + index * LANE_STEP_BYTES);
    }
    return this.send(encodeFrame(OP.SET_LANE_STEPS, this.nextSeq(), payload));
  }

  clearLane(lane = 0) {
    const l = Math.round(Number(lane));
    if (!Number.isInteger(l) || l < 0 || l >= LANE_COUNT) {
      throw new RangeError("lane must be 0..7");
    }
    return this.send(encodeFrame(OP.CLEAR_LANE, this.nextSeq(), Uint8Array.of(l)));
  }

  setTextureLaneSetting(lane, field, value) {
    return this.setParam(textureLaneParam(lane, field), value);
  }

  getTextureLane(lane = 0, start = 0, count = 16) {
    const l = Math.round(Number(lane));
    const s = Math.round(Number(start));
    const c = Math.round(Number(count));
    if (!Number.isInteger(l) || l < 0 || l >= TEXTURE_LANE_COUNT ||
        !Number.isInteger(s) || s < 0 || !Number.isInteger(c) ||
        c < 1 || c > TEXTURE_MAX_CHUNK || s + c > TEXTURE_MAX_STEPS) {
      throw new RangeError("invalid texture lane chunk");
    }
    return this.send(encodeFrame(OP.GET_TEXTURE_LANE, this.nextSeq(),
      Uint8Array.of(l, s, c)));
  }

  setTextureSteps(lane, start, steps) {
    const l = Math.round(Number(lane));
    const s = Math.round(Number(start));
    if (!Number.isInteger(l) || l < 0 || l >= TEXTURE_LANE_COUNT ||
        !Number.isInteger(s) || s < 0 || !Array.isArray(steps) ||
        steps.length < 1 || steps.length > TEXTURE_MAX_CHUNK ||
        s + steps.length > TEXTURE_MAX_STEPS) {
      throw new RangeError("invalid texture lane steps");
    }
    const payload = new Uint8Array(3 + steps.length * TEXTURE_STEP_BYTES);
    payload[0] = l;
    payload[1] = s;
    payload[2] = steps.length;
    for (let index = 0; index < steps.length; index += 1) {
      payload.set(encodeTextureStep(steps[index]),
                  3 + index * TEXTURE_STEP_BYTES);
    }
    return this.send(encodeFrame(OP.SET_TEXTURE_STEPS, this.nextSeq(), payload));
  }

  clearTextureLane(lane = 0) {
    const l = Math.round(Number(lane));
    if (!Number.isInteger(l) || l < 0 || l >= TEXTURE_LANE_COUNT) {
      throw new RangeError("texture lane must be 0..1");
    }
    return this.send(encodeFrame(OP.CLEAR_TEXTURE_LANE, this.nextSeq(),
      Uint8Array.of(l)));
  }

  setPercussionLaneSetting(lane, field, value) {
    return this.setParam(percussionLaneParam(lane, field), value);
  }

  setPercussionParam(voice, field, value) {
    return this.setParam(percussionParam(voice, field), value);
  }

  getPercussionLane(lane = 0, start = 0, count = 16) {
    const l = Math.round(Number(lane));
    const s = Math.round(Number(start));
    const c = Math.round(Number(count));
    if (!Number.isInteger(l) || l < 0 || l >= PERCUSSION_LANE_COUNT ||
        !Number.isInteger(s) || s < 0 || !Number.isInteger(c) ||
        c < 1 || c > PERCUSSION_MAX_CHUNK || s + c > PERCUSSION_MAX_STEPS) {
      throw new RangeError("invalid percussion lane chunk");
    }
    return this.send(encodeFrame(OP.GET_PERCUSSION_LANE, this.nextSeq(),
      Uint8Array.of(l, s, c)));
  }

  setPercussionSteps(lane, start, steps) {
    const l = Math.round(Number(lane));
    const s = Math.round(Number(start));
    if (!Number.isInteger(l) || l < 0 || l >= PERCUSSION_LANE_COUNT ||
        !Number.isInteger(s) || s < 0 || !Array.isArray(steps) ||
        steps.length < 1 || steps.length > PERCUSSION_MAX_CHUNK ||
        s + steps.length > PERCUSSION_MAX_STEPS) {
      throw new RangeError("invalid percussion lane steps");
    }
    const payload = new Uint8Array(3 + steps.length * PERCUSSION_STEP_BYTES);
    payload[0] = l;
    payload[1] = s;
    payload[2] = steps.length;
    for (let index = 0; index < steps.length; index += 1) {
      payload.set(encodePercussionStep(steps[index]),
                  3 + index * PERCUSSION_STEP_BYTES);
    }
    return this.send(encodeFrame(OP.SET_PERCUSSION_STEPS, this.nextSeq(), payload));
  }

  clearPercussionLane(lane = 0) {
    const l = Math.round(Number(lane));
    if (!Number.isInteger(l) || l < 0 || l >= PERCUSSION_LANE_COUNT) {
      throw new RangeError("percussion lane must be 0..3");
    }
    return this.send(encodeFrame(OP.CLEAR_PERCUSSION_LANE, this.nextSeq(),
      Uint8Array.of(l)));
  }

  percussionNoteOn(note, velocity = 100) {
    const n = Math.round(Number(note));
    const v = Math.round(Number(velocity));
    if (!Number.isInteger(n) || n < 0 || n > 127 ||
        !Number.isInteger(v) || v < 1 || v > 127) {
      throw new RangeError("percussion note and velocity must be 0..127");
    }
    return this.send(encodeFrame(OP.PERCUSSION_NOTE_ON, this.nextSeq(),
      Uint8Array.of(n, v)));
  }

  setParam(param, value) {
    const payload = new Uint8Array(6);
    const view = new DataView(payload.buffer);
    view.setUint16(0, param, true);
    view.setInt32(2, Math.round(Number(value)), true);
    return this.send(encodeFrame(OP.SET_PARAM, this.nextSeq(), payload));
  }

  noteOn(note, velocity = 100) {
    const n = Math.round(Number(note));
    const v = Math.round(Number(velocity));
    if (!Number.isFinite(n) || n < 0 || n > 127 || !Number.isFinite(v) || v < 0 || v > 127) {
      throw new RangeError("note and velocity must be 0..127");
    }
    return this.send(encodeFrame(OP.NOTE_ON, this.nextSeq(), Uint8Array.of(n, v)));
  }

  noteOff(note) {
    const n = Math.round(Number(note));
    if (!Number.isFinite(n) || n < 0 || n > 127) {
      throw new RangeError("note must be 0..127");
    }
    return this.send(encodeFrame(OP.NOTE_OFF, this.nextSeq(), Uint8Array.of(n)));
  }

  allNotesOff() {
    return this.send(encodeFrame(OP.ALL_NOTES_OFF, this.nextSeq()));
  }

  panic() {
    return this.send(encodeFrame(OP.PANIC, this.nextSeq()));
  }

  pitchBend(value) {
    const bend = Math.max(-8192, Math.min(8191, Math.round(Number(value) || 0)));
    const payload = new Uint8Array(2);
    new DataView(payload.buffer).setInt16(0, bend, true);
    return this.send(encodeFrame(OP.PITCH_BEND, this.nextSeq(), payload));
  }
}
