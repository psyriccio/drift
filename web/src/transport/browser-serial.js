// Browser Serial control transport.
//
// Serial keeps the original 115200-baud port, read loop and 384-byte Scene
// chunk. It owns no UI: a link drop is reported once through onDisconnect.
import {
  MAX_SCENE_CHUNK,
  TRANSPORT_KIND,
} from "./contract.js";

const portHandles = new WeakMap();
const portsById = new Map();
let nextPort = 0;

function portInfo(port) {
  const id = `serial-${nextPort += 1}`;
  const info = Object.freeze({ id, name: "Serial port" });
  portHandles.set(info, port);
  portsById.set(id, port);
  return info;
}

function isCancelled(error) {
  return Boolean(error) && (
    error.name === "NotFoundError" ||
    error.name === "AbortError" ||
    /cancel/i.test(String(error.message || ""))
  );
}

export class BrowserSerialAdapter {
  constructor(serial) {
    this.kind = TRANSPORT_KIND.SERIAL;
    this.maxSceneChunk = MAX_SCENE_CHUNK.serial;
    this.serial = serial || null;
    this.port = null;
    this.reader = null;
    this.writer = null;
    this.receiver = null;
    this.onDisconnect = null;
    this.closed = false;
    this.disconnectNotified = false;
  }

  setReceiver(receiver) {
    this.receiver = receiver;
  }

  async pickDevice() {
    if (!this.serial || typeof this.serial.requestPort !== "function") {
      throw new Error("Web Serial is not available");
    }
    let port;
    try {
      port = await this.serial.requestPort();
    } catch (error) {
      if (isCancelled(error)) {
        return null;
      }
      throw error;
    }
    if (!port) {
      return null;
    }
    return portInfo(port);
  }

  resolvePort(existing) {
    if (!existing) {
      if (this.port) {
        return this.port;
      }
      throw new Error("Serial port has not been selected");
    }
    const handle = portHandles.get(existing) ||
      (existing.id ? portsById.get(existing.id) : null);
    if (!handle) {
      throw new Error("Serial port is not available; select it again");
    }
    return handle;
  }

  async connect(existing) {
    if (!this.serial) {
      throw new Error("Web Serial is not available");
    }
    this.port = this.resolvePort(existing);
    await this.port.open({ baudRate: 115200 });
    this.writer = this.port.writable.getWriter();
    this.closed = false;
    this.disconnectNotified = false;
    this.readLoop();
  }

  // Serial has no HELLO characteristic to read; the application keeps asking
  // for HELLO through the ordinary client command path, exactly as before.
  async initialize() {}

  async readLoop() {
    while (!this.closed && this.port && this.port.readable) {
      const reader = this.port.readable.getReader();
      this.reader = reader;
      try {
        for (;;) {
          const { value, done } = await reader.read();
          if (done) {
            break;
          }
          if (value && this.receiver) {
            this.receiver(value);
          }
        }
      } catch (error) {
        // A closed link is normal during disconnect; anything else falls
        // through to the single onDisconnect notification below.
      } finally {
        reader.releaseLock();
      }
    }
    if (!this.closed) {
      this.notifyDisconnect();
    }
  }

  notifyDisconnect() {
    if (this.disconnectNotified) {
      return;
    }
    this.disconnectNotified = true;
    if (this.onDisconnect) {
      this.onDisconnect();
    }
  }

  async send(frame) {
    if (!this.writer) {
      throw new Error("Serial writer is not ready");
    }
    await this.writer.write(frame);
  }

  async disconnect() {
    this.closed = true;
    if (this.reader) {
      try {
        await this.reader.cancel();
      } catch (error) {
        // The reader may already be closed by the platform.
      }
    }
    if (this.writer) {
      try {
        this.writer.releaseLock();
      } catch (error) {
        // Releasing an already-released writer is harmless.
      }
      this.writer = null;
    }
    if (this.port) {
      try {
        await this.port.close();
      } catch (error) {
        // Closing an already-closed port is harmless.
      }
    }
    this.reader = null;
  }
}

export function createBrowserSerialAdapter(serial) {
  return new BrowserSerialAdapter(serial);
}
