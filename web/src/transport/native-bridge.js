// Native Bluetooth control transport.
//
// The adapter is a minimal Tauri v2 client: it talks to
// `globalThis.__TAURI_INTERNALS__` directly so the frontend stays free of
// runtime dependencies. It implements the same ControlTransport contract as
// the browser adapter, but every protocol byte crosses the IPC boundary as raw
// binary, never as a JSON array.
import { COMMAND, SERVICE, STATE } from "../core/protocol.js";
import {
  MAX_SCENE_CHUNK,
  TRANSPORT_KIND,
} from "./contract.js";

/** Event emitted once when an established link drops unexpectedly. */
export const DISCONNECTED_EVENT = "ble-disconnected";

/** How long the scan listens before the first match is offered. */
const SCAN_TIMEOUT_MS = 5000;

/** Upper bound for the HELLO frame, so a stalled bridge cannot hang connect. */
const HELLO_TIMEOUT_MS = 5000;

const BRIDGE_UNAVAILABLE =
  "The native Bluetooth bridge is not available in this build";
const LINK_NOT_READY =
  "Bluetooth link is not ready; connect to a DRIFT instrument first";

/** Android's webview IPC cannot carry a raw invoke body. */
function isAndroidScope(scope) {
  const userAgent = scope && scope.navigator && scope.navigator.userAgent;
  return /Android/i.test(String(userAgent ?? ""));
}

function bytesToBase64(bytes) {
  let binary = "";
  const chunk = 0x8000;
  for (let index = 0; index < bytes.length; index += chunk) {
    binary += String.fromCharCode(...bytes.subarray(index, index + chunk));
  }
  return btoa(binary);
}

/** Key used by Tauri when a value is serialised for the IPC boundary. */
const SERIALIZE_TO_IPC_FN = "__TAURI_TO_IPC_KEY__";

function asError(error, fallback) {
  if (error instanceof Error) {
    return error;
  }
  const message = typeof error === "string" && error.trim()
    ? error
    : fallback;
  return new Error(message);
}

function bridgeReady(bridge) {
  return Boolean(
    bridge &&
    typeof bridge.invoke === "function" &&
    typeof bridge.transformCallback === "function",
  );
}

function toBytes(message) {
  if (message instanceof Uint8Array) {
    return message;
  }
  if (message instanceof ArrayBuffer) {
    return new Uint8Array(message);
  }
  if (ArrayBuffer.isView(message)) {
    return new Uint8Array(
      message.buffer,
      message.byteOffset,
      message.byteLength,
    );
  }
  throw new Error(
    "The native Bluetooth bridge delivered a frame that was not binary",
  );
}

function frameBytes(frame) {
  if (frame instanceof Uint8Array) {
    return frame;
  }
  if (frame instanceof ArrayBuffer) {
    return new Uint8Array(frame);
  }
  if (ArrayBuffer.isView(frame)) {
    return new Uint8Array(frame.buffer, frame.byteOffset, frame.byteLength);
  }
  throw new Error("A DRIFT frame must be a Uint8Array or ArrayBuffer");
}

function toDeviceInfo(value) {
  if (!value || typeof value !== "object") {
    return null;
  }
  const id = typeof value.id === "string" ? value.id.trim() : "";
  if (!id) {
    return null;
  }
  const name = typeof value.name === "string" && value.name.trim()
    ? value.name
    : "DRIFT instrument";
  const info = { id, name };
  if (typeof value.rssi === "number" && Number.isFinite(value.rssi)) {
    info.rssi = value.rssi;
  }
  return Object.freeze(info);
}

// Faithful copy of the `@tauri-apps/api` Channel wire shape: Rust addresses
// messages by callback id and preserves order with a per-channel index.
class Channel {
  constructor(onmessage, bridge) {
    this.bridge = bridge;
    this.onmessage = onmessage || (() => {});
    this.nextMessageIndex = 0;
    this.pendingMessages = [];
    this.messageEndIndex = undefined;
    this.id = bridge.transformCallback((rawMessage) => {
      this.handle(rawMessage);
    });
  }

  handle(rawMessage) {
    const index = rawMessage.index;
    if ("end" in rawMessage) {
      if (index === this.nextMessageIndex) {
        this.cleanupCallback();
      } else {
        this.messageEndIndex = index;
      }
      return;
    }
    const message = rawMessage.message;
    if (index === this.nextMessageIndex) {
      this.deliver(message);
      this.nextMessageIndex += 1;
      while (this.nextMessageIndex in this.pendingMessages) {
        const pending = this.pendingMessages[this.nextMessageIndex];
        this.deliver(pending);
        delete this.pendingMessages[this.nextMessageIndex];
        this.nextMessageIndex += 1;
      }
      if (this.nextMessageIndex === this.messageEndIndex) {
        this.cleanupCallback();
      }
    } else {
      this.pendingMessages[index] = message;
    }
  }

  deliver(message) {
    try {
      this.onmessage(message);
    } catch (error) {
      // A throwing receiver must not stall later frames; report it the way an
      // uncaught callback error would be reported.
      queueMicrotask(() => {
        throw error;
      });
    }
  }

