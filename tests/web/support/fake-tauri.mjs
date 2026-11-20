// Shared fake of the Tauri v2 IPC surface used by the native transport tests.
//
// It records commands, simulates the raw-binary inbound channel, keeps channel
// message indexes, delivers HELLO before `ble_connect` settles and exposes the
// `ble-disconnected` event listener path. It never touches a real radio.
const CHANNEL_PREFIX = "__CHANNEL__:";
const DISCONNECTED_EVENT = "ble-disconnected";

function sleep(milliseconds) {
  return new Promise((resolve) => {
    setTimeout(resolve, milliseconds);
  });
}

function channelId(value) {
  if (!value) {
    return null;
  }
  if (typeof value.toJSON === "function") {
    const serialised = value.toJSON();
    if (typeof serialised === "string" &&
      serialised.startsWith(CHANNEL_PREFIX)) {
      const id = serialised.slice(CHANNEL_PREFIX.length);
      return /^\d+$/.test(id) ? Number(id) : id;
    }
  }
  if (typeof value.id === "number" || typeof value.id === "string") {
    return value.id;
  }
  return null;
}

function isRawBytes(value) {
  return value instanceof Uint8Array ||
    value instanceof ArrayBuffer ||
    ArrayBuffer.isView(value);
}

export function createFakeTauri(options = {}) {
  let nextCallbackId = 0;
  let nextEventId = 0;
  const callbacks = new Map();
  const listeners = new Map();
  const channels = new Map();

  const devices = options.scanResults ?? (options.noDevices
    ? []
    : [{
      id: options.deviceId ?? "drift-1",
      name: options.deviceName ?? "DRIFT Fake",
      rssi: options.rssi ?? -58,
    }]);
  const androidPermissionStatus = options.androidPermissionStatus ?? {
    supported: true,
    sdkInt: 36,
    required: ["bluetooth"],
    permissionLabel: "Nearby devices",
    state: "prompt",
    bluetooth: "prompt",
    location: "prompt",
    canRequest: true,
    permanentlyDenied: false,
  };

  const fake = {
    Core: null,
    frames: [],
    rawSendPayloads: [],
    invocations: [],
    scanArgs: null,
    scanCount: 0,
    androidStatusCalls: 0,
    androidRequestCalls: 0,
    androidSettingsCalls: 0,
    androidPermissionStatus,
    connectArgs: null,
    connectDeviceIds: [],
    disconnectCount: 0,
    unlistenCalls: [],
    sendOverlaps: 0,
    sendInFlight: false,
    connected: false,
    activeChannel: null,
    devices,
    helloBeforeResolve: options.helloBeforeResolve !== false,
    writeDelay: options.writeDelay ?? 1,
    sendDelays: options.sendDelays ? [...options.sendDelays] : null,
    failScan: options.failScan ?? null,
    failConnect: options.failConnect ?? null,
    helloValue: new Uint8Array(0),
    sceneFixture: options.sceneFixture
      ? Uint8Array.from(options.sceneFixture)
      : null,
    failSceneChunkAt: options.failSceneChunkAt ?? -1,
    sceneActive: false,
    sceneApplied: null,
    sceneReceived: 0,
    sceneDownloadOffsets: [],
    sceneUploadOffsets: [],
    sceneUploadSizes: [],
    sceneAbortCount: 0,
    sceneCommitCount: 0,
    callbacks,
    listeners,
    channels,
    emit(bytes) {
      const channel = fake.activeChannel;
      if (channel === null) {
        return false;
      }
      const state = channels.get(channel);
      if (!state) {
        return false;
      }
      const callback = callbacks.get(channel);
      if (typeof callback !== "function") {
        return false;
      }
      const index = state.nextIndex;
      state.nextIndex += 1;
      // Tauri delivers `InvokeResponseBody::Raw` as an ArrayBuffer, not a
      // number array.
      const message = bytes.buffer.slice(
        bytes.byteOffset,
        bytes.byteOffset + bytes.byteLength,
      );
      callback({ index, message });
      return true;
    },
    emitEvent(name, payload = null) {
      const registered = listeners.get(name);
      if (!registered) {
        return 0;
      }
      let delivered = 0;
      for (const [eventId, callbackId] of [...registered]) {
        const callback = callbacks.get(callbackId);
        if (typeof callback === "function") {
          callback({ event: name, id: eventId, payload });
          delivered += 1;
        }
      }
      return delivered;
    },
    dropConnection() {
      fake.connected = false;
      fake.emitEvent(DISCONNECTED_EVENT, null);
    },
    listenerCount(name = DISCONNECTED_EVENT) {
      return listeners.get(name)?.size ?? 0;
    },
    sendPayload(index) {
      return fake.rawSendPayloads[index];
    },
  };

  function respondToScene(decoded) {
    if (!fake.sceneFixture || !fake.Core) {
      return;
    }
    const Core = fake.Core;
    const fixture = fake.sceneFixture;
    const payload = decoded.payload;
    const ack = (result, detail = 0) => {
      fake.emit(Core.encodeFrame(
        Core.OP.ACK,
        decoded.seq,
        Uint8Array.of(
          decoded.opcode,
          result,
          detail & 0xff,
          (detail >> 8) & 0xff,
        ),
      ));
    };
    switch (decoded.opcode) {
      case Core.OP.GET_SCENE:
        ack(0);
        return;
      case Core.OP.GET_SCENE_CHUNK: {
        const offset = payload[0] | (payload[1] << 8);
        const max = payload[2] | (payload[3] << 8);
        const data = fixture.subarray(
          offset,
          Math.min(offset + max, fixture.length),
        );
        fake.sceneDownloadOffsets.push(offset);
        const reply = new Uint8Array(8 + data.length);
        const view = new DataView(reply.buffer);
        view.setUint16(0, fixture.length, true);
        view.setUint32(2, Core.crc32(fixture), true);
        view.setUint16(6, offset, true);
        reply.set(data, 8);
        fake.emit(Core.encodeFrame(Core.OP.SCENE_DATA, decoded.seq, reply));
        return;
      }
      case Core.OP.SCENE_BEGIN: {
        const view = new DataView(
          payload.buffer,
          payload.byteOffset,
          payload.byteLength,
        );
        fake.sceneActive = true;
        fake.sceneReceived = 0;
        fake.sceneTotal = view.getUint16(0, true);
        fake.sceneChecksum = view.getUint32(2, true);
        fake.sceneData = new Uint8Array(fake.sceneTotal);
        ack(0);
        return;
      }
      case Core.OP.SCENE_CHUNK: {
        const offset = payload[0] | (payload[1] << 8);
        const chunk = payload.slice(2);
        fake.sceneUploadOffsets.push(offset);
        fake.sceneUploadSizes.push(chunk.length);
        if (!fake.sceneActive || offset !== fake.sceneReceived) {
          ack(1, 3);
          return;
        }
        if (fake.failSceneChunkAt === offset) {
          ack(1, 3);
          return;
        }
        if (offset + chunk.length > fake.sceneTotal) {
          ack(1, 2);
          return;
        }
        fake.sceneData.set(chunk, offset);
        fake.sceneReceived += chunk.length;
        ack(0);
        return;
      }
      case Core.OP.SCENE_COMMIT:
        fake.sceneCommitCount += 1;
        if (!fake.sceneActive || fake.sceneReceived !== fake.sceneTotal) {
          ack(1, 2);
          return;
        }
        if (Core.crc32(fake.sceneData) !== fake.sceneChecksum) {
          ack(1, 4);
          return;
        }
        fake.sceneApplied = fake.sceneData.slice();
        fake.sceneActive = false;
        ack(0);
        return;
      case Core.OP.SCENE_ABORT:
        fake.sceneAbortCount += 1;
        fake.sceneActive = false;
        ack(0);
        return;
      default:
        return;
    }
  }

  const internals = {
    transformCallback(callback, once = false) {
      const id = nextCallbackId;
      nextCallbackId += 1;
      callbacks.set(id, (data) => {
        if (once) {
          callbacks.delete(id);
        }
        if (typeof callback === "function") {
          return callback(data);
        }
        return undefined;
      });
      return id;
    },
    unregisterCallback(id) {
      callbacks.delete(id);
    },
    runCallback(id, data) {
      const callback = callbacks.get(id);
      if (typeof callback === "function") {
        callback(data);
      }
    },
    async invoke(command, args) {
      fake.invocations.push({ command, args });
      switch (command) {
        case "android_ble_permission_status": {
          fake.androidStatusCalls += 1;
          return { ...androidPermissionStatus };
        }
        case "android_ble_request_permissions": {
          fake.androidRequestCalls += 1;
          if (options.androidRequestStatus) {
            return { ...options.androidRequestStatus };
          }
          return {
            ...androidPermissionStatus,
            state: "granted",
            bluetooth: "granted",
            canRequest: false,
            permanentlyDenied: false,
          };
        }
        case "android_ble_open_settings": {
          fake.androidSettingsCalls += 1;
          return null;
        }
        case "ble_scan": {
          fake.scanArgs = args;
          fake.scanCount += 1;
          if (fake.failScan) {
            throw fake.failScan;
          }
          return devices.map((device) => ({ ...device }));
        }
        case "plugin:event|listen": {
          const eventId = nextEventId;
          nextEventId += 1;
          if (!listeners.has(args.event)) {
            listeners.set(args.event, new Map());
          }
          listeners.get(args.event).set(eventId, args.handler);
          return eventId;
        }
        case "plugin:event|unlisten": {
          fake.unlistenCalls.push(args);
          listeners.get(args.event)?.delete(args.eventId);
          return null;
        }
        case "ble_connect": {
          fake.connectArgs = args;
          fake.connectDeviceIds.push(args.deviceId ?? null);
          if (fake.failConnect) {
            throw fake.failConnect;
          }
          const selected = devices.find((device) =>
            !args.deviceId || device.id === args.deviceId);
          if (!selected) {
            throw new Error(
              "The selected DRIFT instrument is no longer visible. Scan again " +
              "and choose it from the list.",
            );
          }
          const channel = channelId(args.onBytes);
          if (channel === null) {
            throw new Error("ble_connect requires an inbound channel");
          }
          fake.activeChannel = channel;
          fake.connected = true;
          channels.set(channel, { nextIndex: 0 });
          if (fake.helloBeforeResolve) {
            // Delivered synchronously, before the connect promise settles.
            fake.emit(fake.helloValue);
          }
          return { ...selected };
        }
        case "ble_send": {
          let payload = null;
          if (isRawBytes(args)) {
            payload = args;
          } else if (args && typeof args.frame === "string") {
            // Android's webview IPC cannot carry a raw invoke body; the native
            // adapter sends one base64 field instead of a JSON array.
            payload = Uint8Array.from(
              atob(args.frame),
              (character) => character.charCodeAt(0),
            );
          }
          if (payload === null) {
            throw new Error(
              "ble_send accepts only a raw binary frame or a base64 `frame` " +
              "field. Pass the frame as a Uint8Array or ArrayBuffer.",
            );
          }
          if (fake.sendInFlight) {
            fake.sendOverlaps += 1;
          }
          fake.rawSendPayloads.push(args);
          fake.sendInFlight = true;
          const delay = fake.sendDelays && fake.sendDelays.length > 0
            ? fake.sendDelays.shift()
            : fake.writeDelay;
          try {
            if (delay > 0) {
              await sleep(delay);
            }
            if (fake.Core) {
              const bytes = payload instanceof Uint8Array
                ? payload
                : new Uint8Array(
                  payload.buffer,
                  payload.byteOffset,
                  payload.byteLength,
                );
              const decoded = fake.Core.decodeFrame(bytes);
              if (!decoded) {
                throw new Error("the application sent an invalid DRIFT frame");
              }
              fake.frames.push(decoded);
              respondToScene(decoded);
            } else {
              fake.frames.push(payload);
            }
          } finally {
            fake.sendInFlight = false;
          }
          return null;
        }
        case "ble_disconnect": {
          fake.disconnectCount += 1;
          fake.connected = false;
          fake.activeChannel = null;
          return null;
        }
        default:
          throw new Error(`unexpected native bridge command: ${command}`);
      }
    },
  };

  fake.internals = internals;
  fake.eventInternals = {
    unregisterListener(event, eventId) {
      listeners.get(event)?.delete(eventId);
    },
  };
  return fake;
}
