import assert from "node:assert/strict";

// Shared fake Web Bluetooth API used by the full-page suite and the
// control-transport conformance suite. The page suite fills in Core and its
// UUIDs after the document boots; the conformance suite configures them
// immediately.
export function createFakeBluetooth(options = {}) {
  const fake = {
    Core: null,
    frames: [],
    commandUuid: "",
    stateUuid: "",
    helloValue: new Uint8Array(0),
    stateListeners: new Set(),
    deviceListeners: new Set(),
    slotMask: 0,
    ackResults: {},
    ackDetails: {},
    gattStrict: Boolean(options.strictGatt),
    gattWrites: 0,
    gattCollisions: 0,
    gattWriteInFlight: false,
    writeValueCalls: 0,
    writeValueWithResponseCalls: 0,
    notificationsStarted: 0,
    notificationsStopped: 0,
    emit(bytes) {
      const value = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
      for (const listener of fake.stateListeners) {
        listener({ target: { value } });
      }
    },
    dropConnection() {
      fake.gatt.connected = false;
      for (const listener of fake.deviceListeners) {
        listener();
      }
    },
  };
  const command = {
    async readValue() {
      return fake.helloValue;
    },
    async handleWrite(frame) {
      const decoded = fake.Core.decodeFrame(frame);
      assert.ok(decoded, "page must send valid protocol frames");
      fake.frames.push(decoded);
      if (decoded.opcode === fake.Core.OP.SCENE_SLOT_INFO) {
        queueMicrotask(() => {
          fake.emit(fake.Core.encodeFrame(fake.Core.OP.SCENE_SLOT_DATA,
            decoded.seq, Uint8Array.of(fake.slotMask)));
        });
      } else if ([
        fake.Core.OP.SCENE_FACTORY_LOAD,
        fake.Core.OP.SCENE_SLOT_LOAD,
        fake.Core.OP.SCENE_SLOT_SAVE,
        fake.Core.OP.SCENE_FACTORY_COPY,
        fake.Core.OP.SCENE_SAVE,
        fake.Core.OP.SCENE_RECALL,
      ].includes(decoded.opcode)) {
        const result = fake.ackResults[decoded.opcode] ?? 0;
        const detail = fake.ackDetails[decoded.opcode] ?? 0;
        const payload = Uint8Array.of(decoded.opcode, result,
          detail & 0xff, (detail >> 8) & 0xff);
        queueMicrotask(() => {
          fake.emit(fake.Core.encodeFrame(fake.Core.OP.ACK, decoded.seq, payload));
        });
      }
    },
    writeValueWithResponse(frame) {
      fake.writeValueWithResponseCalls += 1;
      if (!fake.gattStrict) {
        return command.handleWrite(frame);
      }
      if (fake.gattWriteInFlight) {
        fake.gattCollisions += 1;
        return Promise.reject(
          new Error("GATT operation already in progress"));
      }
      fake.gattWriteInFlight = true;
      fake.gattWrites += 1;
      return new Promise((resolve, reject) => {
        setTimeout(() => {
          fake.gattWriteInFlight = false;
          command.handleWrite(frame).then(resolve, reject);
        }, 0);
      });
    },
    writeValue(frame) {
      fake.writeValueCalls += 1;
      return command.handleWrite(frame);
    },
  };
  const state = {
    async startNotifications() {
      fake.notificationsStarted += 1;
    },
    async stopNotifications() {
      fake.notificationsStopped += 1;
    },
    addEventListener(_type, listener) {
      fake.stateListeners.add(listener);
    },
    removeEventListener(_type, listener) {
      fake.stateListeners.delete(listener);
    },
  };
  const service = {
    async getCharacteristic(uuid) {
      if (uuid === fake.commandUuid) {
        return command;
      }
      if (uuid === fake.stateUuid) {
        return state;
      }
      throw new Error(`unexpected characteristic ${uuid}`);
    },
  };
  fake.gatt = {
    connected: false,
    async connect() {
      fake.gatt.connected = true;
      return { async getPrimaryService() { return service; } };
    },
    disconnect() {
      fake.gatt.connected = false;
    },
  };
  fake.device = {
    id: options.deviceId ?? "fake-drift",
    name: options.deviceName ?? "DRIFT Fake",
    gatt: fake.gatt,
    addEventListener(_type, listener) {
      fake.deviceListeners.add(listener);
    },
    removeEventListener(_type, listener) {
      fake.deviceListeners.delete(listener);
    },
  };
  return {
    requestDevice: async () => {
      if (options.cancelPick) {
        const error = new Error("User cancelled the device chooser");
        error.name = "NotFoundError";
        throw error;
      }
      return fake.device;
    },
    fake,
  };
}