  cleanupCallback() {
    if (typeof this.bridge.unregisterCallback === "function") {
      this.bridge.unregisterCallback(this.id);
    }
  }

  [SERIALIZE_TO_IPC_FN]() {
    return `__CHANNEL__:${this.id}`;
  }

  toJSON() {
    return this[SERIALIZE_TO_IPC_FN]();
  }
}

export class NativeBluetoothAdapter {
  constructor(bridge = globalThis.__TAURI_INTERNALS__, options = {}) {
    this.kind = TRANSPORT_KIND.BLUETOOTH;
    this.maxSceneChunk = MAX_SCENE_CHUNK.bluetooth;
    this.bridge = bridge || null;
    this.android = options.android ?? isAndroidScope(globalThis);
    this.device = null;
    this.channel = null;
    this.receiver = null;
    this.onDisconnect = null;
    this.writeQueue = null;
    this.manualDisconnect = false;
    this.disconnectNotified = false;
    this.active = false;
    this.connected = false;
    this.initialized = false;
    this.helloDelivered = false;
    this.pendingFrames = [];
    this.frameWaiter = null;
    this.listener = null;
  }

  setReceiver(receiver) {
    this.receiver = receiver;
  }

  requireBridge() {
    if (!bridgeReady(this.bridge)) {
      throw new Error(BRIDGE_UNAVAILABLE);
    }
  }

  invoke(command, args) {
    const bridge = this.bridge;
    if (!bridgeReady(bridge)) {
      return Promise.reject(new Error(BRIDGE_UNAVAILABLE));
    }
    try {
      return Promise.resolve(bridge.invoke(command, args));
    } catch (error) {
      return Promise.reject(asError(error, "The native Bluetooth command failed"));
    }
  }

  /**
   * Scan for every instrument advertising the DRIFT service.
   *
   * The Rust backend filters by service before returning, so this adapter must
   * not add or relax that filter. It only discards entries that cannot form a
   * usable DeviceInfo and de-duplicates repeated advertisements.
   *
   * @returns {Promise<Array<{ id: string, name: string, rssi?: number }>>}
   */
  async scanDevices() {
    this.requireBridge();
    let found;
    try {
      found = await this.invoke("ble_scan", {
        service: SERVICE,
        timeoutMs: SCAN_TIMEOUT_MS,
      });
    } catch (error) {
      throw asError(error, "Could not scan for DRIFT instruments");
    }
    if (!Array.isArray(found)) {
      throw new Error("The native Bluetooth scan returned an unexpected response");
    }
    const devices = [];
    const seen = new Set();
    for (const entry of found) {
      const info = toDeviceInfo(entry);
      if (!info || seen.has(info.id)) {
        continue;
      }
      seen.add(info.id);
      devices.push(info);
    }
    return Object.freeze(devices);
  }

  async pickDevice() {
    const devices = await this.scanDevices();
    return devices.length > 0 ? devices[0] : null;
  }

  async listenForDisconnect() {
    if (this.listener) {
      return;
    }
    const callbackId = this.bridge.transformCallback((event) => {
      this.handleNativeDisconnect(event);
    });
    const eventId = await this.invoke("plugin:event|listen", {
      event: DISCONNECTED_EVENT,
      target: { kind: "Any" },
      handler: callbackId,
    });
    this.listener = { eventId, callbackId };
  }

  async unlistenForDisconnect() {
    const listener = this.listener;
    this.listener = null;
    if (!listener || !bridgeReady(this.bridge)) {
      return;
    }
    const internals = typeof globalThis === "undefined"
      ? null
      : globalThis.__TAURI_EVENT_PLUGIN_INTERNALS__;
    if (internals && typeof internals.unregisterListener === "function") {
      try {
        internals.unregisterListener(DISCONNECTED_EVENT, listener.eventId);
      } catch (error) {
        // The backend listener is removed below even if the local callback is
        // already gone.
      }
    }
    try {
      await this.invoke("plugin:event|unlisten", {
        event: DISCONNECTED_EVENT,
        eventId: listener.eventId,
      });
    } catch (error) {
      // The link may already be gone; local state is released regardless.
    }
  }

  async connect(existing) {
    this.requireBridge();
    if (existing && (typeof existing.id !== "string" || !existing.id.trim())) {
      throw new Error(
        "The selected DRIFT instrument is not available; scan again",
      );
    }
    if (this.active || this.channel) {
      await this.disconnect();
    }

    this.manualDisconnect = false;
    this.disconnectNotified = false;
    this.active = true;
    this.connected = false;
    this.initialized = false;
    this.helloDelivered = false;
    this.pendingFrames = [];
    this.writeQueue = null;

    const channel = new Channel((message) => {
      this.handleInbound(message);
    }, this.bridge);
    this.channel = channel;

    try {
      await this.listenForDisconnect();
    } catch (error) {
      this.releaseLink();
      throw asError(error, "Could not watch the DRIFT Bluetooth link");
    }

    if (this.disconnectNotified) {
      this.releaseLink();
      await this.unlistenForDisconnect();
      throw new Error(
        "The Bluetooth link dropped while connecting to the DRIFT instrument",
      );
    }

    const args = {
      service: SERVICE,
      command: COMMAND,
      stateUuid: STATE,
      onBytes: channel,
    };
    if (existing) {
      args.deviceId = existing.id;
    }

    let chosen;
    try {
      chosen = await this.invoke("ble_connect", args);
    } catch (error) {
      this.releaseLink();
      await this.unlistenForDisconnect();
      throw asError(error, "Could not connect to the DRIFT instrument");
    }

    if (this.disconnectNotified || !this.active) {
      this.releaseLink();
      await this.unlistenForDisconnect();
      throw new Error(
        "The Bluetooth link dropped while connecting to the DRIFT instrument",
      );
    }

    this.device = toDeviceInfo(chosen) || this.device || existing || null;
    this.connected = true;
  }

