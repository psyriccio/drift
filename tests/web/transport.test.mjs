import assert from "node:assert/strict";
import test from "node:test";
import * as Core from "../../web/src/core/index.js";
import { BrowserBluetoothAdapter } from "../../web/src/transport/browser-bluetooth.js";
import { MAX_SCENE_CHUNK, TRANSPORT_KIND } from "../../web/src/transport/contract.js";
import { NativeBluetoothAdapter } from "../../web/src/transport/native-bridge.js";
import { createFakeBluetooth } from "./support/fake-bluetooth.mjs";
import { createFakeTauri } from "./support/fake-tauri.mjs";

function helloFrame() {
  const payload = new DataView(new ArrayBuffer(12));
  payload.setUint16(0, Core.VERSION, true);
  payload.setUint16(2, Core.VERSION, true);
  payload.setUint16(4, 1, true);
  payload.setUint16(6, 0, true);
  payload.setUint16(8, 0, true);
  payload.setUint16(10, 200, true);
  return Core.encodeFrame(
    Core.OP.HELLO_REPLY,
    0,
    new Uint8Array(payload.buffer),
  );
}

function createBluetoothHarness(options = {}) {
  const api = createFakeBluetooth(options);
  api.fake.Core = Core;
  api.fake.commandUuid = Core.COMMAND;
  api.fake.stateUuid = Core.STATE;
  api.fake.helloValue = helloFrame();
  return {
    transport: new BrowserBluetoothAdapter(api),
    fake: {
      helloValue: api.fake.helloValue,
      get connected() {
        return api.fake.gatt.connected;
      },
      get frames() {
        return api.fake.frames;
      },
      emit(bytes) {
        api.fake.emit(bytes);
      },
      dropConnection() {
        api.fake.dropConnection();
      },
      raw: api.fake,
    },
  };
}

function createNativeHarness(options = {}) {
  const fake = createFakeTauri({
    ...options,
    noDevices: Boolean(options.cancelPick) || Boolean(options.noDevices),
  });
  fake.Core = Core;
  fake.commandUuid = Core.COMMAND;
  fake.stateUuid = Core.STATE;
  fake.helloValue = helloFrame();
  return {
    transport: new NativeBluetoothAdapter(fake.internals, {
      android: Boolean(options.android),
    }),
    fake: {
      helloValue: fake.helloValue,
      get connected() {
        return fake.connected;
      },
      get frames() {
        return fake.frames;
      },
      emit(bytes) {
        fake.emit(bytes);
      },
      dropConnection() {
        fake.dropConnection();
      },
      raw: fake,
    },
  };
}

async function connectedHarness(config, options = {}) {
  const harness = config.create(options);
  const device = await harness.transport.pickDevice();
  assert.ok(device, "the device selection must return a device");
  await harness.transport.connect(device);
  return harness;
}

