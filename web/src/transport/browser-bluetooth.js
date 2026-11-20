// Browser Bluetooth control transport.
//
// The adapter owns the Web Bluetooth device chooser, GATT connection,
// notification subscription and serialised write-with-response path. It is
// deliberately unaware of the application: link loss is reported through
// onDisconnect and never rendered here.
import { COMMAND, SERVICE, STATE } from "../core/protocol.js";
import {
  MAX_SCENE_CHUNK,
  TRANSPORT_KIND,
} from "./contract.js";

const deviceHandles = new WeakMap();
const handlesById = new Map();
let unnamedDevice = 0;

function deviceInfo(device) {
  const id = typeof device.id === "string" && device.id
    ? device.id
    : `bluetooth-${unnamedDevice += 1}`;
  const name = typeof device.name === "string" && device.name
    ? device.name
    : "DRIFT";
  const info = Object.freeze({ id, name });
  deviceHandles.set(info, device);
  handlesById.set(id, device);
  return info;
}

function isCancelled(error) {
  return Boolean(error) && (
    error.name === "NotFoundError" ||
    error.name === "AbortError" ||
    /cancel/i.test(String(error.message || ""))
  );
}

export class BrowserBluetoothAdapter {
  constructor(bluetooth) {
    this.kind = TRANSPORT_KIND.BLUETOOTH;
    this.maxSceneChunk = MAX_SCENE_CHUNK.bluetooth;
    this.bluetooth = bluetooth || null;
    this.device = null;
    this.server = null;
    this.command = null;
    this.state = null;
    this.receiver = null;
    this.onDisconnect = null;
    this.writeQueue = null;
    this.manualDisconnect = false;
    this.disconnectNotified = false;
    this.gattDisconnected = () => this.handleGattDisconnected();
    this.notificationHandler = null;
  }

  setReceiver(receiver) {
    this.receiver = receiver;
  }

  async pickDevice() {
    if (!this.bluetooth || typeof this.bluetooth.requestDevice !== "function") {
      throw new Error("Web Bluetooth is not available");
    }
    let device;
    try {
      device = await this.bluetooth.requestDevice({
        filters: [{ services: [SERVICE] }],
        optionalServices: [SERVICE],
      });
    } catch (error) {
      if (isCancelled(error)) {
        return null;
      }
      throw error;
    }
    if (!device) {
      return null;
    }
    return deviceInfo(device);
  }

  resolveDevice(existing) {
    if (!existing) {
      if (this.device) {
        return this.device;
      }
      throw new Error("Bluetooth device has not been selected");
    }
    const handle = deviceHandles.get(existing) ||
      (existing.id ? handlesById.get(existing.id) : null);
    if (!handle) {
      throw new Error("Bluetooth device is not available; select it again");
    }
    return handle;
  }

  async connect(existing) {
    if (!this.bluetooth) {
      throw new Error("Web Bluetooth is not available");
    }
    this.device = this.resolveDevice(existing);
    this.manualDisconnect = false;
    this.disconnectNotified = false;
    this.device.addEventListener(
      "gattserverdisconnected",
      this.gattDisconnected,
    );
    this.server = await this.device.gatt.connect();
    const service = await this.server.getPrimaryService(SERVICE);
    this.command = await service.getCharacteristic(COMMAND);
    this.state = await service.getCharacteristic(STATE);
    await this.state.startNotifications();
    this.notificationHandler = (event) => {
      const value = event.target.value;
      const bytes = new Uint8Array(
        value.buffer,
        value.byteOffset,
        value.byteLength,
      );
      this.deliver(bytes);
    };
    this.state.addEventListener(
      "characteristicvaluechanged",
      this.notificationHandler,
    );
  }

  deliver(bytes) {
    if (this.receiver) {
      this.receiver(bytes);
    }
  }

  async initialize() {
    if (!this.command) {
      throw new Error("Bluetooth characteristic is not ready");
    }
    const hello = await this.command.readValue();
    this.deliver(
      new Uint8Array(hello.buffer, hello.byteOffset, hello.byteLength),
    );
  }

  writeFrame(frame) {
    if (!this.command) {
      return Promise.reject(
        new Error("Bluetooth characteristic is not ready"));
    }
    return this.command.writeValueWithResponse
      ? this.command.writeValueWithResponse(frame)
      : this.command.writeValue(frame);
  }

  send(frame) {
    const previous = this.writeQueue;
    const write = previous
      ? previous.then(() => this.writeFrame(frame))
      : this.writeFrame(frame);
    let releaseQueue;
    const gate = new Promise((resolve) => {
      releaseQueue = resolve;
    });
    this.writeQueue = gate;
    const settle = () => {
      releaseQueue();
      if (this.writeQueue === gate) {
        this.writeQueue = null;
      }
    };
    write.then(settle, settle);
    return write;
  }

  handleGattDisconnected() {
    if (this.manualDisconnect || this.disconnectNotified) {
      return;
    }
    this.disconnectNotified = true;
    this.releaseHandles();
    if (this.onDisconnect) {
      this.onDisconnect();
    }
  }

  releaseHandles() {
    if (this.device) {
      this.device.removeEventListener(
        "gattserverdisconnected",
        this.gattDisconnected,
      );
    }
    if (this.state && this.notificationHandler) {
      this.state.removeEventListener(
        "characteristicvaluechanged",
        this.notificationHandler,
      );
    }
    this.server = null;
    this.command = null;
    this.state = null;
    this.notificationHandler = null;
    this.writeQueue = null;
  }

  async disconnect() {
    this.manualDisconnect = true;
    this.disconnectNotified = true;
    if (this.state) {
      try {
        await this.state.stopNotifications();
      } catch (error) {
        // The link may already be gone; disconnect still has to finish.
      }
    }
    if (this.device && this.device.gatt && this.device.gatt.connected) {
      this.device.gatt.disconnect();
    }
    this.releaseHandles();
  }
}

export function createBrowserBluetoothAdapter(bluetooth) {
  return new BrowserBluetoothAdapter(bluetooth);
}
