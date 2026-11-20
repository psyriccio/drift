// Scene transfer helpers: base64 for the Serial chunk path, command error
// mapping and the small retry delay used while the instrument is busy.

export const BASE64_ALPHABET =
  "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

export function base64Encode(bytes) {
  let text = "";
  for (let i = 0; i < bytes.length; i += 3) {
    const a = bytes[i];
    const b = i + 1 < bytes.length ? bytes[i + 1] : 0;
    const c = i + 2 < bytes.length ? bytes[i + 2] : 0;
    const value = (a << 16) | (b << 8) | c;
    text += BASE64_ALPHABET[(value >> 18) & 0x3f];
    text += BASE64_ALPHABET[(value >> 12) & 0x3f];
    text += i + 1 < bytes.length ? BASE64_ALPHABET[(value >> 6) & 0x3f] : "=";
    text += i + 2 < bytes.length ? BASE64_ALPHABET[value & 0x3f] : "=";
  }
  return text;
}

export function base64Decode(text) {
  if (typeof text !== "string" || text.length % 4 !== 0) {
    throw new Error("base64 text must be a multiple of four characters");
  }
  let padding = 0;
  if (text.endsWith("==")) {
    padding = 2;
  } else if (text.endsWith("=")) {
    padding = 1;
  }
  const out = new Uint8Array((text.length / 4) * 3 - padding);
  let written = 0;
  for (let i = 0; i < text.length; i += 4) {
    const values = [0, 1, 2, 3].map((offset) => {
      const char = text[i + offset];
      if (char === "=") {
        return 0;
      }
      const value = BASE64_ALPHABET.indexOf(char);
      if (value < 0) {
        throw new Error(`invalid base64 character at ${i + offset}`);
      }
      return value;
    });
    const value =
      (values[0] << 18) | (values[1] << 12) | (values[2] << 6) | values[3];
    if (written < out.length) {
      out[written++] = (value >> 16) & 0xff;
    }
    if (written < out.length) {
      out[written++] = (value >> 8) & 0xff;
    }
    if (written < out.length) {
      out[written++] = value & 0xff;
    }
  }
  return out;
}

export function sleep(milliseconds) {
  return new Promise((resolve) => {
    if (typeof setTimeout !== "function") {
      resolve();
      return;
    }
    const timer = setTimeout(resolve, milliseconds);
    if (timer && timer.unref) {
      timer.unref();
    }
  });
}

export const SCENE_ERROR_MESSAGES = Object.freeze({
  1: "scene transfer is not active",
  2: "scene length does not match",
  3: "scene chunk arrived out of order",
  4: "scene checksum does not match",
  5: "scene format is malformed",
  6: "scene version is not supported by this firmware",
  7: "scene contains invalid values",
});

export function sceneAckError(ack) {
  if (ack && ack.detail && SCENE_ERROR_MESSAGES[ack.detail]) {
    return new Error(SCENE_ERROR_MESSAGES[ack.detail]);
  }
  if (ack && ack.result === 3) {
    return new Error("DRIFT is busy");
  }
  return new Error(`scene command rejected (result ${ack ? ack.result : "?"})`);
}

export const SCENE_SLOT_ERROR_MESSAGES = Object.freeze({
  1: "no scene is saved in this slot",
  2: "scene storage failed",
  4: "stored scene checksum does not match",
  5: "stored scene format is malformed",
  6: "stored scene version is not supported by this firmware",
  7: "invalid scene slot",
});

export function sceneSlotAckError(ack) {
  if (ack && ack.detail && SCENE_SLOT_ERROR_MESSAGES[ack.detail]) {
    return new Error(SCENE_SLOT_ERROR_MESSAGES[ack.detail]);
  }
  if (ack && ack.result === 3) {
    return new Error("DRIFT scene storage is busy");
  }
  return new Error(
    `scene slot command rejected (result ${ack ? ack.result : "?"})`);
}