function controlTransportConformance(name, config) {
  test(`${name}: reports its kind and Scene chunk size`, () => {
    const { transport } = config.create();
    assert.equal(transport.kind, TRANSPORT_KIND.BLUETOOTH);
    assert.equal(transport.maxSceneChunk, MAX_SCENE_CHUNK.bluetooth);
    assert.equal(transport.maxSceneChunk, 160);
  });

  test(`${name}: pickDevice returns a named device or null on cancel`, async () => {
    const selected = config.create({
      deviceId: "drift-1",
      deviceName: "DRIFT Studio",
    });
    const device = await selected.transport.pickDevice();
    assert.deepEqual({ id: device.id, name: device.name }, {
      id: "drift-1",
      name: "DRIFT Studio",
    });

    const cancelled = config.create({ cancelPick: true });
    assert.equal(await cancelled.transport.pickDevice(), null);
  });

  test(`${name}: connect resolves after the link is ready`, async () => {
    const { transport, fake } = config.create();
    const device = await transport.pickDevice();
    await transport.connect(device);
    assert.equal(fake.connected, true);
    config.afterConnect(fake);
  });

  test(`${name}: initialize delivers the hello frame to the receiver`,
    async () => {
      const { transport, fake } = await connectedHarness(config);
      const received = [];
      transport.setReceiver((bytes) => received.push(bytes));
      await transport.initialize();
      assert.equal(received.length, 1);
      assert.ok(received[0] instanceof Uint8Array);
      const decoded = Core.decodeFrame(received[0]);
      assert.ok(decoded, "the hello bytes must remain a valid frame");
      assert.equal(decoded.opcode, Core.OP.HELLO_REPLY);
      assert.deepEqual(received[0], fake.helloValue);
    });

  test(`${name}: concurrent sends preserve order`, async () => {
    const { transport, fake } = await connectedHarness(config, {
      strictGatt: true,
    });
    const frames = [1, 2, 3].map((seq) =>
      Core.encodeFrame(Core.OP.NOTE_ON, seq, Uint8Array.of(60, 100)));
    await Promise.all(frames.map((frame) => transport.send(frame)));
    assert.deepEqual(fake.frames.map((frame) => frame.seq), [1, 2, 3]);
    config.afterWrites(fake);
  });

  test(`${name}: inbound notifications arrive as Uint8Array`, async () => {
    const { transport, fake } = await connectedHarness(config);
    const received = [];
    transport.setReceiver((bytes) => received.push(bytes));
    await transport.initialize();
    received.length = 0;
    fake.emit(Core.encodeFrame(Core.OP.STATE, 7, Uint8Array.of(1, 2, 3)));
    assert.equal(received.length, 1);
    assert.ok(received[0] instanceof Uint8Array);
    const decoded = Core.decodeFrame(received[0]);
    assert.equal(decoded.opcode, Core.OP.STATE);
    assert.equal(decoded.seq, 7);
  });

  test(`${name}: send before connect rejects with a clear error`, async () => {
    const { transport } = config.create();
    await assert.rejects(
      transport.send(Core.encodeFrame(Core.OP.NOTE_ON, 1, Uint8Array.of(60))),
      config.notReady,
    );
  });

  test(`${name}: a dropped link notifies once and manual disconnect stays silent`,
    async () => {
      const dropped = await connectedHarness(config);
      let dropCount = 0;
      dropped.transport.onDisconnect = () => {
        dropCount += 1;
      };
      dropped.fake.dropConnection();
      assert.equal(dropCount, 1);
      dropped.fake.dropConnection();
      assert.equal(dropCount, 1, "a dropped link must notify only once");

      const stopped = await connectedHarness(config);
      let manualCount = 0;
      stopped.transport.onDisconnect = () => {
        manualCount += 1;
      };
      const received = [];
      stopped.transport.setReceiver((bytes) => received.push(bytes));
      await stopped.transport.initialize();
      received.length = 0;
      await stopped.transport.disconnect();
      config.afterManualDisconnect(stopped.fake);
      stopped.fake.dropConnection();
      stopped.fake.emit(Core.encodeFrame(Core.OP.STATE, 8, Uint8Array.of(4)));
      assert.equal(manualCount, 0,
        "manual disconnect must not fire onDisconnect");
      assert.equal(received.length, 0,
        "manual disconnect must stop inbound notifications");
    });
}

const browserAdapter = {
  create: createBluetoothHarness,
  notReady: /Bluetooth characteristic is not ready/,
  afterConnect(fake) {
    assert.equal(fake.raw.notificationsStarted, 1);
  },
  afterWrites(fake) {
    assert.equal(fake.raw.writeValueWithResponseCalls, 3);
    assert.equal(fake.raw.writeValueCalls, 0);
    assert.equal(fake.raw.gattCollisions, 0);
  },
  afterManualDisconnect(fake) {
    assert.equal(fake.raw.notificationsStopped, 1);
    assert.equal(fake.raw.gatt.connected, false);
  },
};