  handleInbound(message) {
    if (this.manualDisconnect || this.disconnectNotified) {
      return;
    }
    const bytes = toBytes(message);
    if (!this.initialized) {
      if (this.frameWaiter) {
        const waiter = this.frameWaiter;
        this.frameWaiter = null;
        clearTimeout(waiter.timer);
        waiter.resolve(bytes);
        return;
      }
      this.pendingFrames.push(bytes);
      return;
    }
    this.deliver(bytes);
  }

  deliver(bytes) {
    if (this.receiver) {
      this.receiver(bytes);
    }
  }

  waitForHello() {
    if (this.pendingFrames.length > 0) {
      return Promise.resolve(this.pendingFrames.shift());
    }
    return new Promise((resolve, reject) => {
      const timer = setTimeout(() => {
        if (this.frameWaiter && this.frameWaiter.timer === timer) {
          this.frameWaiter = null;
          reject(new Error("The DRIFT hello frame did not arrive"));
        }
      }, HELLO_TIMEOUT_MS);
      if (typeof timer.unref === "function") {
        timer.unref();
      }
      this.frameWaiter = { resolve, reject, timer };
    });
  }

  async initialize() {
    if (!this.active || !this.channel || !bridgeReady(this.bridge)) {
      throw new Error(LINK_NOT_READY);
    }
    if (this.helloDelivered) {
      return;
    }
    // The Rust bridge sends HELLO on the inbound channel before the first
    // State notification, and often before `ble_connect` resolves. Waiting
    // here turns that early arrival into the same single delivery the browser
    // adapter performs when it reads the command characteristic.
    const hello = await this.waitForHello();
    if (!this.active || this.disconnectNotified) {
      throw new Error("The Bluetooth link dropped before the hello frame");
    }
    this.helloDelivered = true;
    this.initialized = true;
    this.deliver(hello);
    const queued = this.pendingFrames;
    this.pendingFrames = [];
    for (const frame of queued) {
      this.deliver(frame);
    }
  }

  writeFrame(frame, channel) {
    if (!this.active || !this.connected || this.channel !== channel) {
      return Promise.reject(new Error(LINK_NOT_READY));
    }
    const args = this.android ? { frame: bytesToBase64(frame) } : frame;
    return this.invoke("ble_send", args);
  }

  send(frame) {
    if (!this.active || !this.connected || !this.channel) {
      return Promise.reject(new Error(LINK_NOT_READY));
    }
    let payload;
    try {
      payload = frameBytes(frame);
    } catch (error) {
      return Promise.reject(error);
    }
    // A frame belongs to the link that was open when it was queued. A stale
    // queued write must not leak onto a later reconnect.
    const channel = this.channel;
    const previous = this.writeQueue;
    const write = previous
      ? previous.then(() => this.writeFrame(payload, channel))
      : this.writeFrame(payload, channel);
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

  handleNativeDisconnect() {
    if (!this.active || this.manualDisconnect || this.disconnectNotified) {
      return;
    }
    this.disconnectNotified = true;
    const wasConnected = this.connected;
    this.releaseLink();
    void this.unlistenForDisconnect();
    if (wasConnected && this.onDisconnect) {
      this.onDisconnect();
    }
  }

  releaseLink() {
    this.active = false;
    this.connected = false;
    if (this.channel &&
      typeof this.channel.cleanupCallback === "function") {
      this.channel.cleanupCallback();
    }
    this.channel = null;
    this.initialized = false;
    this.helloDelivered = false;
    this.pendingFrames = [];
    this.writeQueue = null;
    if (this.frameWaiter) {
      const waiter = this.frameWaiter;
      this.frameWaiter = null;
      clearTimeout(waiter.timer);
      waiter.reject(new Error("The Bluetooth link closed before the hello frame"));
    }
  }

  async disconnect() {
    const hadLink = this.active || Boolean(this.channel) || this.connected;
    this.manualDisconnect = true;
    this.disconnectNotified = true;
    this.releaseLink();
    await this.unlistenForDisconnect();
    if (hadLink) {
      try {
        await this.invoke("ble_disconnect");
      } catch (error) {
        // Local state is already closed; a lost link is not a user error.
      }
    }
  }
}

export function createNativeBluetoothAdapter(bridge = globalThis.__TAURI_INTERNALS__) {
  return new NativeBluetoothAdapter(bridge);
}
