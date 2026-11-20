// Protocol constants, frame encoding/decoding and the streaming frame
// decoder. No DOM, no control-transport dependency.
import { crc8 } from "./crc.js";

export const VERSION = 23;
export const MAGIC_0 = 0xa5;
export const MAGIC_1 = 0x5a;
export const MAX_PAYLOAD = 1024;

export const OP = Object.freeze({
  HELLO: 0x01,
  GET_STATE: 0x02,
  SET_TRANSPORT: 0x10,
  SET_PARAM: 0x11,
  NOTE_ON: 0x12,
  NOTE_OFF: 0x13,
  ALL_NOTES_OFF: 0x14,
  PITCH_BEND: 0x15,
  GET_LANE: 0x16,
  SET_LANE_STEPS: 0x17,
  CLEAR_LANE: 0x18,
  GET_TEXTURE_LANE: 0x19,
  SET_TEXTURE_STEPS: 0x1a,
  CLEAR_TEXTURE_LANE: 0x1b,
  GET_PERCUSSION_LANE: 0x1c,
  SET_PERCUSSION_STEPS: 0x1d,
  CLEAR_PERCUSSION_LANE: 0x1e,
  PERCUSSION_NOTE_ON: 0x1f,
  SCENE_SAVE: 0x20,
  SCENE_RECALL: 0x21,
  GET_SCENE: 0x22,
  GET_SCENE_CHUNK: 0x23,
  SCENE_BEGIN: 0x24,
  SCENE_CHUNK: 0x25,
  SCENE_COMMIT: 0x26,
  SCENE_ABORT: 0x27,
  SCENE_BASE64_CHUNK: 0x28,
  SCENE_SLOT_SAVE: 0x29,
  SCENE_SLOT_LOAD: 0x2a,
  SCENE_SLOT_INFO: 0x2b,
  PANIC: 0x2e,
  SCENE_FACTORY_LOAD: 0x2c,
  SCENE_FACTORY_COPY: 0x2d,
  HELLO_REPLY: 0x80,
  ACK: 0x81,
  STATE: 0x82,
  STATE_CHUNK: 0x83,
  LANE_DATA: 0x84,
  TEXTURE_LANE_DATA: 0x85,
  PERCUSSION_LANE_DATA: 0x86,
  SCENE_DATA: 0x87,
  SCENE_SLOT_DATA: 0x88,
});

export const SERVICE = "44524946-5403-4a11-8a2b-445249465403";
export const COMMAND = "44524946-5404-4a11-8a2b-445249465403";
export const STATE = "44524946-5405-4a11-8a2b-445249465403";

export function encodeFrame(opcode, seq, payload = new Uint8Array(0)) {
  const body = payload instanceof Uint8Array ? payload : Uint8Array.from(payload);
  if (body.length > MAX_PAYLOAD) {
    throw new RangeError("payload too large");
  }
  const frame = new Uint8Array(body.length + 8);
  frame[0] = MAGIC_0;
  frame[1] = MAGIC_1;
  frame[2] = VERSION;
  frame[3] = opcode;
  frame[4] = seq & 0xff;
  frame[5] = body.length & 0xff;
  frame[6] = (body.length >> 8) & 0xff;
  frame.set(body, 7);
  frame[frame.length - 1] = crc8(frame.subarray(2, frame.length - 1));
  return frame;
}

export function decodeFrame(bytes) {
  if (!bytes || bytes.length < 8 || bytes[0] !== MAGIC_0 || bytes[1] !== MAGIC_1 || bytes[2] !== VERSION) {
    return null;
  }
  const length = bytes[5] | (bytes[6] << 8);
  if (length > MAX_PAYLOAD || bytes.length !== length + 8) {
    return null;
  }
  if (crc8(bytes.subarray(2, bytes.length - 1)) !== bytes[bytes.length - 1]) {
    return null;
  }
  return {
    opcode: bytes[3],
    seq: bytes[4],
    payload: bytes.slice(7, bytes.length - 1),
  };
}

export class FrameDecoder {
  /**
   * @param {{ onError?: (message: string) => void } | ((message: string) => void)} [options]
   *   Optional sink for the first undecodable frame in each push() call. The
   *   decoder still resynchronises exactly as before; reporting is only a
   *   diagnostic aid and never changes which frames are delivered.
   */
  constructor(options = {}) {
    this.buffer = [];
    this.onError = typeof options === "function"
      ? options
      : (typeof options?.onError === "function" ? options.onError : null);
  }

  reset() {
    this.buffer.length = 0;
  }

  report(message) {
    if (this.onError) {
      this.onError(message);
    }
  }

  push(input) {
    const bytes = input instanceof Uint8Array ? input : Uint8Array.from(input);
    const frames = [];
    let reported = false;
    const reportFirst = (message) => {
      if (!reported) {
        reported = true;
        this.report(message);
      }
    };
    for (const value of bytes) {
      this.buffer.push(value);
      const dropped = this.trim();
      if (dropped > 0) {
        reportFirst(`Dropped ${dropped} byte${dropped === 1 ? "" : "s"} ` +
          "that did not start a DRIFT frame");
      }
      if (this.buffer.length < 2) {
        continue;
      }
      if (this.buffer[0] !== MAGIC_0 || this.buffer[1] !== MAGIC_1) {
        this.buffer.shift();
        reportFirst("Dropped a frame with an invalid start marker");
        continue;
      }
      if (this.buffer.length >= 3 && this.buffer[2] !== VERSION) {
        const received = this.buffer[2];
        this.buffer.shift();
        reportFirst(`Dropped a frame for protocol version ${received}; ` +
          `this build uses ${VERSION}`);
        continue;
      }
      if (this.buffer.length < 7) {
        continue;
      }
      const length = this.buffer[5] | (this.buffer[6] << 8);
      if (length > MAX_PAYLOAD) {
        this.buffer.shift();
        reportFirst(`Dropped a frame with declared length ${length}; ` +
          `the limit is ${MAX_PAYLOAD} bytes`);
        continue;
      }
      const expected = length + 8;
      if (this.buffer.length < expected) {
        continue;
      }
      const candidate = Uint8Array.from(this.buffer.slice(0, expected));
      const frame = decodeFrame(candidate);
      if (frame) {
        frames.push(frame);
        this.buffer.splice(0, expected);
      } else {
        const opcode = this.buffer[3];
        this.buffer.shift();
        reportFirst(`Dropped a frame with a CRC error ` +
          `(opcode 0x${opcode.toString(16).padStart(2, "0")})`);
      }
    }
    return frames;
  }

  trim() {
    let dropped = 0;
    while (this.buffer.length > 0 && this.buffer[0] !== MAGIC_0) {
      this.buffer.shift();
      dropped += 1;
    }
    return dropped;
  }
}