const nativeAdapter = {
  create: createNativeHarness,
  notReady: /Bluetooth link is not ready/,
  afterConnect(fake) {
    assert.equal(fake.raw.connectArgs.service, Core.SERVICE);
    assert.equal(fake.raw.connectArgs.command, Core.COMMAND);
    assert.equal(fake.raw.connectArgs.stateUuid, Core.STATE);
  },
  afterWrites(fake) {
    assert.equal(fake.raw.sendOverlaps, 0,
      "the adapter must serialise native writes");
    assert.equal(fake.raw.rawSendPayloads.length, 3);
    for (const payload of fake.raw.rawSendPayloads) {
      assert.ok(payload instanceof Uint8Array || payload instanceof ArrayBuffer,
        "ble_send must receive a raw binary body");
      assert.equal(Array.isArray(payload), false,
        "ble_send must never receive a JSON array");
    }
  },
  afterManualDisconnect(fake) {
    assert.equal(fake.raw.disconnectCount, 1);
    assert.equal(fake.raw.activeChannel, null);
    assert.equal(fake.raw.listenerCount(), 0);
  },
};

controlTransportConformance("browser Bluetooth adapter", browserAdapter);
controlTransportConformance("native Bluetooth adapter", nativeAdapter);

test("native adapter: scan asks for the DRIFT service and a bounded window",
  async () => {
    const { transport, fake } = createNativeHarness();
    await transport.pickDevice();
    assert.equal(fake.raw.scanArgs.service, Core.SERVICE);
    assert.ok(fake.raw.scanArgs.timeoutMs >= 4000);
    assert.ok(fake.raw.scanArgs.timeoutMs <= 6000);
  });

test("native adapter: scanDevices returns every instrument from one scan",
  async () => {
    const { transport, fake } = createNativeHarness({
      scanResults: [
        { id: "drift-a", name: "DRIFT Studio", rssi: -46 },
        { id: "drift-b", name: "DRIFT Basement", rssi: -61 },
        { id: "drift-c", name: "DRIFT Practice" },
      ],
    });
    const devices = await transport.scanDevices();
    assert.equal(fake.raw.scanCount, 1, "one picker must use one scan");
    assert.deepEqual(devices.map((device) => device.id),
      ["drift-a", "drift-b", "drift-c"],
      "the adapter must not choose among several instruments");
    assert.equal(devices[0].rssi, -46);
    assert.equal(devices[1].name, "DRIFT Basement");
    assert.equal("rssi" in devices[2], false,
      "an unknown signal strength stays absent rather than invented");
    const picked = await transport.pickDevice();
    assert.equal(picked.id, "drift-a",
      "pickDevice remains the single-device compatibility path");
    assert.equal(fake.raw.scanCount, 2);
  });

test("native adapter: connect passes camelCase identifiers and a channel",
  async () => {
    const { transport, fake } = createNativeHarness();
    const device = await transport.pickDevice();
    await transport.connect(device);
    const args = fake.raw.connectArgs;
    assert.equal(args.service, Core.SERVICE);
    assert.equal(args.command, Core.COMMAND);
    assert.equal(args.stateUuid, Core.STATE);
    assert.equal(args.deviceId, "drift-1");
    assert.equal(typeof args.onBytes.toJSON, "function");
    assert.match(args.onBytes.toJSON(), /^__CHANNEL__:\d+$/);
  });

test("native adapter: connect without a device uses the first instrument",
  async () => {
    const { transport, fake } = createNativeHarness();
    await transport.connect();
    const args = fake.raw.connectArgs;
    assert.equal("deviceId" in args, false);
    assert.equal(args.onBytes.toJSON().startsWith("__CHANNEL__:"), true);
    assert.equal(fake.connected, true);
  });

test("native adapter: raw send body is the frame, not a named argument",
  async () => {
    const { transport, fake } = await connectedHarness(nativeAdapter);
    const frame = Core.encodeFrame(Core.OP.NOTE_ON, 4, Uint8Array.of(64, 90));
    await transport.send(frame);
    const send = fake.raw.invocations.find((entry) =>
      entry.command === "ble_send");
    assert.ok(send);
    assert.ok(send.args instanceof Uint8Array);
    assert.deepEqual(send.args, frame);
    assert.equal(Array.isArray(send.args), false);
  });

