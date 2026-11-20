import assert from "node:assert/strict";
import test from "node:test";
import {
  REMEMBERED_DEVICE_KEY,
  readRememberedDevice,
  rememberDevice,
  safeStorage,
} from "../../web/src/app/device-store.js";

function memoryStorage(initial = {}) {
  const entries = new Map(Object.entries(initial));
  return {
    getItem(key) {
      return entries.has(key) ? entries.get(key) : null;
    },
    setItem(key, value) {
      entries.set(key, String(value));
    },
    entries,
  };
}

test("remembered device: safeStorage tolerates a missing or hostile store", () => {
  assert.equal(safeStorage({}), null);
  assert.equal(safeStorage({ localStorage: {} }), null);
  const hostile = {};
  Object.defineProperty(hostile, "localStorage", {
    get() {
      throw new Error("storage is blocked");
    },
  });
  assert.equal(safeStorage(hostile), null);
  const storage = memoryStorage();
  assert.equal(safeStorage({ localStorage: storage }), storage);
});

test("remembered device: absent or unreadable entries resolve null", () => {
  assert.equal(readRememberedDevice(null), null);
  assert.equal(readRememberedDevice(undefined), null);
  assert.equal(readRememberedDevice(memoryStorage()), null);
  assert.equal(readRememberedDevice(memoryStorage({
    [REMEMBERED_DEVICE_KEY]: "{not json",
  })), null);
  assert.equal(readRememberedDevice(memoryStorage({
    [REMEMBERED_DEVICE_KEY]: JSON.stringify({ name: "No id" }),
  })), null);
  assert.equal(readRememberedDevice(memoryStorage({
    [REMEMBERED_DEVICE_KEY]: JSON.stringify({ id: "   ", name: "Blank" }),
  })), null);
  const broken = {
    getItem() {
      throw new Error("storage is blocked");
    },
  };
  assert.equal(readRememberedDevice(broken), null);
});

test("remembered device: stores only the id and the readable name", () => {
  const storage = memoryStorage();
  const stored = rememberDevice(storage, {
    id: " drift-a ",
    name: " DRIFT Studio ",
    rssi: -46,
  });
  assert.deepEqual(stored, { id: "drift-a", name: "DRIFT Studio" });
  assert.deepEqual(JSON.parse(storage.entries.get(REMEMBERED_DEVICE_KEY)), {
    id: "drift-a",
    name: "DRIFT Studio",
  });
  assert.equal(storage.entries.get(REMEMBERED_DEVICE_KEY).includes("rssi"),
    false, "a scan signal strength must never become part of the memory");
});

test("remembered device: read returns the stored entry and falls back on a name",
  () => {
    const storage = memoryStorage();
    rememberDevice(storage, { id: "drift-b", name: "DRIFT Basement" });
    assert.deepEqual(readRememberedDevice(storage), {
      id: "drift-b",
      name: "DRIFT Basement",
    });

    const nameless = memoryStorage({
      [REMEMBERED_DEVICE_KEY]: JSON.stringify({ id: "drift-c" }),
    });
    assert.deepEqual(readRememberedDevice(nameless), {
      id: "drift-c",
      name: "DRIFT instrument",
    });
  });

test("remembered device: a refusing or absent store never fails the caller", () => {
  const refusing = {
    setItem() {
      throw new Error("quota exceeded");
    },
  };
  assert.deepEqual(rememberDevice(refusing, { id: "drift-a", name: "DRIFT" }),
    { id: "drift-a", name: "DRIFT" });
  assert.deepEqual(rememberDevice(null, { id: "drift-a", name: "DRIFT" }),
    { id: "drift-a", name: "DRIFT" });
  assert.equal(rememberDevice(null, { name: "no id" }), null);
});
