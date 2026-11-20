import assert from "node:assert/strict";
import test from "node:test";
import { BrowserBluetoothAdapter } from "../../web/src/transport/browser-bluetooth.js";
import { BrowserSerialAdapter } from "../../web/src/transport/browser-serial.js";
import { HOST_ENVIRONMENT, TRANSPORT_KIND } from "../../web/src/transport/contract.js";
import { createTransportHost, detectHostEnvironment } from "../../web/src/transport/host.js";
import { NativeBluetoothAdapter } from "../../web/src/transport/native-bridge.js";
import { createFakeTauri } from "./support/fake-tauri.mjs";

test("host selector offers Bluetooth and Serial in a browser", () => {
  const host = createTransportHost({
    navigator: {
      bluetooth: { requestDevice() {} },
      serial: { requestPort() {} },
    },
  });
  assert.equal(host.environment, HOST_ENVIRONMENT.BROWSER);
  assert.deepEqual([...host.kinds], [
    TRANSPORT_KIND.BLUETOOTH,
    TRANSPORT_KIND.SERIAL,
  ]);
  assert.equal(host.has(TRANSPORT_KIND.BLUETOOTH), true);
  assert.equal(host.has(TRANSPORT_KIND.SERIAL), true);
  assert.equal(host.available(TRANSPORT_KIND.BLUETOOTH), true);
  assert.equal(host.available(TRANSPORT_KIND.SERIAL), true);
  assert.ok(host.create(TRANSPORT_KIND.BLUETOOTH) instanceof BrowserBluetoothAdapter);
  assert.ok(host.create(TRANSPORT_KIND.SERIAL) instanceof BrowserSerialAdapter);
});

test("host selector reports a browser API as unavailable when it is missing",
  () => {
    const host = createTransportHost({ navigator: {} });
    assert.deepEqual([...host.kinds], [
      TRANSPORT_KIND.BLUETOOTH,
      TRANSPORT_KIND.SERIAL,
    ]);
    assert.equal(host.available(TRANSPORT_KIND.BLUETOOTH), false);
    assert.equal(host.available(TRANSPORT_KIND.SERIAL), false);
    assert.match(host.unavailableReason(TRANSPORT_KIND.BLUETOOTH),
      /Web Bluetooth/);
    assert.match(host.unavailableReason(TRANSPORT_KIND.SERIAL),
      /Web Serial/);
  });

test("a native shell exposes the native Bluetooth adapter but not Serial",
  () => {
    const fake = createFakeTauri();
    const scope = {
      __TAURI_INTERNALS__: fake.internals,
      navigator: {
        bluetooth: { requestDevice() {} },
        serial: { requestPort() {} },
      },
    };
    assert.equal(detectHostEnvironment(scope), HOST_ENVIRONMENT.NATIVE);
    const host = createTransportHost(scope);
    assert.equal(host.environment, HOST_ENVIRONMENT.NATIVE);
    assert.deepEqual([...host.kinds], [TRANSPORT_KIND.BLUETOOTH]);
    assert.equal(host.has(TRANSPORT_KIND.BLUETOOTH), true);
    assert.equal(host.has(TRANSPORT_KIND.SERIAL), false);
    assert.equal(host.available(TRANSPORT_KIND.BLUETOOTH), true);
    assert.equal(host.available(TRANSPORT_KIND.SERIAL), false);
    const adapter = host.create(TRANSPORT_KIND.BLUETOOTH);
    assert.ok(adapter instanceof NativeBluetoothAdapter);
    assert.equal(adapter.kind, TRANSPORT_KIND.BLUETOOTH);
    assert.equal(adapter.maxSceneChunk, 160);
    assert.throws(() => host.create(TRANSPORT_KIND.SERIAL),
      /Serial is not available/i);
    assert.match(host.unavailableReason(TRANSPORT_KIND.SERIAL),
      /Serial is not available/i);
  });

test("an Android native shell exposes the same native Bluetooth adapter",
  () => {
    const fake = createFakeTauri();
    const host = createTransportHost({
      __TAURI_INTERNALS__: fake.internals,
      navigator: {
        userAgent: "Mozilla/5.0 (Linux; Android 14; Pixel 8) AppleWebKit/537.36",
      },
    });

    assert.equal(host.environment, HOST_ENVIRONMENT.NATIVE);
    assert.deepEqual([...host.kinds], [TRANSPORT_KIND.BLUETOOTH]);
    assert.equal(host.has(TRANSPORT_KIND.SERIAL), false);
    assert.equal(host.available(TRANSPORT_KIND.BLUETOOTH), true);
    const adapter = host.create(TRANSPORT_KIND.BLUETOOTH);
    assert.ok(adapter instanceof NativeBluetoothAdapter);
    assert.equal(adapter.maxSceneChunk, 160);
    assert.throws(() => host.create(TRANSPORT_KIND.SERIAL),
      /Serial is not available/i);
    assert.equal(fake.invocations.length, 0,
      "creating the adapter must not invoke the bridge before a scan");
  });

test("a native shell without usable Tauri internals reports Bluetooth unavailable",
  () => {
    const scope = {
      __TAURI_INTERNALS__: {},
      navigator: {
        bluetooth: { requestDevice() {} },
        serial: { requestPort() {} },
      },
    };
    assert.equal(detectHostEnvironment(scope), HOST_ENVIRONMENT.NATIVE);
    const host = createTransportHost(scope);
    assert.equal(host.environment, HOST_ENVIRONMENT.NATIVE);
    assert.deepEqual([...host.kinds], [TRANSPORT_KIND.BLUETOOTH]);
    assert.equal(host.available(TRANSPORT_KIND.BLUETOOTH), false);
    assert.match(host.unavailableReason(TRANSPORT_KIND.BLUETOOTH),
      /native Bluetooth bridge is not available/i);
    assert.throws(() => host.create(TRANSPORT_KIND.BLUETOOTH),
      /native Bluetooth bridge is not available/i);
    assert.throws(() => host.create(TRANSPORT_KIND.SERIAL),
      /Serial is not available/i);
  });

test("the DRIFT bridge global also selects the native environment", () => {
  const host = createTransportHost({
    __DRIFT_BRIDGE__: {},
    navigator: { bluetooth: { requestDevice() {} } },
  });
  assert.equal(host.environment, HOST_ENVIRONMENT.NATIVE);
  assert.deepEqual([...host.kinds], [TRANSPORT_KIND.BLUETOOTH]);
  assert.equal(host.available(TRANSPORT_KIND.BLUETOOTH), false);
});