test("native adapter: Android sends one base64 field, never a JSON array",
  async () => {
    const { transport, fake } = await connectedHarness(nativeAdapter, {
      android: true,
    });
    const frame = Core.encodeFrame(Core.OP.NOTE_ON, 4, Uint8Array.of(64, 90));
    await transport.send(frame);
    const send = fake.raw.invocations.find((entry) =>
      entry.command === "ble_send");
    assert.ok(send);
    assert.equal(send.args instanceof Uint8Array, false);
    assert.equal(Array.isArray(send.args), false);
    assert.equal(typeof send.args.frame, "string");
    const decoded = Uint8Array.from(
      atob(send.args.frame),
      (character) => character.charCodeAt(0),
    );
    assert.deepEqual(decoded, frame);
  });

test("native adapter: HELLO is delivered once even when it precedes connect",
  async () => {
    const { transport, fake } = createNativeHarness();
    const device = await transport.pickDevice();
    await transport.connect(device);
    const received = [];
    transport.setReceiver((bytes) => received.push(bytes));
    await transport.initialize();
    await transport.initialize();
    assert.equal(received.length, 1);
    assert.deepEqual(received[0], fake.helloValue);
  });

test("native adapter: State queued before initialize follows HELLO in order",
  async () => {
    const { transport, fake } = createNativeHarness();
    const device = await transport.pickDevice();
    await transport.connect(device);
    const state = Core.encodeFrame(Core.OP.STATE, 9, Uint8Array.of(5, 6));
    fake.emit(state);
    const received = [];
    transport.setReceiver((bytes) => received.push(bytes));
    await transport.initialize();
    assert.equal(received.length, 2);
    assert.equal(Core.decodeFrame(received[0]).opcode, Core.OP.HELLO_REPLY);
    assert.equal(Core.decodeFrame(received[1]).opcode, Core.OP.STATE);
    assert.equal(Core.decodeFrame(received[1]).seq, 9);
  });

test("native adapter: link loss leaves the adapter unusable until reconnect",
  async () => {
    const { transport, fake } = createNativeHarness();
    const device = await transport.pickDevice();
    await transport.connect(device);
    let lost = 0;
    transport.onDisconnect = () => {
      lost += 1;
    };
    fake.dropConnection();
    fake.dropConnection();
    assert.equal(lost, 1);
    await assert.rejects(
      transport.send(Core.encodeFrame(Core.OP.NOTE_ON, 2, Uint8Array.of(60))),
      /Bluetooth link is not ready/,
    );

    await transport.connect(device);
    const received = [];
    transport.setReceiver((bytes) => received.push(bytes));
    await transport.initialize();
    assert.equal(received.length, 1);
    assert.equal(Core.decodeFrame(received[0]).opcode, Core.OP.HELLO_REPLY);
  });

test("native adapter: disconnect is idempotent and sends no Stop", async () => {
  const { transport, fake } = await connectedHarness(nativeAdapter);
  await transport.initialize();
  await transport.disconnect();
  await transport.disconnect();
  assert.equal(fake.raw.disconnectCount, 1);
  assert.equal(fake.raw.frames.length, 0, "disconnect must not send protocol frames");
  assert.equal(fake.raw.listenerCount(), 0);
});

test("native adapter: a failed connect leaves no connected state", async () => {
  const { transport, fake } = createNativeHarness({
    failConnect: new Error("The selected instrument does not expose the DRIFT service."),
  });
  await assert.rejects(
    transport.connect({ id: "drift-1", name: "DRIFT Fake" }),
    /does not expose the DRIFT service/,
  );
  assert.equal(fake.connected, false);
  assert.equal(fake.raw.listenerCount(), 0);
  await assert.rejects(
    transport.send(Core.encodeFrame(Core.OP.NOTE_ON, 1, Uint8Array.of(60))),
    /Bluetooth link is not ready/,
  );
});
