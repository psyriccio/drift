import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import path from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";
import { Browser } from "happy-dom";
import { createFakeBluetooth } from "./support/fake-bluetooth.mjs";
import { createFakeTauri } from "./support/fake-tauri.mjs";
import { REMEMBERED_DEVICE_KEY } from "../../web/src/app/device-store.js";
import { APP_VERSION } from "../../web/src/app/version.js";

const here = path.dirname(fileURLToPath(import.meta.url));
const root = path.resolve(here, "..", "..");
const html = await readFile(path.join(root, "web", "dist", "index.html"), "utf8");

async function loadPage(options = {}) {
  const browser = new Browser({
    settings: {
      enableJavaScriptEvaluation: true,
      suppressInsecureJavaScriptEnvironmentWarning: true,
      suppressCodeGenerationFromStringsWarning: true,
    },
  });
  const page = browser.newPage();
  page.url = "http://localhost/";
  if (options.narrow) {
    Object.defineProperty(page.mainFrame.window, "matchMedia", {
      configurable: true,
      writable: true,
      value: (query) => ({
        media: String(query),
        matches: String(query).includes("max-width"),
        addEventListener() {},
        removeEventListener() {},
      }),
    });
  }
  const bluetooth = createFakeBluetooth(options);
  Object.defineProperty(page.mainFrame.window.navigator, "bluetooth", {
    value: bluetooth,
    configurable: true,
  });
  page.content = html;
  await page.waitUntilComplete();
  const window = page.mainFrame.window;
  const Core = window.DriftCore;
  assert.ok(Core, "page must expose DriftCore after boot");
  bluetooth.fake.Core = Core;
  bluetooth.fake.commandUuid = Core.COMMAND;
  bluetooth.fake.stateUuid = Core.STATE;
  const helloPayload = new DataView(new ArrayBuffer(12));
  const protocolRange = options.protocolRange ?? [Core.VERSION, Core.VERSION];
  const firmware = options.firmwareVersion ?? [1, 0, 0];
  helloPayload.setUint16(0, protocolRange[0], true);
  helloPayload.setUint16(2, protocolRange[1], true);
  helloPayload.setUint16(4, firmware[0], true);
  helloPayload.setUint16(6, firmware[1], true);
  helloPayload.setUint16(8, firmware[2], true);
  helloPayload.setUint16(10, 200, true);
  bluetooth.fake.helloValue = Core.encodeFrame(
    Core.OP.HELLO_REPLY,
    0,
    new Uint8Array(helloPayload.buffer),
  );
  const consoleErrors = page.virtualConsolePrinter.read()
    .filter((entry) => entry.level === "error")
    .map((entry) => entry.message);
  return {
    browser,
    page,
    window,
    document: window.document,
    Core,
    bluetooth: bluetooth.fake,
    consoleErrors,
    async close() {
      await browser.close();
    },
  };
}

async function flushPageTasks() {
  for (let index = 0; index < 10; index += 1) {
    await new Promise((resolve) => setTimeout(resolve, 0));
  }
}

async function loadNativePage(options = {}) {
  const browser = new Browser({
    settings: {
      enableJavaScriptEvaluation: true,
      suppressInsecureJavaScriptEnvironmentWarning: true,
      suppressCodeGenerationFromStringsWarning: true,
    },
  });
  const page = browser.newPage();
  page.url = "http://localhost/";
  if (options.userAgent) {
    Object.defineProperty(page.mainFrame.window.navigator, "userAgent", {
      value: options.userAgent,
      configurable: true,
    });
  }
  if (options.rememberedDevice) {
    page.mainFrame.window.localStorage.setItem(
      REMEMBERED_DEVICE_KEY,
      JSON.stringify(options.rememberedDevice),
    );
  }
  const tauri = createFakeTauri(options);
  Object.defineProperty(page.mainFrame.window, "__TAURI_INTERNALS__", {
    value: tauri.internals,
    configurable: true,
  });
  Object.defineProperty(page.mainFrame.window, "__TAURI_EVENT_PLUGIN_INTERNALS__", {
    value: tauri.eventInternals,
    configurable: true,
  });
  page.content = html;
  await page.waitUntilComplete();
  const window = page.mainFrame.window;
  const Core = window.DriftCore;
  assert.ok(Core, "page must expose DriftCore after boot");
  tauri.Core = Core;
  tauri.commandUuid = Core.COMMAND;
  tauri.stateUuid = Core.STATE;
  const helloPayload = new DataView(new ArrayBuffer(12));
  const protocolRange = options.protocolRange ?? [Core.VERSION, Core.VERSION];
  const firmware = options.firmwareVersion ?? [1, 0, 0];
  helloPayload.setUint16(0, protocolRange[0], true);
  helloPayload.setUint16(2, protocolRange[1], true);
  helloPayload.setUint16(4, firmware[0], true);
  helloPayload.setUint16(6, firmware[1], true);
  helloPayload.setUint16(8, firmware[2], true);
  helloPayload.setUint16(10, 200, true);
  tauri.helloValue = Core.encodeFrame(
    Core.OP.HELLO_REPLY,
    0,
    new Uint8Array(helloPayload.buffer),
  );
  const consoleErrors = page.virtualConsolePrinter.read()
    .filter((entry) => entry.level === "error")
    .map((entry) => entry.message);
  return {
    browser,
    page,
    window,
    document: window.document,
    Core,
    tauri,
    consoleErrors,
    async close() {
      await browser.close();
    },
  };
}

async function waitForStatus(page, pattern, rounds = 600) {
  const status = page.document.getElementById("statusText");
  for (let round = 0; round < rounds; round += 1) {
    if (pattern.test(status.textContent)) {
      return;
    }
    await new Promise((resolve) => setTimeout(resolve, 0));
  }
  assert.match(status.textContent, pattern);
}

async function waitForNativeIdle(page, rounds = 2000) {
  let stable = 0;
  let last = -1;
  for (let round = 0; round < rounds && stable < 16; round += 1) {
    await new Promise((resolve) => setTimeout(resolve, 1));
    if (page.tauri.frames.length === last && !page.tauri.sendInFlight) {
      stable += 1;
    } else {
      stable = 0;
      last = page.tauri.frames.length;
    }
  }
}

async function settleSends() {
  for (let index = 0; index < 3; index += 1) {
    await new Promise((resolve) => setTimeout(resolve, 0));
  }
}

function setDocumentHidden(page, hidden) {
  Object.defineProperty(page.document, "hidden", {
    configurable: true,
    get: () => hidden,
  });
  Object.defineProperty(page.document, "visibilityState", {
    configurable: true,
    get: () => (hidden ? "hidden" : "visible"),
  });
  page.document.dispatchEvent(new page.window.Event("visibilitychange"));
}

async function drainGattQueue(page, rounds = 400) {
  let stable = 0;
  let last = -1;
  for (let round = 0; round < rounds && stable < 8; round += 1) {
    await new Promise((resolve) => setTimeout(resolve, 0));
    if (page.bluetooth.frames.length === last) {
      stable += 1;
    } else {
      stable = 0;
      last = page.bluetooth.frames.length;
    }
  }
}

function sleep(ms) {
  return new Promise((resolve) => setTimeout(resolve, ms));
}

async function connect(page) {
  page.document.getElementById("bleConnect").click();
  await flushPageTasks();
}

function readConsoleErrors(page) {
  return page.page.virtualConsolePrinter.read()
    .filter((entry) => entry.level === "error")
    .map((entry) => entry.message);
}

let stateSequence = 100;

function emitState(page, state) {
  stateSequence = (stateSequence % 240) + 1;
  page.bluetooth.emit(page.Core.encodeFrame(
    page.Core.OP.STATE,
    stateSequence,
    page.Core.statePayload({
      schema: 19,
      bpm: 120,
      flags: page.Core.FLAGS.BLE_CONNECTED,
      ...state,
    }),
  ));
}

function paramFrames(page) {
  return page.bluetooth.frames
    .filter((frame) => frame.opcode === page.Core.OP.SET_PARAM)
    .map((frame) => {
      const view = new DataView(frame.payload.buffer, frame.payload.byteOffset);
      return { param: view.getUint16(0, true), value: view.getInt32(2, true) };
    });
}

function opcodesAfter(page, index) {
  return page.bluetooth.frames.slice(index).map((frame) => frame.opcode);
}

const MACRO_IDS = [
  "macroDensity", "macroMotion", "macroTension",
  "macroSpace", "macroDirt", "macroChaos",
];
const MACRO_LABELS = ["Density", "Motion", "Tension", "Space", "Dirt", "Chaos"];

function neutralMacros() {
  return [64, 64, 64, 64, 64, 64];
}

async function enablePerformMacros(page) {
  const toggle = page.document.getElementById("performMacrosEnabled");
  assert.ok(toggle, "the Perform mode toggle must exist");
  assert.equal(toggle.disabled, false, "the toggle must be available when connected");
  if (!toggle.checked) {
    toggle.click();
    await flushPageTasks();
  }
}

function controlRoot(page, id) {
  const root = page.document.getElementById(id);
  assert.ok(root, `${id} must exist`);
  assert.ok(root.driftControl, `${id} must expose its control API`);
  return root;
}

function surfaceOf(page, id) {
  const surface = controlRoot(page, id).querySelector('[role="slider"]');
  assert.ok(surface, `${id} must expose a slider surface`);
  return surface;
}

function valueButtonOf(page, id) {
  const button = controlRoot(page, id).querySelector(".ctl-value");
  assert.ok(button, `${id} must expose a value display`);
  return button;
}

function valueTextOf(page, id) {
  return valueButtonOf(page, id).textContent;
}

function entryOf(page, id) {
  return controlRoot(page, id).querySelector(".ctl-entry");
}

function pointerEvent(page, type, props = {}) {
  const EventClass = page.window.PointerEvent || page.window.MouseEvent;
  return new EventClass(type, {
    bubbles: true,
    cancelable: true,
    button: 0,
    pointerId: 9,
    ...props,
  });
}

function keyEvent(page, keyName, props = {}) {
  return new page.window.KeyboardEvent("keydown", {
    key: keyName,
    bubbles: true,
    cancelable: true,
    ...props,
  });
}

function wheelEvent(page, deltaY) {
  return new page.window.WheelEvent("wheel", {
    bubbles: true,
    cancelable: true,
    deltaY,
  });
}

test("page boots into Perform with six workspace navigation options", async () => {
  const page = await loadPage();
  try {
    assert.deepEqual(page.consoleErrors, []);
    assert.equal(page.document.querySelectorAll("script[src]").length, 0);
    assert.equal(page.document.querySelectorAll("link[rel='stylesheet']").length, 0);
    const nav = page.document.getElementById("workspace-nav");
    assert.ok(nav, "workspace navigation must exist");
    const labels = [...nav.querySelectorAll("button")].map((button) =>
      button.textContent.trim());
    assert.deepEqual(labels, [
      "Perform",
      "Sequencer",
      "Sound",
      "FX & Mod",
      "Scenes",
      "Diagnostics",
    ]);
    const workspaces = {
      perform: page.document.getElementById("workspace-perform"),
      sequencer: page.document.getElementById("workspace-sequencer"),
      sound: page.document.getElementById("workspace-sound"),
      fx: page.document.getElementById("workspace-fx"),
      scenes: page.document.getElementById("workspace-scenes"),
      diagnostics: page.document.getElementById("workspace-diagnostics"),
    };
    for (const [name, workspace] of Object.entries(workspaces)) {
      assert.ok(workspace, `${name} workspace must exist`);
    }
    assert.equal(workspaces.perform.hidden, false);
    for (const [name, workspace] of Object.entries(workspaces)) {
      if (name !== "perform") {
        assert.equal(workspace.hidden, true, `${name} must start hidden`);
      }
    }
    const selected = nav.querySelector('[aria-current="page"]');
    assert.equal(selected.textContent.trim(), "Perform");
  } finally {
    await page.close();
  }
});

test("mock transport records frames and drives state and connection lifecycle", async () => {
  const page = await loadPage();
  try {
    page.document.getElementById("bleConnect").click();
    await flushPageTasks();
    const opcodes = page.bluetooth.frames.map((frame) => frame.opcode);
    for (const expected of [
      page.Core.OP.GET_STATE,
      page.Core.OP.GET_LANE,
      page.Core.OP.GET_TEXTURE_LANE,
      page.Core.OP.GET_PERCUSSION_LANE,
      page.Core.OP.SCENE_SLOT_INFO,
    ]) {
      assert.ok(opcodes.includes(expected), `connection must request ${expected}`);
    }
    assert.match(page.document.getElementById("statusText").textContent,
      /Bluetooth connected/);
    assert.equal(page.document.getElementById("play").disabled, false);
    const state = {
      schema: 19,
      bpm: 137,
      flags: page.Core.FLAGS.PLAYING | page.Core.FLAGS.BLE_CONNECTED,
    };
    page.bluetooth.emit(page.Core.encodeFrame(
      page.Core.OP.STATE,
      240,
      page.Core.statePayload(state),
    ));
    assert.equal(page.document.getElementById("tempoOut").textContent, "137 BPM");
    const framesBeforeDrop = page.bluetooth.frames.length;
    page.bluetooth.dropConnection();
    await flushPageTasks();
    assert.equal(page.bluetooth.frames.length, framesBeforeDrop);
    assert.equal(page.document.getElementById("play").disabled, true);
    assert.match(page.document.getElementById("statusText").textContent,
      /Bluetooth disconnected/);
    assert.equal(page.document.getElementById("reconnect").disabled, false);
    page.document.getElementById("reconnect").click();
    await flushPageTasks();
    assert.match(page.document.getElementById("statusText").textContent,
      /Bluetooth connected/);
    assert.equal(page.document.getElementById("play").disabled, false);
  } finally {
    await page.close();
  }
});

test("native page drives connect, state, link loss, reconnect and disconnect",
  async () => {
    const page = await loadNativePage();
    try {
      assert.deepEqual(page.consoleErrors, []);
      assert.equal(page.document.getElementById("serialConnect").hidden, true);
      page.document.getElementById("bleConnect").click();
      await waitForStatus(page, /Bluetooth connected/);
      await waitForNativeIdle(page);

      assert.equal(page.tauri.connectArgs.service, page.Core.SERVICE);
      assert.equal(page.tauri.connectArgs.command, page.Core.COMMAND);
      assert.equal(page.tauri.connectArgs.stateUuid, page.Core.STATE);
      const opcodes = page.tauri.frames.map((frame) => frame.opcode);
      for (const expected of [
        page.Core.OP.GET_STATE,
        page.Core.OP.GET_LANE,
        page.Core.OP.GET_TEXTURE_LANE,
        page.Core.OP.GET_PERCUSSION_LANE,
        page.Core.OP.SCENE_SLOT_INFO,
      ]) {
        assert.ok(opcodes.includes(expected),
          `native connection must request ${expected}`);
      }
      for (const payload of page.tauri.rawSendPayloads) {
        assert.ok(payload instanceof Uint8Array ||
          payload instanceof page.window.Uint8Array,
        "native sends must stay raw binary");
        assert.equal(Array.isArray(payload), false);
      }

      page.tauri.emit(page.Core.encodeFrame(
        page.Core.OP.STATE,
        240,
        page.Core.statePayload({
          schema: 19,
          bpm: 137,
          flags: page.Core.FLAGS.PLAYING | page.Core.FLAGS.BLE_CONNECTED,
        }),
      ));
      assert.equal(page.document.getElementById("tempoOut").textContent,
        "137 BPM");

      page.tauri.dropConnection();
      await waitForStatus(page, /Bluetooth disconnected/);
      assert.equal(page.document.getElementById("play").disabled, true);
      assert.equal(page.document.getElementById("reconnect").disabled, false);
      const droppedWarnings = () => [...page.document.getElementById("log")
        .querySelectorAll("div")]
        .filter((line) => line.textContent.includes("link dropped"));
      assert.equal(droppedWarnings().length, 1,
        "link loss must be reported exactly once");

      page.document.getElementById("reconnect").click();
      await waitForStatus(page, /Bluetooth connected/);
      assert.equal(page.document.getElementById("play").disabled, false);
      await waitForNativeIdle(page);
      const connects = page.tauri.invocations
        .filter((entry) => entry.command === "ble_connect").length;
      assert.equal(connects, 2, "manual reconnect must open a new native link");
      assert.deepEqual(page.tauri.connectDeviceIds, ["drift-1", "drift-1"],
        "reconnect must use the device from the dropped link without a picker");

      const framesBeforeDisconnect = page.tauri.frames.length;
      page.document.getElementById("disconnect").click();
      await waitForStatus(page, /Disconnected/);
      assert.equal(page.tauri.disconnectCount, 1);
      assert.equal(page.tauri.frames.length, framesBeforeDisconnect,
        "manual disconnect must not send a protocol frame");
      assert.equal(page.tauri.frames.some((frame) =>
        frame.opcode === page.Core.OP.SET_TRANSPORT), false,
        "manual disconnect must never send Stop");
      assert.equal(droppedWarnings().length, 1,
        "manual disconnect must not add a link-loss warning");
      assert.ok([...page.document.getElementById("log")
        .querySelectorAll("div")].some((line) =>
        line.textContent.includes("Disconnected without stopping audio")),
        "manual disconnect must state that audio continues");
      assert.equal(page.tauri.listenerCount(), 0);
    } finally {
      await page.close();
    }
  });

test("native page requests one fresh State when the webview becomes visible",
  async () => {
    const page = await loadNativePage();
    try {
      page.document.getElementById("bleConnect").click();
      await waitForStatus(page, /Bluetooth connected/);
      await waitForNativeIdle(page);

      page.document
        .querySelector("#workspace-nav [data-workspace='sequencer']").click();
      const lane = page.document.querySelector(
        "#laneSelector button[data-lane='2']");
      lane.click();

      const counts = () => {
        const byOpcode = new Map();
        for (const frame of page.tauri.frames) {
          byOpcode.set(frame.opcode, (byOpcode.get(frame.opcode) ?? 0) + 1);
        }
        return byOpcode;
      };
      const before = counts();
      const framesBefore = page.tauri.frames.length;

      setDocumentHidden(page, true);
      await new Promise((resolve) => setTimeout(resolve, 120));
      assert.equal(page.tauri.frames.length, framesBefore,
        "no protocol request may run while the webview is hidden");
      assert.equal(page.tauri.scanCount, 1,
        "becoming hidden must not start a scan");

      setDocumentHidden(page, false);
      await waitForNativeIdle(page);

      const after = counts();
      assert.equal((after.get(page.Core.OP.GET_STATE) ?? 0) -
        (before.get(page.Core.OP.GET_STATE) ?? 0), 1,
      "resuming must request exactly one fresh State");
      for (const opcode of [
        page.Core.OP.GET_LANE,
        page.Core.OP.GET_TEXTURE_LANE,
        page.Core.OP.GET_PERCUSSION_LANE,
      ]) {
        assert.ok((after.get(opcode) ?? 0) > (before.get(opcode) ?? 0),
          "resuming must refresh lane information");
      }
      assert.equal((after.get(page.Core.OP.SCENE_SLOT_INFO) ?? 0) -
        (before.get(page.Core.OP.SCENE_SLOT_INFO) ?? 0), 1,
      "resuming must refresh the Scene slot information once");

      assert.deepEqual(page.tauri.connectDeviceIds, ["drift-1"],
        "resuming must not reconnect on its own");
      assert.equal(page.document.getElementById("workspace-sequencer").hidden,
        false, "resuming must keep the current workspace");
      assert.equal(lane.getAttribute("aria-pressed"), "true",
        "resuming must keep the selected lane");
      assert.equal(page.tauri.frames.some((frame) =>
        frame.opcode === page.Core.OP.SET_TRANSPORT), false,
        "resuming must never send Stop");
      assert.deepEqual(page.consoleErrors, []);
    } finally {
      await page.close();
    }
  });

test("native page picker lists scanned instruments with RSSI and connects the chosen id",
  async () => {
    const devices = [
      { id: "drift-a", name: "DRIFT Studio", rssi: -46 },
      { id: "drift-b", name: "DRIFT Basement", rssi: -61 },
      { id: "drift-c", name: "DRIFT Practice", rssi: -78 },
    ];
    const page = await loadNativePage({ scanResults: devices });
    try {
      assert.deepEqual(page.consoleErrors, []);
      page.document.getElementById("bleConnect").click();
      await waitForStatus(page, /Choose a DRIFT instrument/);

      const dialog = page.document.getElementById("devicePicker");
      const modal = dialog.querySelector("[role='dialog']");
      assert.equal(dialog.hidden, false, "the picker must be visible");
      assert.equal(modal.getAttribute("aria-modal"), "true");
      assert.equal(modal.getAttribute("aria-labelledby"), "devicePickerTitle");
      assert.equal(
        page.document.getElementById("devicePickerTitle").textContent,
        "Choose a DRIFT instrument",
      );
      assert.equal(page.document.activeElement?.dataset?.deviceId, "drift-a",
        "focus must move into the dialog");

      const buttons = [...page.document
        .querySelectorAll("#devicePickerList button[data-device-id]")];
      assert.equal(buttons.length, 3, "every scanned instrument must be listed");
      for (const device of devices) {
        const button = buttons.find((entry) =>
          entry.dataset.deviceId === device.id);
        assert.ok(button, `the picker must list ${device.id}`);
        assert.match(button.textContent, new RegExp(device.name));
        assert.ok(button.textContent.includes(`${device.rssi} dBm`),
          "the picker must show the signal strength in dBm");
      }

      buttons.find((entry) => entry.dataset.deviceId === "drift-b").click();
      await waitForStatus(page, /Bluetooth connected/);
      await waitForNativeIdle(page);

      assert.equal(dialog.hidden, true, "choosing must close the picker");
      assert.deepEqual(page.tauri.connectDeviceIds, ["drift-b"],
        "exactly the chosen instrument id must be connected");
      assert.equal(page.tauri.scanCount, 1);
      const stored = JSON.parse(
        page.window.localStorage.getItem(REMEMBERED_DEVICE_KEY));
      assert.deepEqual(stored, { id: "drift-b", name: "DRIFT Basement" },
        "the chosen instrument must be remembered by id and name only");
      assert.equal(page.tauri.frames.some((frame) =>
        frame.opcode === page.Core.OP.SET_TRANSPORT), false,
        "picking and connecting must never send Stop");
    } finally {
      await page.close();
    }
  });

test("native page picker Cancel and Escape connect nothing", async () => {
  const page = await loadNativePage({
    scanResults: [
      { id: "drift-a", name: "DRIFT Studio", rssi: -46 },
      { id: "drift-b", name: "DRIFT Basement", rssi: -61 },
    ],
  });
  try {
    const dialog = page.document.getElementById("devicePicker");
    page.document.getElementById("bleConnect").click();
    await waitForStatus(page, /Choose a DRIFT instrument/);
    page.document.getElementById("devicePickerCancel").click();
    await waitForStatus(page, /Bluetooth unavailable/);

    assert.equal(dialog.hidden, true);
    assert.deepEqual(page.tauri.connectDeviceIds, [],
      "Cancel must not start a connection");
    assert.equal(page.document.activeElement?.id, "bleConnect",
      "focus must return to Connect after Cancel");
    const logLines = () => [...page.document.getElementById("log")
      .querySelectorAll("div")].map((line) => line.textContent);
    assert.ok(logLines().some((line) =>
      line.includes("Bluetooth connection cancelled")),
      "Cancel must leave a clear message");
    assert.equal(page.tauri.frames.length, 0,
      "cancelling must not send any protocol frame");

    page.document.getElementById("bleConnect").click();
    await waitForStatus(page, /Choose a DRIFT instrument/);
    const active = page.document.activeElement;
    active.dispatchEvent(new page.window.KeyboardEvent("keydown", {
      key: "Escape",
      bubbles: true,
      cancelable: true,
    }));
    await waitForStatus(page, /Bluetooth unavailable/);
    assert.equal(dialog.hidden, true, "Escape must close the picker");
    assert.deepEqual(page.tauri.connectDeviceIds, [],
      "Escape must not start a connection");
    assert.equal(page.tauri.frames.length, 0);
  } finally {
    await page.close();
  }
});

test("native page connects a single instrument directly without a picker",
  async () => {
    const page = await loadNativePage();
    try {
      const dialog = page.document.getElementById("devicePicker");
      page.document.getElementById("bleConnect").click();
      await waitForStatus(page, /Bluetooth connected/);
      await waitForNativeIdle(page);
      assert.equal(dialog.hidden, true,
        "one instrument must not open the picker");
      assert.deepEqual(page.tauri.connectDeviceIds, ["drift-1"]);
      assert.equal(page.tauri.scanCount, 1);
      assert.equal(page.tauri.frames.some((frame) =>
        frame.opcode === page.Core.OP.SET_TRANSPORT), false);
    } finally {
      await page.close();
    }
  });

test("native page offers Reconnect for the remembered instrument on launch",
  async () => {
    const page = await loadNativePage({
      scanResults: [
        { id: "drift-last", name: "DRIFT Rehearsal", rssi: -52 },
        { id: "drift-other", name: "DRIFT Other", rssi: -70 },
      ],
      rememberedDevice: { id: "drift-last", name: "DRIFT Rehearsal" },
    });
    try {
      assert.deepEqual(page.consoleErrors, []);
      assert.equal(page.document.getElementById("reconnect").disabled, false,
        "a remembered instrument must offer Reconnect on launch");
      assert.equal(page.tauri.scanCount, 0,
        "launch must not scan or connect automatically");

      page.document.getElementById("reconnect").click();
      await waitForStatus(page, /Bluetooth connected/);
      await waitForNativeIdle(page);

      assert.deepEqual(page.tauri.connectDeviceIds, ["drift-last"],
        "Reconnect must use the remembered device id");
      assert.equal(page.tauri.scanCount, 0,
        "Reconnect must not scan for a device");
      assert.equal(page.document.getElementById("devicePicker").hidden, true,
        "Reconnect must not open the picker");
      assert.equal(page.tauri.frames.some((frame) =>
        frame.opcode === page.Core.OP.SET_TRANSPORT), false,
        "Reconnect must never send Stop");
    } finally {
      await page.close();
    }
  });

test("native page keeps the workspace and selected lane across link loss and reconnect",
  async () => {
    const page = await loadNativePage({
      scanResults: [
        { id: "drift-a", name: "DRIFT Studio", rssi: -46 },
        { id: "drift-b", name: "DRIFT Basement", rssi: -61 },
      ],
    });
    try {
      page.document.getElementById("bleConnect").click();
      await waitForStatus(page, /Choose a DRIFT instrument/);
      page.document
        .querySelector("#devicePickerList button[data-device-id='drift-a']")
        .click();
      await waitForStatus(page, /Bluetooth connected/);
      await waitForNativeIdle(page);

      page.document
        .querySelector("#workspace-nav [data-workspace='sequencer']").click();
      const lane = page.document.querySelector(
        "#laneSelector button[data-lane='2']");
      assert.ok(lane, "the sequencer must expose its lane selector");
      lane.click();
      assert.equal(lane.getAttribute("aria-pressed"), "true");
      assert.equal(page.document.getElementById("laneSelectionName").textContent,
        "T2");

      page.tauri.dropConnection();
      await waitForStatus(page, /Bluetooth disconnected/);
      assert.equal(page.document.getElementById("workspace-sequencer").hidden,
        false, "link loss must keep the current workspace");
      assert.equal(page.document
        .querySelector("#workspace-nav [data-workspace='sequencer']")
        .getAttribute("aria-current"), "page");
      assert.equal(lane.getAttribute("aria-pressed"), "true",
        "link loss must keep the selected lane");

      page.document.getElementById("reconnect").click();
      await waitForStatus(page, /Bluetooth connected/);
      await waitForNativeIdle(page);

      assert.equal(page.document.getElementById("workspace-sequencer").hidden,
        false, "reconnect must keep the same workspace");
      assert.equal(page.document
        .querySelector("#workspace-nav [data-workspace='sequencer']")
        .getAttribute("aria-current"), "page");
      assert.equal(lane.getAttribute("aria-pressed"), "true",
        "reconnect must keep the selected lane");
      assert.deepEqual(page.tauri.connectDeviceIds, ["drift-a", "drift-a"]);
      assert.equal(page.tauri.frames.some((frame) =>
        frame.opcode === page.Core.OP.SET_TRANSPORT), false,
        "link loss and reconnect must never send Stop");
    } finally {
      await page.close();
    }
  });

test("native page reports an empty scan and Android uses the same GATT link",
  async () => {
    const empty = await loadNativePage({ noDevices: true });
    try {
      empty.document.getElementById("bleConnect").click();
      await waitForStatus(empty, /Bluetooth unavailable/);
      const lines = [...empty.document.getElementById("log")
        .querySelectorAll("div")].map((line) => line.textContent);
      assert.ok(lines.some((line) =>
        line.includes("No DRIFT instrument was found")),
        "an empty scan must say that no instrument was found");
      assert.deepEqual(empty.tauri.connectDeviceIds, []);
    } finally {
      await empty.close();
    }

    const android = await loadNativePage({
      noDevices: true,
      userAgent: "Mozilla/5.0 (Linux; Android 14; Pixel 8) AppleWebKit/537.36",
    });
    try {
      assert.equal(android.document.getElementById("bleConnect").disabled, false,
        "Android must offer the same native GATT link as the desktop builds");
      android.document.getElementById("bleConnect").click();
      await waitForStatus(android, /Bluetooth unavailable/);
      const lines = [...android.document.getElementById("log")
        .querySelectorAll("div")].map((line) => line.textContent);
      assert.ok(lines.some((line) =>
        line.includes("No DRIFT instrument was found")),
        "Android must attempt a scan and report an empty result");
      assert.equal(android.tauri.scanCount, 1,
        "Android must start a real scan rather than show a placeholder");
      assert.deepEqual(android.tauri.connectDeviceIds, []);

      const panel = android.document.getElementById("androidPermissions");
      assert.equal(panel.hidden, false,
        "the Android permission rationale must be visible");
      const message = android.document.getElementById("androidPermissionMessage");
      assert.match(message.textContent, /Bluetooth permission/);
      assert.equal(message.getAttribute("role"), "status");
      assert.doesNotMatch(message.textContent, /not available in this Android build/,
        "the Android build must no longer describe the GATT link as missing");
    } finally {
      await android.close();
    }
  });

test("native page reports a refused connect with the bridge message", async () => {
  const page = await loadNativePage({
    failConnect:
      "The selected instrument does not expose the DRIFT service.",
  });
  try {
    page.document.getElementById("bleConnect").click();
    await waitForStatus(page, /Bluetooth unavailable/);
    const failure = [...page.document.getElementById("log")
      .querySelectorAll("div")]
      .map((line) => line.textContent)
      .find((line) => line.includes("Bluetooth connection failed"));
    assert.ok(failure, "a refused connect must be reported");
    assert.match(failure, /does not expose the DRIFT service/);
    assert.equal(page.document.getElementById("play").disabled, true,
      "a refused connect must leave the disconnected controls disabled");
    assert.equal(page.tauri.frames.length, 0);
  } finally {
    await page.close();
  }
});

test("Web Bluetooth bursts stay serialized under Chrome's one-GATT-operation rule", async () => {
  const page = await loadPage({ strictGatt: true });
  const logLines = () => [...page.document.getElementById("log")
    .querySelectorAll("div")].map((line) => line.textContent);
  try {
    page.bluetooth.slotMask = 0x00a5;
    page.document.getElementById("bleConnect").click();
    await drainGattQueue(page);

    assert.equal(page.bluetooth.gattCollisions, 0,
      "no write may be rejected with GATT operation already in progress");
    assert.equal(logLines().some((line) =>
      line.includes("GATT operation already in progress")), false,
      "the page log must not surface GATT overlap failures");
    assert.equal(logLines().some((line) =>
      line.includes("Scene slot list failed")), false,
      "the slot list request must complete instead of failing");

    const opcodes = page.bluetooth.frames.map((frame) => frame.opcode);
    const expectedBurst = [
      page.Core.OP.GET_STATE,
      ...Array(4).fill(page.Core.OP.GET_LANE),
      ...Array(4).fill(page.Core.OP.GET_LANE),
      ...Array(8).fill(page.Core.OP.GET_TEXTURE_LANE),
      ...Array(16).fill(page.Core.OP.GET_PERCUSSION_LANE),
      page.Core.OP.SCENE_SLOT_INFO,
    ];
    assert.deepEqual(opcodes, expectedBurst,
      "the full connect command burst must reach the transport in order");

    const laneFrames = opcodes.map((opcode, index) => ({
      opcode, frame: page.bluetooth.frames[index],
    })).filter((entry) => entry.opcode === page.Core.OP.GET_LANE);
    const lanePayloads = laneFrames.map((entry) =>
      [...entry.frame.payload]);
    assert.deepEqual(lanePayloads, [
      [0, 0, 16], [0, 16, 16], [0, 32, 16], [0, 48, 16],
      [page.Core.LANE_HARMONIC_SECOND, 0, 16],
      [page.Core.LANE_HARMONIC_SECOND, 16, 16],
      [page.Core.LANE_HARMONIC_SECOND, 32, 16],
      [page.Core.LANE_HARMONIC_SECOND, 48, 16],
    ], "both harmonic lane requests must cover all 64 steps chunk by chunk");

    const texturePayloads = page.bluetooth.frames
      .filter((frame) => frame.opcode === page.Core.OP.GET_TEXTURE_LANE)
      .map((frame) => [...frame.payload]);
    assert.deepEqual(texturePayloads, [
      [0, 0, 16], [0, 16, 16], [0, 32, 16], [0, 48, 16],
      [1, 0, 16], [1, 16, 16], [1, 32, 16], [1, 48, 16],
    ], "both texture lane requests must cover all 64 steps chunk by chunk");

    const percussionPayloads = page.bluetooth.frames
      .filter((frame) => frame.opcode === page.Core.OP.GET_PERCUSSION_LANE)
      .map((frame) => [...frame.payload]);
    assert.equal(percussionPayloads.length, 16,
      "all four percussion lanes must be requested");
    assert.deepEqual(percussionPayloads.slice(0, 4), [
      [0, 0, 16], [0, 16, 16], [0, 32, 16], [0, 48, 16],
    ], "each percussion lane must be requested in 16-step chunks");

    const cells = [...page.document.querySelectorAll("#slotGrid .slot-cell")];
    assert.equal(cells.length, page.Core.SCENE_SLOT_COUNT);
    for (let slot = 0; slot < page.Core.SCENE_SLOT_COUNT; slot += 1) {
      const occupied = (0x00a5 & (1 << slot)) !== 0;
      assert.equal(cells[slot].dataset.occupied, String(occupied),
        `slot ${slot + 1} occupancy must come from the completed slot request`);
      assert.equal(cells[slot].textContent.includes(occupied ? "saved" : "empty"),
        true, `slot ${slot + 1} must state its occupancy in words`);
    }
    assert.equal(page.document.getElementById("sceneSlot").options[0].textContent,
      "1 *", "the slot picker must keep its occupied marker");

    await enablePerformMacros(page);
    const editStart = page.bluetooth.frames.length;
    emitState(page, {
      flags: page.Core.FLAGS.PLAYING | page.Core.FLAGS.BLE_CONNECTED,
      bpm: 126,
      macros: neutralMacros(),
    });
    assert.equal(page.document.getElementById("play").classList.contains("active"),
      true, "the transport must reflect the playing STATE");
    assert.equal(page.document.getElementById("tempoOut").textContent, "126 BPM",
      "the tempo readout must reflect the playing STATE");

    page.document.getElementById("play").click();
    await drainGattQueue(page);
    const density = surfaceOf(page, "macroDensity");
    density.dispatchEvent(pointerEvent(page, "pointerdown",
      { clientY: 300, pointerId: 21 }));
    density.dispatchEvent(pointerEvent(page, "pointermove",
      { clientY: 270, pointerId: 21 }));
    density.dispatchEvent(pointerEvent(page, "pointerup",
      { clientY: 270, pointerId: 21 }));
    assert.equal(valueTextOf(page, "macroDensity"), "70%");
    const pad = page.document.getElementById("notePads").querySelector("button");
    const note = Number(pad.dataset.note);
    pad.dispatchEvent(pointerEvent(page, "pointerdown", { pointerId: 81 }));
    pad.dispatchEvent(pointerEvent(page, "pointerup", { pointerId: 81 }));
    await sleep(150);
    await drainGattQueue(page);

    assert.equal(page.bluetooth.gattCollisions, 0,
      "play and edit flows must never overlap GATT writes");
    assert.deepEqual(opcodesAfter(page, editStart), [
      page.Core.OP.SET_TRANSPORT,
      page.Core.OP.NOTE_ON,
      page.Core.OP.NOTE_OFF,
      page.Core.OP.SET_PARAM,
    ], "play, note and macro commands must reach the transport without overlap");
    assert.deepEqual([...page.bluetooth.frames[editStart].payload],
      [1], "play must send SET_TRANSPORT with value 1");
    const burstTail = page.bluetooth.frames.slice(editStart);
    assert.deepEqual([...burstTail[1].payload], [note, 100],
      "the note press must send NOTE_ON with the pad velocity");
    assert.deepEqual([...burstTail[2].payload], [note],
      "the note release must send NOTE_OFF");
    const macroSends = burstTail
      .filter((frame) => frame.opcode === page.Core.OP.SET_PARAM)
      .map((frame) => {
        const view = new DataView(frame.payload.buffer, frame.payload.byteOffset);
        return { param: view.getUint16(0, true), value: view.getInt32(2, true) };
      });
    assert.deepEqual(macroSends, [{
      param: page.Core.macroParam(0),
      value: page.Core.macroToWire(70),
    }], "the debounced macro drag must send exactly its parameter operation");
    assert.equal(valueTextOf(page, "macroDensity"), "70%",
      "the UI must remain synchronized after the edit flows");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("workspace navigation is protocol silent and excludes hidden content from focus", async () => {
  const page = await loadPage();
  try {
    page.document.getElementById("bleConnect").click();
    await flushPageTasks();
    const state = {
      schema: 19,
      bpm: 120,
      flags: page.Core.FLAGS.PLAYING | page.Core.FLAGS.BLE_CONNECTED,
    };
    page.bluetooth.emit(page.Core.encodeFrame(
      page.Core.OP.STATE,
      241,
      page.Core.statePayload(state),
    ));
    const framesBeforeNavigation = page.bluetooth.frames.length;
    const nav = page.document.getElementById("workspace-nav");
    for (const button of nav.querySelectorAll("button")) {
      button.click();
    }
    assert.equal(page.bluetooth.frames.length, framesBeforeNavigation);
    assert.equal(page.document.getElementById("play").classList.contains("active"),
      true);
    const diagnostics = page.document.getElementById("workspace-diagnostics");
    assert.equal(diagnostics.hidden, false);
    assert.equal(nav.querySelector('[aria-current="page"]').textContent.trim(),
      "Diagnostics");
    const hiddenControl = page.document.getElementById("harmonicLevel");
    hiddenControl.focus();
    assert.notEqual(page.document.activeElement, hiddenControl);
    assert.equal(page.document.getElementById("workspace-perform").contains(
      page.document.activeElement), false);
  } finally {
    await page.close();
  }
});

test("existing controls move once into persistent shell and assigned workspaces", async () => {
  const page = await loadPage();
  try {
    const ids = [...page.document.querySelectorAll("[id]")].map((element) => element.id);
    const duplicateIds = ids.filter((id, index) => ids.indexOf(id) !== index);
    assert.deepEqual(duplicateIds, []);
    const markup = html.slice(0, html.indexOf("<script"));
    const sourceIds = [...markup.matchAll(/\sid="([^"]+)"/g)].map((match) => match[1]);
    for (const id of sourceIds) {
      const element = page.document.getElementById(id);
      assert.ok(element, `${id} must remain present after shell construction`);
      assert.equal(element.isConnected, true, `${id} must remain connected`);
    }
    const expectedWorkspaces = {
      macroDensity: "workspace-perform",
      notePads: "workspace-perform",
      laneSteps: "workspace-sequencer",
      texLane1Steps: "workspace-sequencer",
      percLanes: "workspace-sequencer",
      laneSelector: "workspace-sequencer",
      rhythmLaneLabel: "workspace-sequencer",
      texLevel: "workspace-sound",
      percVoices: "workspace-sound",
      harmonicLevel: "workspace-sound",
      filterEnvAmount: "workspace-sound",
      delayTime: "workspace-fx",
      reverbSize: "workspace-fx",
      modMatrix: "workspace-fx",
      factoryScene: "workspace-scenes",
      sceneSlot: "workspace-scenes",
      diag: "workspace-diagnostics",
      tone: "workspace-diagnostics",
      log: "workspace-diagnostics",
    };
    for (const [id, workspaceId] of Object.entries(expectedWorkspaces)) {
      const element = page.document.getElementById(id);
      assert.ok(element, `${id} must remain present`);
      assert.equal(element.closest(`#${workspaceId}`) !== null, true,
        `${id} must live in ${workspaceId}`);
    }
    for (const id of ["play", "tempo", "level", "variationButtons", "masterVolume", "panic"]) {
      const element = page.document.getElementById(id);
      assert.equal(element.closest("#transport-bar") !== null, true,
        `${id} must remain in the persistent transport bar`);
    }
    for (const id of ["status", "bleConnect", "serialConnect", "reconnect", "disconnect"]) {
      const element = page.document.getElementById(id);
      assert.equal(element.closest("#workspace-root") !== null, false,
        `${id} must remain in the persistent connection header`);
    }
    assert.equal(page.document.querySelectorAll("#workspace-root > .grid").length, 0);
    assert.equal(page.document.getElementById("notePads").childElementCount > 0, true);
    assert.equal(page.document.getElementById("workspace-diagnostics").hidden, true);
    const diagnosticsHint = [...page.document.querySelectorAll(
      "#workspace-diagnostics .hint")].find((hint) =>
      hint.textContent.includes("Bluetooth notifications are limited"));
    assert.ok(diagnosticsHint, "diagnostics connection guidance must remain reachable");
  } finally {
    await page.close();
  }
});

test("Perform mode bypasses preset macros until explicitly enabled", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    const toggle = page.document.getElementById("performMacrosEnabled");
    assert.ok(toggle, "Perform must expose the macro mode toggle");
    assert.equal(toggle.checked, false, "Perform mode must start off");
    const before = paramFrames(page).length;
    emitState(page, { macros: [102, 64, 64, 64, 64, 13] });
    await flushPageTasks();
    assert.equal(toggle.checked, false);
    assert.equal(valueTextOf(page, "macroDensity"), "50%");
    assert.equal(valueTextOf(page, "macroChaos"), "50%");
    assert.equal(page.document.getElementById("macroStatus").textContent,
      "Off · neutral 50%");
    assert.equal(controlRoot(page, "macroDensity").driftControl.disabled, true,
      "macro knobs must be locked while Perform mode is off");
    let macroFrames = paramFrames(page).slice(before).filter(
      (frame) => frame.param >= page.Core.macroParam(0) &&
        frame.param <= page.Core.macroParam(page.Core.MACRO_COUNT - 1));
    assert.equal(macroFrames.length, page.Core.MACRO_COUNT,
      "the initial off state must force all six macros to neutral");
    assert.deepEqual(macroFrames.map((frame) => frame.value),
      neutralMacros());

    const beforeEnable = paramFrames(page).length;
    await enablePerformMacros(page);
    assert.equal(toggle.checked, true);
    assert.equal(controlRoot(page, "macroDensity").driftControl.disabled, false);
    assert.equal(valueTextOf(page, "macroDensity"), "80%");
    assert.equal(valueTextOf(page, "macroChaos"), "10%");
    assert.equal(page.document.getElementById("macroStatus").textContent,
      "2 shaped");
    macroFrames = paramFrames(page).slice(beforeEnable).filter(
      (frame) => frame.param >= page.Core.macroParam(0) &&
        frame.param <= page.Core.macroParam(page.Core.MACRO_COUNT - 1));
    assert.deepEqual(macroFrames.map((frame) => frame.value),
      [102, 64, 64, 64, 64, 13],
      "enabling Perform mode must restore the preset macro values");

    page.document.getElementById("performSceneLoad").click();
    await flushPageTasks();
    assert.equal(toggle.checked, false,
      "loading a preset must reset Perform mode to off");
    assert.equal(controlRoot(page, "macroDensity").driftControl.disabled, true);
    emitState(page, { macros: [38, 64, 76, 64, 64, 64] });
    await flushPageTasks();
    assert.equal(valueTextOf(page, "macroDensity"), "50%");
    assert.equal(valueTextOf(page, "macroTension"), "50%");
    await enablePerformMacros(page);
    assert.equal(valueTextOf(page, "macroDensity"), "30%");
    assert.equal(valueTextOf(page, "macroTension"), "60%",
      "enabling after a preset load must use that preset's macros");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Perform macros render as large knobs with neutral marks and accessible values", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    await enablePerformMacros(page);
    emitState(page, { macros: neutralMacros() });
    MACRO_IDS.forEach((id, index) => {
      const root = controlRoot(page, id);
      assert.equal(root.classList.contains("ctl"), true);
      assert.equal(root.classList.contains("ctl-knob"), true);
      assert.equal(root.classList.contains("ctl-size-large"), true,
        `${id} must use the large knob presentation`);
      assert.equal(root.closest("#workspace-perform") !== null, true,
        `${id} must live in the Perform workspace`);
      const surface = surfaceOf(page, id);
      assert.equal(surface.getAttribute("aria-label"), MACRO_LABELS[index]);
      assert.equal(surface.getAttribute("aria-valuemin"), "0");
      assert.equal(surface.getAttribute("aria-valuemax"), "100");
      assert.equal(surface.getAttribute("aria-valuenow"), "50");
      assert.equal(surface.getAttribute("aria-valuetext"), "50%");
      assert.equal(valueTextOf(page, id), "50%");
      assert.ok(surface.querySelector(".ctl-neutral-mark"),
        `${id} must mark its neutral midpoint`);
      assert.equal(root.classList.contains("is-non-neutral"), false,
        `${id} at neutral must not show a shaped state`);
    });
    assert.equal(page.document.getElementById("macroStatus").textContent,
      "Neutral");
    emitState(page, { macros: [102, 64, 64, 64, 64, 13] });
    assert.equal(valueTextOf(page, "macroDensity"), "80%");
    assert.equal(surfaceOf(page, "macroDensity").getAttribute("aria-valuenow"),
      "80");
    assert.equal(controlRoot(page, "macroDensity").classList.contains(
      "is-non-neutral"), true);
    assert.equal(valueTextOf(page, "macroChaos"), "10%");
    assert.equal(page.document.getElementById("macroStatus").textContent,
      "2 shaped");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Macro knob vertical drag and fine-adjust drag send parameter operations", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    await enablePerformMacros(page);
    emitState(page, { macros: neutralMacros() });
    const density = surfaceOf(page, "macroDensity");
    density.dispatchEvent(pointerEvent(page, "pointerdown",
      { clientY: 300, pointerId: 21 }));
    density.dispatchEvent(pointerEvent(page, "pointermove",
      { clientY: 270, pointerId: 21 }));
    density.dispatchEvent(pointerEvent(page, "pointerup",
      { clientY: 270, pointerId: 21 }));
    assert.equal(valueTextOf(page, "macroDensity"), "70%");
    await sleep(90);
    let frames = paramFrames(page).filter((frame) =>
      frame.param === page.Core.macroParam(0));
    assert.deepEqual(frames[frames.length - 1], {
      param: page.Core.macroParam(0),
      value: page.Core.macroToWire(70),
    });
    density.dispatchEvent(pointerEvent(page, "pointerdown",
      { clientY: 400, pointerId: 22, shiftKey: true }));
    density.dispatchEvent(pointerEvent(page, "pointermove",
      { clientY: 360, pointerId: 22, shiftKey: true }));
    density.dispatchEvent(pointerEvent(page, "pointerup",
      { clientY: 360, pointerId: 22 }));
    assert.equal(valueTextOf(page, "macroDensity"), "75%");
    await sleep(90);
    frames = paramFrames(page).filter((frame) =>
      frame.param === page.Core.macroParam(0));
    assert.deepEqual(frames[frames.length - 1], {
      param: page.Core.macroParam(0),
      value: page.Core.macroToWire(75),
    });
    emitState(page, { macros: [25, 64, 64, 64, 64, 64] });
    assert.equal(valueTextOf(page, "macroDensity"), "20%",
      "external updates must render after the drag ends");
  } finally {
    await page.close();
  }
});

test("Knob keyboard changes, range extremes and wheel gating work", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    await enablePerformMacros(page);
    emitState(page, { macros: neutralMacros() });
    const density = surfaceOf(page, "macroDensity");
    density.focus();
    density.dispatchEvent(keyEvent(page, "ArrowUp"));
    assert.equal(valueTextOf(page, "macroDensity"), "52%");
    density.dispatchEvent(keyEvent(page, "ArrowUp", { shiftKey: true }));
    assert.equal(valueTextOf(page, "macroDensity"), "53%");
    density.dispatchEvent(keyEvent(page, "ArrowDown"));
    assert.equal(valueTextOf(page, "macroDensity"), "51%");
    density.dispatchEvent(keyEvent(page, "ArrowDown", { shiftKey: true }));
    assert.equal(valueTextOf(page, "macroDensity"), "50%");
    density.dispatchEvent(keyEvent(page, "PageUp"));
    assert.equal(valueTextOf(page, "macroDensity"), "60%");
    density.dispatchEvent(keyEvent(page, "Home"));
    assert.equal(valueTextOf(page, "macroDensity"), "0%");
    density.dispatchEvent(keyEvent(page, "End"));
    assert.equal(valueTextOf(page, "macroDensity"), "100%");
    density.dispatchEvent(keyEvent(page, "PageDown"));
    assert.equal(valueTextOf(page, "macroDensity"), "90%");
    const wheelConsumed = density.dispatchEvent(wheelEvent(page, -120));
    assert.equal(wheelConsumed, false,
      "wheel on a focused control must be consumed");
    assert.equal(valueTextOf(page, "macroDensity"), "92%");
    density.blur();
    const wheelPassed = density.dispatchEvent(wheelEvent(page, -120));
    assert.equal(wheelPassed, true,
      "wheel on an unfocused control must not hijack page scrolling");
    assert.equal(valueTextOf(page, "macroDensity"), "92%");
    await sleep(90);
    const frames = paramFrames(page).filter((frame) =>
      frame.param === page.Core.macroParam(0));
    assert.deepEqual(frames[frames.length - 1], {
      param: page.Core.macroParam(0),
      value: page.Core.macroToWire(92),
    });
  } finally {
    await page.close();
  }
});

test("Activating the value opens exact entry with validated commit and cancel", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    await enablePerformMacros(page);
    emitState(page, { macros: neutralMacros() });
    const entry = entryOf(page, "macroDensity");
    valueButtonOf(page, "macroDensity").click();
    assert.equal(entry.hidden, false,
      "activating the value must open exact numeric entry");
    assert.equal(page.document.activeElement, entry);
    entry.value = "73";
    entry.dispatchEvent(keyEvent(page, "Enter"));
    assert.equal(entry.hidden, true);
    assert.equal(valueTextOf(page, "macroDensity"), "73%");
    await sleep(90);
    let frames = paramFrames(page).filter((frame) =>
      frame.param === page.Core.macroParam(0));
    assert.deepEqual(frames[frames.length - 1], {
      param: page.Core.macroParam(0),
      value: page.Core.macroToWire(73),
    });
    for (const invalid of ["150", "-5", "62.5", "abc"]) {
      valueButtonOf(page, "macroDensity").click();
      assert.equal(entry.hidden, false);
      entry.value = invalid;
      entry.dispatchEvent(keyEvent(page, "Enter"));
      assert.equal(valueTextOf(page, "macroDensity"), "73%",
        `invalid input ${invalid} must not change the value`);
      await sleep(90);
      frames = paramFrames(page).filter((frame) =>
        frame.param === page.Core.macroParam(0));
      assert.deepEqual(frames[frames.length - 1], {
        param: page.Core.macroParam(0),
        value: page.Core.macroToWire(73),
      }, `invalid input ${invalid} must not send a device command`);
    }
    valueButtonOf(page, "macroDensity").click();
    entry.value = "64";
    entry.dispatchEvent(keyEvent(page, "Escape"));
    assert.equal(entry.hidden, true);
    assert.equal(valueTextOf(page, "macroDensity"), "73%");
  } finally {
    await page.close();
  }
});

test("Explicit reset restores declared neutral and default values", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    await enablePerformMacros(page);
    emitState(page, { macros: neutralMacros(), masterVolume: 32767 });
    const density = surfaceOf(page, "macroDensity");
    density.dispatchEvent(pointerEvent(page, "pointerdown",
      { clientY: 300, pointerId: 31 }));
    density.dispatchEvent(pointerEvent(page, "pointermove",
      { clientY: 270, pointerId: 31 }));
    density.dispatchEvent(pointerEvent(page, "pointerup",
      { clientY: 270, pointerId: 31 }));
    assert.equal(valueTextOf(page, "macroDensity"), "70%");
    density.dispatchEvent(new page.window.MouseEvent("dblclick",
      { bubbles: true, cancelable: true }));
    assert.equal(valueTextOf(page, "macroDensity"), "50%",
      "reset must restore the declared macro neutral");
    await sleep(90);
    let frames = paramFrames(page).filter((frame) =>
      frame.param === page.Core.macroParam(0));
    assert.deepEqual(frames[frames.length - 1], {
      param: page.Core.macroParam(0),
      value: page.Core.macroToWire(50),
    });
    const master = surfaceOf(page, "masterVolume");
    master.dispatchEvent(pointerEvent(page, "pointerdown",
      { clientY: 500, pointerId: 32 }));
    master.dispatchEvent(pointerEvent(page, "pointermove",
      { clientY: 550, pointerId: 32 }));
    master.dispatchEvent(pointerEvent(page, "pointerup",
      { clientY: 550, pointerId: 32 }));
    assert.equal(valueTextOf(page, "masterVolume"), "67%");
    master.dispatchEvent(new page.window.MouseEvent("dblclick",
      { bubbles: true, cancelable: true }));
    assert.equal(valueTextOf(page, "masterVolume"), "100%",
      "Master reset must restore the declared default, not the geometric centre");
    await sleep(90);
    frames = paramFrames(page).filter((frame) =>
      frame.param === page.Core.PARAM.MASTER_VOLUME);
    assert.deepEqual(frames[frames.length - 1], {
      param: page.Core.PARAM.MASTER_VOLUME,
      value: 32767,
    });
  } finally {
    await page.close();
  }
});

test("Incoming STATE respects focused, dragging and exact-entry sessions", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    await enablePerformMacros(page);
    emitState(page, { macros: neutralMacros() });
    const density = surfaceOf(page, "macroDensity");
    density.focus();
    emitState(page, { macros: [114, 64, 64, 64, 64, 64] });
    assert.equal(valueTextOf(page, "macroDensity"), "50%",
      "a focused control must keep its session value");
    density.blur();
    emitState(page, { macros: [114, 64, 64, 64, 64, 64] });
    assert.equal(valueTextOf(page, "macroDensity"), "90%",
      "external updates must render once the session ends");
    const motionEntry = entryOf(page, "macroMotion");
    valueButtonOf(page, "macroMotion").click();
    emitState(page, { macros: [114, 38, 64, 64, 64, 64] });
    assert.equal(valueTextOf(page, "macroMotion"), "50%",
      "an open exact entry must not be overwritten");
    motionEntry.value = "55";
    motionEntry.dispatchEvent(keyEvent(page, "Enter"));
    assert.equal(valueTextOf(page, "macroMotion"), "55%");
    await sleep(90);
    const motionFrames = paramFrames(page).filter((frame) =>
      frame.param === page.Core.macroParam(1));
    assert.deepEqual(motionFrames[motionFrames.length - 1], {
      param: page.Core.macroParam(1),
      value: page.Core.macroToWire(55),
    });
    surfaceOf(page, "macroMotion").blur();
    emitState(page, { macros: [114, 38, 64, 64, 64, 64] });
    assert.equal(valueTextOf(page, "macroMotion"), "30%");
    const space = surfaceOf(page, "macroSpace");
    space.dispatchEvent(pointerEvent(page, "pointerdown",
      { clientY: 220, pointerId: 41 }));
    emitState(page, { macros: [114, 38, 64, 19, 64, 64] });
    assert.equal(valueTextOf(page, "macroSpace"), "50%",
      "a dragging control must keep its session value");
    space.dispatchEvent(pointerEvent(page, "pointerup",
      { clientY: 220, pointerId: 41 }));
    emitState(page, { macros: [114, 38, 64, 19, 64, 64] });
    assert.equal(valueTextOf(page, "macroSpace"), "15%");
  } finally {
    await page.close();
  }
});

test("Pointer cancellation and lost pointer capture end drags cleanly", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    await enablePerformMacros(page);
    emitState(page, { macros: neutralMacros() });
    const dirt = surfaceOf(page, "macroDirt");
    dirt.dispatchEvent(pointerEvent(page, "pointerdown",
      { clientY: 300, pointerId: 51 }));
    dirt.dispatchEvent(pointerEvent(page, "pointermove",
      { clientY: 280, pointerId: 51 }));
    assert.equal(valueTextOf(page, "macroDirt"), "63%");
    dirt.dispatchEvent(pointerEvent(page, "pointercancel",
      { clientY: 280, pointerId: 51 }));
    emitState(page, { macros: [64, 64, 64, 64, 108, 64] });
    assert.equal(valueTextOf(page, "macroDirt"), "85%",
      "a cancelled drag must not block external updates");
    dirt.dispatchEvent(pointerEvent(page, "pointerup",
      { clientY: 280, pointerId: 51 }));
    assert.equal(valueTextOf(page, "macroDirt"), "85%");
    const chaos = surfaceOf(page, "macroChaos");
    chaos.dispatchEvent(pointerEvent(page, "pointerdown",
      { clientY: 300, pointerId: 52 }));
    chaos.dispatchEvent(new page.window.Event("lostpointercapture"));
    emitState(page, { macros: [64, 64, 64, 64, 108, 13] });
    assert.equal(valueTextOf(page, "macroChaos"), "10%",
      "a lost pointer capture must not leave the control dragging");
  } finally {
    await page.close();
  }
});

test("Master volume has one authoritative fader in the transport bar", async () => {
  const page = await loadPage();
  try {
    assert.equal(page.document.getElementById("performMasterVolume"), null,
      "the duplicate Perform master editor must be removed");
    const duplicates = page.document.querySelectorAll("[id='masterVolume']");
    assert.equal(duplicates.length, 1,
      "exactly one Master volume editor may exist");
    const root = controlRoot(page, "masterVolume");
    assert.equal(root.classList.contains("ctl-fader"), true);
    assert.equal(root.classList.contains("ctl-size-medium"), true);
    assert.equal(root.closest("#transport-bar") !== null, true,
      "the master fader must live in the persistent transport bar");
    const surface = surfaceOf(page, "masterVolume");
    assert.equal(surface.getAttribute("aria-label"), "Master volume");
    assert.equal(surface.getAttribute("aria-valuemin"), "0");
    assert.equal(surface.getAttribute("aria-valuemax"), "100");
    assert.equal(valueTextOf(page, "masterVolume"), "100%");
    assert.ok(html.includes("ctl-size-compact"),
      "the control system must define a compact presentation");
    await connect(page);
    emitState(page, { masterVolume: 13107 });
    assert.equal(valueTextOf(page, "masterVolume"), "40%");
    emitState(page, { masterVolume: 13107, masterPeak: 500 });
    assert.equal(page.document.getElementById("masterActivity").textContent,
      "peak 500");
    surface.dispatchEvent(pointerEvent(page, "pointerdown",
      { clientY: 400, pointerId: 61 }));
    surface.dispatchEvent(pointerEvent(page, "pointermove",
      { clientY: 350, pointerId: 61 }));
    surface.dispatchEvent(pointerEvent(page, "pointerup",
      { clientY: 350, pointerId: 61 }));
    assert.equal(valueTextOf(page, "masterVolume"), "73%");
    await sleep(90);
    const masterFrames = paramFrames(page).filter((frame) =>
      frame.param === page.Core.PARAM.MASTER_VOLUME);
    assert.deepEqual(masterFrames[masterFrames.length - 1], {
      param: page.Core.PARAM.MASTER_VOLUME,
      value: Math.round((73 * 32767) / 100),
    });
  } finally {
    await page.close();
  }
});

test("Disabled controls reject interaction and expose disabled state", async () => {
  const page = await loadPage();
  try {
    const density = surfaceOf(page, "macroDensity");
    assert.equal(density.getAttribute("aria-disabled"), "true");
    assert.equal(density.tabIndex, -1);
    assert.equal(controlRoot(page, "macroDensity").classList.contains(
      "is-disabled"), true);
    assert.equal(controlRoot(page, "macroDensity").driftControl.disabled, true);
    await connect(page);
    await enablePerformMacros(page);
    emitState(page, { macros: neutralMacros() });
    assert.equal(density.getAttribute("aria-disabled"), "false");
    assert.equal(density.tabIndex, 0);
    page.bluetooth.dropConnection();
    await flushPageTasks();
    assert.equal(density.getAttribute("aria-disabled"), "true");
    const framesBefore = page.bluetooth.frames.length;
    density.dispatchEvent(pointerEvent(page, "pointerdown",
      { clientY: 300, pointerId: 71 }));
    density.dispatchEvent(pointerEvent(page, "pointermove",
      { clientY: 250, pointerId: 71 }));
    density.dispatchEvent(pointerEvent(page, "pointerup",
      { clientY: 250, pointerId: 71 }));
    density.dispatchEvent(keyEvent(page, "ArrowUp"));
    density.dispatchEvent(wheelEvent(page, -120));
    density.dispatchEvent(new page.window.MouseEvent("dblclick",
      { bubbles: true, cancelable: true }));
    valueButtonOf(page, "macroDensity").click();
    assert.equal(entryOf(page, "macroDensity").hidden, true,
      "exact entry must stay closed on a disabled control");
    assert.equal(valueTextOf(page, "macroDensity"), "50%");
    assert.equal(page.bluetooth.frames.length, framesBefore,
      "disabled controls must not produce device commands");
    assert.equal(surfaceOf(page, "masterVolume").getAttribute("aria-disabled"),
      "true");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

function setValue(page, element, value, eventType = "change") {
  element.value = String(value);
  element.dispatchEvent(new page.window.Event(eventType, { bubbles: true }));
}

function framesOf(page, opcode) {
  return page.bluetooth.frames.filter((frame) => frame.opcode === opcode);
}

function lastFrameOf(page, opcode) {
  const frames = framesOf(page, opcode);
  assert.ok(frames.length > 0, `expected a frame with opcode ${opcode}`);
  return frames[frames.length - 1];
}

function lastParam(page, param) {
  const frames = paramFrames(page).filter((frame) => frame.param === param);
  assert.ok(frames.length > 0, `expected a SET_PARAM frame for ${param}`);
  return frames[frames.length - 1];
}

function variationButton(page, index) {
  const button = page.document.querySelector(
    `#variationButtons button[data-variation="${index}"]`);
  assert.ok(button, `variation button ${index} must exist`);
  return button;
}

test("Variation selection sends commands and distinguishes active from queued", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    assert.equal(variationButton(page, 0).dataset.state, "active");
    assert.equal(variationButton(page, 0).getAttribute("aria-pressed"), "true");
    assert.equal(variationButton(page, 1).dataset.state, "idle");
    emitState(page, { variationActive: 1, variationRequested: 2 });
    assert.equal(variationButton(page, 1).dataset.state, "active");
    assert.equal(variationButton(page, 2).dataset.state, "queued");
    assert.equal(variationButton(page, 2).classList.contains("queued"), true);
    assert.equal(variationButton(page, 0).dataset.state, "idle");
    assert.equal(page.document.getElementById("variationStatus").textContent,
      "B active, C at bar");
    emitState(page, { variationActive: 3 });
    assert.equal(page.document.getElementById("variationStatus").textContent,
      "D active");
    variationButton(page, 0).click();
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.VARIATION_SELECT), {
      param: page.Core.PARAM.VARIATION_SELECT,
      value: 0,
    });
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Probability variation setup stays complete inside the advanced disclosure", async () => {
  const page = await loadPage();
  try {
    const details = page.document.getElementById("variationAdvanced");
    assert.equal(details.tagName, "DETAILS",
      "advanced variation setup must be a disclosure");
    for (const id of ["variationMode", "variationProbability", "variationSeed",
      "variationSeedRandomize"]) {
      const element = page.document.getElementById(id);
      assert.ok(element, `${id} must remain present`);
      assert.equal(element.closest("#variationAdvanced") !== null, true,
        `${id} must live in the advanced variation disclosure`);
    }
    await connect(page);
    emitState(page, { variationMode: 1, variationProbability: 40,
      variationSeed: 1234 });
    assert.equal(page.document.getElementById("variationMode").value, "1");
    assert.equal(page.document.getElementById("variationProbability").value,
      "40");
    assert.equal(page.document.getElementById("variationSeed").value, "1234");
    details.open = true;
    setValue(page, page.document.getElementById("variationMode"), "1");
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.VARIATION_MODE), {
      param: page.Core.PARAM.VARIATION_MODE,
      value: page.Core.VARIATION_MODE.PROBABILITY,
    });
    setValue(page, page.document.getElementById("variationProbability"), "60");
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.VARIATION_PROBABILITY), {
      param: page.Core.PARAM.VARIATION_PROBABILITY,
      value: 60,
    });
    setValue(page, page.document.getElementById("variationSeed"), "999");
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.VARIATION_SEED), {
      param: page.Core.PARAM.VARIATION_SEED,
      value: 999,
    });
    page.document.getElementById("variationSeedRandomize").click();
    await settleSends();
    const seedFrame = lastParam(page, page.Core.PARAM.VARIATION_SEED);
    const seedWire = seedFrame.value >>> 0;
    assert.ok(seedWire >= 0 && seedWire <= 0xffffffff,
      "a randomized variation seed must stay inside the 32-bit range");
    assert.equal(page.document.getElementById("variationSeed").value,
      String(seedWire));
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Generative summary, explicit Regenerate and advanced editor stay complete", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, { generativeSeed: 4242, generativeGeneration: 3 });
    assert.equal(page.document.getElementById("generativeStatus").textContent,
      "Seed locked · seed 4242 · generation 3");
    emitState(page, { generativeSeed: 4242, generativeGeneration: 4,
      generativePolicy: page.Core.GENERATIVE_POLICY.EVOLVE });
    assert.equal(page.document.getElementById("generativeStatus").textContent,
      "Evolving · seed 4242 · generation 4");
    const regenerate = page.document.getElementById("generativeRegenerate");
    assert.equal(regenerate.closest("#generativeAdvanced"), null,
      "Regenerate must stay explicit outside the advanced editor");
    regenerate.click();
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.GENERATIVE_REGENERATE), {
      param: page.Core.PARAM.GENERATIVE_REGENERATE,
      value: 1,
    });
    const details = page.document.getElementById("generativeAdvanced");
    assert.equal(details.tagName, "DETAILS");
    for (const id of ["generativeSeed", "generativeSeedRandomize",
      "generativeLockSeed", "generativeNoteLow", "generativeNoteHigh",
      "generativeDensity", "generativeMaxChange", "generativePhraseBars",
      "generativeFill", "generativeLocks", "generativeDegrees"]) {
      const element = page.document.getElementById(id);
      assert.ok(element, `${id} must remain present`);
      assert.equal(element.closest("#generativeAdvanced") !== null, true,
        `${id} must live in the advanced Generative editor`);
    }
    details.open = true;
    emitState(page, { generativeLockMask: 0x8000, generativeDegrees: 0x0fff,
      generativePolicy: page.Core.GENERATIVE_POLICY.EVOLVE });
    const lockAll = page.document.querySelector(
      "#generativeLocks input[data-bit='32768']");
    assert.equal(lockAll.checked, true,
      "the global lock must reflect the 0x8000 mask bit");
    setValue(page, page.document.getElementById("generativeSeed"), "777");
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.GENERATIVE_SEED), {
      param: page.Core.PARAM.GENERATIVE_SEED,
      value: 777,
    });
    page.document.getElementById("generativeSeedRandomize").click();
    await settleSends();
    const seedFrame = lastParam(page, page.Core.PARAM.GENERATIVE_SEED);
    assert.ok((seedFrame.value >>> 0) <= 0xffffffff);
    assert.deepEqual(lastParam(page, page.Core.PARAM.GENERATIVE_REGENERATE), {
      param: page.Core.PARAM.GENERATIVE_REGENERATE,
      value: 1,
    }, "randomizing the seed regenerates on request");
    const lockSeed = page.document.getElementById("generativeLockSeed");
    assert.equal(lockSeed.checked, false,
      "an evolving policy must show the lock toggle unchecked");
    lockSeed.checked = true;
    lockSeed.dispatchEvent(new page.window.Event("change", { bubbles: true }));
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.GENERATIVE_POLICY), {
      param: page.Core.PARAM.GENERATIVE_POLICY,
      value: page.Core.GENERATIVE_POLICY.REPEAT,
    });
    for (const [id, param, value] of [
      ["generativeNoteLow", page.Core.PARAM.GENERATIVE_NOTE_LOW, 40],
      ["generativeNoteHigh", page.Core.PARAM.GENERATIVE_NOTE_HIGH, 100],
      ["generativeDensity", page.Core.PARAM.GENERATIVE_DENSITY, 55],
      ["generativeMaxChange", page.Core.PARAM.GENERATIVE_MAX_CHANGE, 4],
      ["generativePhraseBars", page.Core.PARAM.GENERATIVE_PHRASE_BARS, 8],
      ["generativeFill", page.Core.PARAM.GENERATIVE_FILL, 45],
    ]) {
      setValue(page, page.document.getElementById(id), String(value));
      await settleSends();
      assert.deepEqual(lastParam(page, param), { param, value },
        `${id} must send its parameter`);
    }
    const harmonicOne = page.document.querySelector(
      "#generativeLocks input[data-bit='0']");
    harmonicOne.checked = true;
    harmonicOne.dispatchEvent(new page.window.Event("change", { bubbles: true }));
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.GENERATIVE_LOCK_MASK), {
      param: page.Core.PARAM.GENERATIVE_LOCK_MASK,
      value: 0x8001,
    }, "the global lock must occupy bit 0x8000, not alias a lane bit");
    const flatSecond = page.document.querySelector(
      "#generativeDegrees input[data-degree='1']");
    flatSecond.checked = false;
    flatSecond.dispatchEvent(new page.window.Event("change", { bubbles: true }));
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.GENERATIVE_DEGREES), {
      param: page.Core.PARAM.GENERATIVE_DEGREES,
      value: 0x0ffd,
    });
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Harmonic keyboard is the wide Perform playing area with expressive knobs", async () => {
  const page = await loadPage();
  try {
    const pads = page.document.getElementById("notePads");
    assert.equal(pads.classList.contains("keyboard"), true,
      "the note keyboard must use the wide keyboard presentation");
    assert.equal(pads.querySelectorAll("button").length, 12);
    assert.ok(html.includes(".note-pads.keyboard"),
      "the stylesheet must widen the keyboard");
    const playing = pads.closest(".control");
    assert.equal(playing.closest("#workspace-perform") !== null, true);
    for (const id of ["harmonicMode", "octave", "allNotes", "velocity", "glide",
      "bend"]) {
      const element = page.document.getElementById(id);
      assert.ok(element, `${id} must exist`);
      assert.equal(element.closest(".control") === playing, true,
        `${id} must be colocated with the keyboard`);
    }
    assert.equal(page.document.getElementById("allNotes").closest(
      "#transport-bar"), null, "All notes off stays in the playing area");
    assert.equal(page.document.getElementById("panic").closest(
      "#transport-bar") !== null, true, "Panic stays in the transport bar");
    const velocity = surfaceOf(page, "velocity");
    assert.equal(velocity.getAttribute("aria-valuemin"), "1");
    assert.equal(velocity.getAttribute("aria-valuemax"), "127");
    assert.equal(valueTextOf(page, "velocity"), "100");
    const glide = surfaceOf(page, "glide");
    assert.equal(glide.getAttribute("aria-valuemin"), "0");
    assert.equal(glide.getAttribute("aria-valuemax"), "5000");
    assert.equal(valueTextOf(page, "glide"), "0 ms");
    const bend = surfaceOf(page, "bend");
    assert.equal(bend.getAttribute("aria-valuemin"), "-100");
    assert.equal(bend.getAttribute("aria-valuemax"), "100");
    assert.ok(bend.querySelector(".ctl-neutral-mark"),
      "the bipolar bend control must mark its centre");
    assert.equal(valueTextOf(page, "bend"), "0.00 st");
  } finally {
    await page.close();
  }
});

test("Poly release, Drone latch and All Notes Off keep their note semantics", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    const pads = page.document.getElementById("notePads");
    const pad = pads.querySelector("button");
    const note = Number(pad.dataset.note);
    pad.dispatchEvent(pointerEvent(page, "pointerdown", { pointerId: 81 }));
    assert.deepEqual([...lastFrameOf(page, page.Core.OP.NOTE_ON).payload],
      [note, 100]);
    pad.dispatchEvent(pointerEvent(page, "pointerup", { pointerId: 81 }));
    await settleSends();
    assert.deepEqual([...lastFrameOf(page, page.Core.OP.NOTE_OFF).payload],
      [note]);
    setValue(page, page.document.getElementById("harmonicMode"), "2");
    await settleSends();
    const dronePad = pads.querySelectorAll("button")[5];
    const droneNote = Number(dronePad.dataset.note);
    dronePad.dispatchEvent(pointerEvent(page, "pointerdown", { pointerId: 82 }));
    await settleSends();
    assert.deepEqual([...lastFrameOf(page, page.Core.OP.NOTE_ON).payload],
      [droneNote, 100]);
    dronePad.dispatchEvent(pointerEvent(page, "pointerup", { pointerId: 82 }));
    assert.equal(framesOf(page, page.Core.OP.NOTE_OFF).length, 1,
      "a drone note must latch across pointerup");
    dronePad.dispatchEvent(pointerEvent(page, "pointerdown", { pointerId: 83 }));
    await settleSends();
    assert.deepEqual([...lastFrameOf(page, page.Core.OP.NOTE_ON).payload],
      [droneNote, 100], "re-pressing a drone note retriggers it");
    page.document.getElementById("allNotes").click();
    await settleSends();
    assert.equal(framesOf(page, page.Core.OP.ALL_NOTES_OFF).length, 1);
    page.document.getElementById("panic").click();
    await settleSends();
    assert.equal(framesOf(page, page.Core.OP.PANIC).length, 1);
    assert.notEqual(page.Core.OP.ALL_NOTES_OFF, page.Core.OP.PANIC,
      "All notes off and Panic must remain distinct opcodes");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Velocity, Glide and Pitch Bend knobs preserve ranges and mappings", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    const velocity = surfaceOf(page, "velocity");
    velocity.dispatchEvent(pointerEvent(page, "pointerdown",
      { clientY: 300, pointerId: 91 }));
    velocity.dispatchEvent(pointerEvent(page, "pointermove",
      { clientY: 270, pointerId: 91 }));
    velocity.dispatchEvent(pointerEvent(page, "pointerup",
      { clientY: 270, pointerId: 91 }));
    assert.equal(valueTextOf(page, "velocity"), "125");
    const pad = page.document.getElementById("notePads")
      .querySelector("button");
    pad.dispatchEvent(pointerEvent(page, "pointerdown", { pointerId: 92 }));
    assert.deepEqual([...lastFrameOf(page, page.Core.OP.NOTE_ON).payload],
      [Number(pad.dataset.note), 125],
      "the velocity knob must drive note-on velocity");
    pad.dispatchEvent(pointerEvent(page, "pointerup", { pointerId: 92 }));
    const glide = surfaceOf(page, "glide");
    glide.dispatchEvent(pointerEvent(page, "pointerdown",
      { clientY: 300, pointerId: 93 }));
    glide.dispatchEvent(pointerEvent(page, "pointermove",
      { clientY: 255, pointerId: 93 }));
    glide.dispatchEvent(pointerEvent(page, "pointerup",
      { clientY: 255, pointerId: 93 }));
    assert.equal(valueTextOf(page, "glide"), "1500 ms");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.HARMONIC_GLIDE_MS), {
      param: page.Core.PARAM.HARMONIC_GLIDE_MS,
      value: 1500,
    });
    const bend = surfaceOf(page, "bend");
    bend.dispatchEvent(pointerEvent(page, "pointerdown",
      { clientY: 300, pointerId: 94 }));
    bend.dispatchEvent(pointerEvent(page, "pointermove",
      { clientY: 360, pointerId: 94 }));
    bend.dispatchEvent(pointerEvent(page, "pointerup",
      { clientY: 360, pointerId: 94 }));
    assert.equal(valueTextOf(page, "bend"), "-1.60 st");
    await sleep(90);
    const bendFrame = lastFrameOf(page, page.Core.OP.PITCH_BEND);
    const bendView = new DataView(bendFrame.payload.buffer,
      bendFrame.payload.byteOffset);
    assert.equal(bendView.getInt16(0, true), Math.round((-80 / 100) * 8192),
      "the bend knob must keep the existing ±8192 wire mapping");
    emitState(page, { pitchBend: 4096 });
    assert.equal(valueTextOf(page, "bend"), "1.00 st");
    await sleep(150);
    assert.equal(valueTextOf(page, "bend"), "1.00 st",
      "pitch bend must not automatically return");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Perform scene audition selects explicitly and confirms loads", async () => {
  const page = await loadPage();
  try {
    const source = page.document.getElementById("performSceneSource");
    const pick = page.document.getElementById("performScenePick");
    const load = page.document.getElementById("performSceneLoad");
    const status = page.document.getElementById("performSceneStatus");
    for (const element of [source, pick, load, status]) {
      assert.ok(element, "the Perform scene audition controls must exist");
      assert.equal(element.closest("#workspace-perform") !== null, true,
        "scene audition must live in Perform");
    }
    for (const element of [source, pick, load]) {
      assert.equal(element.disabled, true,
        "scene audition must start disabled");
    }
    assert.equal(/current scene/i.test(status.textContent), false,
      "the UI must not claim an authoritative current scene");
    await connect(page);
    assert.equal(load.disabled, false);
    assert.equal(pick.querySelectorAll("option").length,
      page.Core.FACTORY_SCENES.length,
      "the factory picker must offer every factory scene");
    assert.equal([...pick.querySelectorAll("optgroup")].map((group) =>
      group.label).join("|"),
      page.Core.FACTORY_SCENE_GROUPS.map((group) => group.label).join("|"));
    const framesBefore = page.bluetooth.frames.length;
    setValue(page, pick, "3");
    assert.equal(page.bluetooth.frames.length, framesBefore,
      "selecting a scene alone must not recall anything");
    setValue(page, source, "user");
    assert.equal(pick.querySelectorAll("option").length,
      page.Core.SCENE_SLOT_COUNT);
    setValue(page, pick, "1");
    load.click();
    await flushPageTasks();
    assert.equal(lastFrameOf(page, page.Core.OP.SCENE_SLOT_LOAD).payload[0], 1);
    assert.equal(status.textContent, "Slot 2 loaded",
      "the operation status must confirm the completed load");
    setValue(page, source, "factory");
    setValue(page, pick, "7");
    load.click();
    await flushPageTasks();
    assert.equal(lastFrameOf(page, page.Core.OP.SCENE_FACTORY_LOAD).payload[0],
      7);
    assert.equal(status.textContent,
      `${page.Core.FACTORY_SCENES[7]} loaded`);
    assert.equal(/current scene/i.test(status.textContent), false,
      "a confirmed operation is not an authoritative scene identity");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

function openSoundWorkspace(page) {
  page.document.querySelector('[data-workspace="sound"]').click();
  const sound = page.document.getElementById("workspace-sound");
  assert.equal(sound.hidden, false, "the Sound workspace must be reachable");
  return sound;
}

function openSequencer(page) {
  page.document.querySelector('[data-workspace="sequencer"]').click();
  const sequencer = page.document.getElementById("workspace-sequencer");
  assert.equal(sequencer.hidden, false, "the Sequencer workspace must be reachable");
  return sequencer;
}

const LANE_NAMES = ["H1", "T1", "T2", "P1", "P2", "P3", "P4", "H2"];

function laneButton(page, slot) {
  const button = page.document.querySelector(
    `#laneSelector button[data-lane="${slot}"]`);
  assert.ok(button, `lane selector button ${slot} must exist`);
  return button;
}

function selectLane(page, slot) {
  laneButton(page, slot).click();
}

function controlById(page, id) {
  const element = page.document.getElementById(id);
  assert.ok(element, `${id} must exist`);
  return element;
}

function laneEditors(page) {
  return {
    harmonicGrid: controlById(page, "harmonicGridControl"),
    harmonicInspector: controlById(page, "harmonicInspectorControl"),
    textureGrid: controlById(page, "textureLaneControl"),
    textureInspector: controlById(page, "textureStepControl"),
    percussionGrid: controlById(page, "percussionLanesControl"),
    percussionInspector: controlById(page, "percussionStepControl"),
  };
}

function stepButton(page, containerSelector, step) {
  const button = page.document.querySelector(
    `${containerSelector} button[data-step="${step}"]`);
  assert.ok(button, `step button ${step} must exist in ${containerSelector}`);
  return button;
}

function harmonicGroups(page) {
  const subview = page.document.getElementById("sound-harmonic");
  assert.ok(subview, "the Harmonic subview must exist");
  const groups = new Map();
  for (const group of subview.querySelectorAll(".sound-group")) {
    const heading = group.querySelector("h4");
    assert.ok(heading, "every Harmonic group must have a heading");
    groups.set(heading.textContent.trim(), group);
  }
  return { subview, groups };
}

function groupMember(page, groups, groupName, id) {
  const element = page.document.getElementById(id);
  assert.ok(element, `${id} must exist`);
  assert.equal(element.closest(".sound-group") === groups.get(groupName), true,
    `${id} must live in the ${groupName} group`);
  return element;
}

function commitEntry(page, id, text) {
  valueButtonOf(page, id).click();
  const entry = entryOf(page, id);
  assert.equal(entry.hidden, false, `${id} must open exact entry`);
  entry.value = text;
  entry.dispatchEvent(keyEvent(page, "Enter"));
  assert.equal(entry.hidden, true, `${id} exact entry must close`);
}

test("Sound provides a Harmonic subview organized along the signal path", async () => {
  const page = await loadPage();
  try {
    openSoundWorkspace(page);
    const { subview, groups } = harmonicGroups(page);
    assert.equal(subview.closest("#workspace-sound") !== null, true,
      "the Harmonic subview must live in the Sound workspace");
    assert.deepEqual([...groups.keys()],
      ["Voice / field", "Oscillators", "Amp", "Filter", "Character / drift", "Output"],
      "the Harmonic groups must follow the signal path");
    for (const id of ["qualityProfile", "harmonicVoices", "root", "scale",
      "quantize", "rangeLow", "rangeHigh", "userScale"]) {
      groupMember(page, groups, "Voice / field", id);
    }
    for (const id of ["osc1Wave", "osc1Level", "osc2Wave", "osc2Level",
      "osc2Ratio", "osc2Coarse", "osc2Fine", "pwm", "dissonance"]) {
      groupMember(page, groups, "Oscillators", id);
    }
    for (const id of ["attack", "release"]) {
      groupMember(page, groups, "Amp", id);
    }
    for (const id of ["filterMode", "filterCutoff", "filterResonance",
      "filterEnvAmount", "filterAttack", "filterDecay", "filterSustain",
      "filterRelease"]) {
      groupMember(page, groups, "Filter", id);
    }
    for (const id of ["driveEnable", "foldEnable", "syncEnable", "driveAmount",
      "foldAmount", "pitchDrift", "filterDrift", "driftRate", "characterOut"]) {
      groupMember(page, groups, "Character / drift", id);
    }
    for (const id of ["harmonicLevel", "pan"]) {
      groupMember(page, groups, "Output", id);
    }
    assert.equal(controlRoot(page, "harmonicLevel").classList.contains(
      "ctl-fader"), true, "the layer level must be a fader");
    assert.equal(controlRoot(page, "pan").classList.contains("ctl-knob"), true,
      "Pan must be a knob");
    for (const id of ["attack", "release", "filterAttack", "filterDecay",
      "filterSustain", "filterRelease"]) {
      assert.equal(controlRoot(page, id).classList.contains("ctl-size-compact"),
        true, `${id} must be a compact envelope knob`);
      assert.equal(controlRoot(page, id).classList.contains("ctl-knob"), true);
    }
    for (const id of ["laneSteps", "texLane1Steps", "laneEnabled",
      "stepNotes"]) {
      assert.equal(page.document.getElementById(id).closest("#workspace-sound"),
        null, `${id} must not be duplicated in the Sound workspace`);
    }
    assert.equal(subview.querySelectorAll(".step-grid").length, 0,
      "no step grids belong in the Harmonic subview");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Harmonic field and quality controls remain complete in Sound", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openSoundWorkspace(page);
    const { groups } = harmonicGroups(page);
    for (const id of ["qualityProfile", "harmonicVoices", "root", "scale",
      "quantize", "rangeLow", "rangeHigh", "userScale"]) {
      groupMember(page, groups, "Voice / field", id);
    }
    const quality = page.document.getElementById("qualityProfile");
    const voices = page.document.getElementById("harmonicVoices");
    assert.deepEqual([...quality.options].map((option) => option.textContent),
      ["Balanced Space", "Wide Harmony"]);
    emitState(page, {
      qualityProfile: page.Core.QUALITY_PROFILE.WIDE_HARMONY,
      harmonicVoiceLimit: 3,
    });
    assert.equal(quality.value, "1");
    assert.equal(voices.value, "3");
    assert.equal([...voices.options].find((option) => option.value === "3")
      .disabled, false, "Wide Harmony must allow three voices");
    emitState(page, {
      qualityProfile: page.Core.QUALITY_PROFILE.BALANCED_SPACE,
      harmonicVoiceLimit: 2,
    });
    assert.equal([...voices.options].find((option) => option.value === "3")
      .disabled, true, "Balanced Space must cap the voice limit at two");
    setValue(page, quality, "1");
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.QUALITY_PROFILE), {
      param: page.Core.PARAM.QUALITY_PROFILE,
      value: 1,
    });
    setValue(page, voices, "3");
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.HARMONIC_VOICE_LIMIT), {
      param: page.Core.PARAM.HARMONIC_VOICE_LIMIT,
      value: 3,
    });
    setValue(page, page.document.getElementById("root"), "9");
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.HARMONIC_ROOT), {
      param: page.Core.PARAM.HARMONIC_ROOT,
      value: 9,
    });
    setValue(page, page.document.getElementById("scale"), "6");
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.HARMONIC_SCALE), {
      param: page.Core.PARAM.HARMONIC_SCALE,
      value: 6,
    });
    const quantize = page.document.getElementById("quantize");
    quantize.checked = true;
    quantize.dispatchEvent(new page.window.Event("change", { bubbles: true }));
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.HARMONIC_QUANTIZE), {
      param: page.Core.PARAM.HARMONIC_QUANTIZE,
      value: 1,
    });
    const low = page.document.getElementById("rangeLow");
    const high = page.document.getElementById("rangeHigh");
    setValue(page, low, "100");
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.HARMONIC_RANGE_LOW), {
      param: page.Core.PARAM.HARMONIC_RANGE_LOW,
      value: 100,
    });
    assert.deepEqual(lastParam(page, page.Core.PARAM.HARMONIC_RANGE_HIGH), {
      param: page.Core.PARAM.HARMONIC_RANGE_HIGH,
      value: 111,
    }, "the register high bound must stay at least eleven above the low bound");
    assert.equal(high.value, "111");
    emitState(page, { harmonicRangeLow: 40, harmonicRangeHigh: 90 });
    assert.equal(low.value, "40");
    assert.equal(high.value, "90");
    let pads = [...page.document.getElementById("userScale")
      .querySelectorAll("button")];
    assert.equal(pads.length, 12);
    assert.equal(pads[0].disabled, true, "the root degree is mandatory");
    assert.equal(pads[0].classList.contains("active"), true);
    assert.equal(pads[1].disabled, false,
      "user scale degrees must be editable for the User scale");
    assert.equal(pads[1].classList.contains("active"), false);
    pads[1].click();
    await flushPageTasks();
    assert.deepEqual(lastParam(page, page.Core.PARAM.HARMONIC_USER_SCALE), {
      param: page.Core.PARAM.HARMONIC_USER_SCALE,
      value: 0x0ab7,
    }, "toggling a degree must send the updated mask");
    pads = [...page.document.getElementById("userScale")
      .querySelectorAll("button")];
    assert.equal(pads[1].classList.contains("active"), true);
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Oscillator levels, tuning and pulse width use appropriate controls", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openSoundWorkspace(page);
    const osc1Level = surfaceOf(page, "osc1Level");
    assert.equal(osc1Level.getAttribute("aria-valuemin"), "0");
    assert.equal(osc1Level.getAttribute("aria-valuemax"), "100");
    assert.equal(valueTextOf(page, "osc1Level"), "70%");
    osc1Level.dispatchEvent(pointerEvent(page, "pointerdown",
      { clientY: 300, pointerId: 101 }));
    osc1Level.dispatchEvent(pointerEvent(page, "pointermove",
      { clientY: 270, pointerId: 101 }));
    osc1Level.dispatchEvent(pointerEvent(page, "pointerup",
      { clientY: 270, pointerId: 101 }));
    assert.equal(valueTextOf(page, "osc1Level"), "90%");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.OSC1_LEVEL), {
      param: page.Core.PARAM.OSC1_LEVEL,
      value: Math.round((90 * 32767) / 100),
    });
    commitEntry(page, "osc1Level", "25");
    assert.equal(valueTextOf(page, "osc1Level"), "25%");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.OSC1_LEVEL), {
      param: page.Core.PARAM.OSC1_LEVEL,
      value: Math.round((25 * 32767) / 100),
    });
    surfaceOf(page, "osc1Level").blur();
    emitState(page, { osc1Wave: 2, osc1Level: 22938 });
    assert.equal(valueTextOf(page, "osc1Level"), "70%");
    assert.equal(page.document.getElementById("osc1Out").textContent, "Saw · 70%");
    setValue(page, page.document.getElementById("osc1Wave"), "3");
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.OSC1_WAVE), {
      param: page.Core.PARAM.OSC1_WAVE,
      value: 3,
    });
    setValue(page, page.document.getElementById("osc2Wave"), "2");
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.OSC2_WAVE), {
      param: page.Core.PARAM.OSC2_WAVE,
      value: 2,
    });
    const coarse = page.document.getElementById("osc2Coarse");
    setValue(page, page.document.getElementById("osc2Ratio"), "1");
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.OSC2_RATIO), {
      param: page.Core.PARAM.OSC2_RATIO,
      value: 1,
    });
    assert.equal(coarse.disabled, true,
      "coarse semitones must step aside for ratio intervals");
    setValue(page, page.document.getElementById("osc2Ratio"), "0");
    await settleSends();
    assert.equal(coarse.disabled, false);
    setValue(page, coarse, "7");
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.OSC2_COARSE), {
      param: page.Core.PARAM.OSC2_COARSE,
      value: 7,
    });
    const fine = surfaceOf(page, "osc2Fine");
    assert.ok(fine.querySelector(".ctl-neutral-mark"),
      "fine tuning must mark its centre");
    assert.equal(valueTextOf(page, "osc2Fine"), "0 ct");
    fine.dispatchEvent(pointerEvent(page, "pointerdown",
      { clientY: 300, pointerId: 102 }));
    fine.dispatchEvent(pointerEvent(page, "pointermove",
      { clientY: 330, pointerId: 102 }));
    fine.dispatchEvent(pointerEvent(page, "pointerup",
      { clientY: 330, pointerId: 102 }));
    assert.equal(valueTextOf(page, "osc2Fine"), "-40 ct",
      "fine tuning must use signed cent formatting");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.OSC2_FINE_CENTS), {
      param: page.Core.PARAM.OSC2_FINE_CENTS,
      value: -40,
    });
    const pwm = surfaceOf(page, "pwm");
    assert.equal(pwm.getAttribute("aria-valuemin"), "5");
    assert.equal(pwm.getAttribute("aria-valuemax"), "95");
    assert.equal(valueTextOf(page, "pwm"), "50%");
    commitEntry(page, "pwm", "70");
    assert.equal(valueTextOf(page, "pwm"), "70%");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.PWM_WIDTH), {
      param: page.Core.PARAM.PWM_WIDTH,
      value: Math.round((70 * 32767) / 100),
    });
    assert.equal(valueTextOf(page, "dissonance"), "0 ct");
    commitEntry(page, "dissonance", "40");
    assert.equal(valueTextOf(page, "dissonance"), "40 ct");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.HARMONIC_DISSONANCE_CENTS), {
      param: page.Core.PARAM.HARMONIC_DISSONANCE_CENTS,
      value: 40,
    });
    emitState(page, { osc2Wave: 2, osc2Level: 16384, osc2Coarse: -5,
      osc2FineCents: 17, osc2Ratio: 2, pwmWidth: 22937 });
    assert.equal(valueTextOf(page, "osc2Level"), "50%");
    assert.equal(valueTextOf(page, "osc2Fine"), "+17 ct");
    assert.equal(valueTextOf(page, "pwm"), "70%");
    assert.equal(page.document.getElementById("osc2Out").textContent,
      "Saw · 50% · 2:1 · -5 st +17 ct");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Amp and filter envelopes use compact knobs with nonlinear mappings", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, { attackMs: 300, releaseMs: 4000 });
    openSoundWorkspace(page);
    const attack = surfaceOf(page, "attack");
    assert.equal(attack.getAttribute("aria-valuemin"), "1");
    assert.equal(attack.getAttribute("aria-valuemax"), "20000");
    assert.equal(attack.getAttribute("aria-valuenow"), "300");
    assert.equal(valueTextOf(page, "attack"), "300 ms");
    assert.equal(valueTextOf(page, "release"), "4000 ms");
    attack.dispatchEvent(pointerEvent(page, "pointerdown",
      { clientY: 300, pointerId: 111 }));
    attack.dispatchEvent(pointerEvent(page, "pointermove",
      { clientY: 270, pointerId: 111 }));
    attack.dispatchEvent(pointerEvent(page, "pointerup",
      { clientY: 270, pointerId: 111 }));
    assert.equal(valueTextOf(page, "attack"), "2174 ms",
      "the knob sweep must keep the exponential millisecond mapping");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.HARMONIC_ATTACK_MS), {
      param: page.Core.PARAM.HARMONIC_ATTACK_MS,
      value: 2174,
    });
    commitEntry(page, "attack", "1500");
    assert.equal(valueTextOf(page, "attack"), "1500 ms");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.HARMONIC_ATTACK_MS), {
      param: page.Core.PARAM.HARMONIC_ATTACK_MS,
      value: 1500,
    }, "exact entry must accept a known millisecond value directly");
    for (const invalid of ["0", "25000"]) {
      commitEntry(page, "attack", invalid);
      assert.equal(valueTextOf(page, "attack"), "1500 ms",
        `invalid entry ${invalid} must not change the attack time`);
      await sleep(130);
      assert.deepEqual(lastParam(page, page.Core.PARAM.HARMONIC_ATTACK_MS), {
        param: page.Core.PARAM.HARMONIC_ATTACK_MS,
        value: 1500,
      }, `invalid entry ${invalid} must not send a command`);
    }
    attack.focus();
    attack.dispatchEvent(keyEvent(page, "ArrowUp"));
    assert.equal(valueTextOf(page, "attack"), "1900 ms",
      "ordinary arrows step in coarse millisecond units");
    attack.dispatchEvent(keyEvent(page, "ArrowUp", { shiftKey: true }));
    assert.equal(valueTextOf(page, "attack"), "1901 ms",
      "fine arrows step single milliseconds");
    attack.blur();
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.HARMONIC_ATTACK_MS), {
      param: page.Core.PARAM.HARMONIC_ATTACK_MS,
      value: 1901,
    });
    commitEntry(page, "release", "5000");
    assert.equal(valueTextOf(page, "release"), "5000 ms");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.HARMONIC_RELEASE_MS), {
      param: page.Core.PARAM.HARMONIC_RELEASE_MS,
      value: 5000,
    });
    commitEntry(page, "filterAttack", "800");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.FILTER_ATTACK_MS), {
      param: page.Core.PARAM.FILTER_ATTACK_MS,
      value: 800,
    });
    commitEntry(page, "filterDecay", "2400");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.FILTER_DECAY_MS), {
      param: page.Core.PARAM.FILTER_DECAY_MS,
      value: 2400,
    });
    commitEntry(page, "filterSustain", "55");
    assert.equal(valueTextOf(page, "filterSustain"), "55%");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.FILTER_SUSTAIN), {
      param: page.Core.PARAM.FILTER_SUSTAIN,
      value: Math.round((55 * 32767) / 100),
    });
    commitEntry(page, "filterRelease", "3000");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.FILTER_RELEASE_MS), {
      param: page.Core.PARAM.FILTER_RELEASE_MS,
      value: 3000,
    });
    emitState(page, { filterDecayMs: 1600, filterSustain: 12000 });
    assert.equal(valueTextOf(page, "filterDecay"), "1600 ms");
    assert.equal(valueTextOf(page, "filterSustain"), "37%");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Filter mode, cutoff, resonance and bipolar env amount keep their behaviour", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, { filterCutoffHz: 10000, filterResonance: 9000 });
    openSoundWorkspace(page);
    setValue(page, page.document.getElementById("filterMode"), "2");
    assert.deepEqual(lastParam(page, page.Core.PARAM.FILTER_MODE), {
      param: page.Core.PARAM.FILTER_MODE,
      value: 2,
    });
    const cutoff = surfaceOf(page, "filterCutoff");
    assert.equal(cutoff.getAttribute("aria-valuemin"), "20");
    assert.equal(cutoff.getAttribute("aria-valuemax"), "18000");
    assert.equal(cutoff.getAttribute("aria-valuenow"), "10000");
    assert.equal(valueTextOf(page, "filterCutoff"), "10000 Hz");
    cutoff.dispatchEvent(pointerEvent(page, "pointerdown",
      { clientY: 300, pointerId: 121 }));
    cutoff.dispatchEvent(pointerEvent(page, "pointermove",
      { clientY: 360, pointerId: 121 }));
    cutoff.dispatchEvent(pointerEvent(page, "pointerup",
      { clientY: 360, pointerId: 121 }));
    assert.equal(valueTextOf(page, "filterCutoff"), "658 Hz",
      "the knob sweep must keep the logarithmic hertz mapping");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.FILTER_CUTOFF_HZ), {
      param: page.Core.PARAM.FILTER_CUTOFF_HZ,
      value: 658,
    });
    commitEntry(page, "filterCutoff", "250");
    assert.equal(valueTextOf(page, "filterCutoff"), "250 Hz");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.FILTER_CUTOFF_HZ), {
      param: page.Core.PARAM.FILTER_CUTOFF_HZ,
      value: 250,
    });
    for (const invalid of ["10", "20000"]) {
      commitEntry(page, "filterCutoff", invalid);
      assert.equal(valueTextOf(page, "filterCutoff"), "250 Hz",
        `invalid entry ${invalid} must be rejected against the 20-18000 Hz range`);
      await sleep(130);
      assert.deepEqual(lastParam(page, page.Core.PARAM.FILTER_CUTOFF_HZ), {
        param: page.Core.PARAM.FILTER_CUTOFF_HZ,
        value: 250,
      }, `invalid entry ${invalid} must not send a command`);
    }
    assert.equal(valueTextOf(page, "filterResonance"), "27%");
    commitEntry(page, "filterResonance", "40");
    assert.equal(valueTextOf(page, "filterResonance"), "40%");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.FILTER_RESONANCE), {
      param: page.Core.PARAM.FILTER_RESONANCE,
      value: Math.round((40 * 32767) / 100),
    });
    const envAmount = surfaceOf(page, "filterEnvAmount");
    assert.ok(envAmount.querySelector(".ctl-neutral-mark"),
      "the filter envelope amount must mark its centre");
    emitState(page, { filterEnvAmount: -13107 });
    assert.equal(valueTextOf(page, "filterEnvAmount"), "-40%");
    commitEntry(page, "filterEnvAmount", "25");
    assert.equal(valueTextOf(page, "filterEnvAmount"), "+25%",
      "the envelope amount must use signed formatting");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.FILTER_ENV_AMOUNT), {
      param: page.Core.PARAM.FILTER_ENV_AMOUNT,
      value: Math.round((25 / 100) * 32767),
    });
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Character toggles, amounts and drift controls keep their semantics", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openSoundWorkspace(page);
    const drive = page.document.getElementById("driveEnable");
    drive.checked = true;
    drive.dispatchEvent(new page.window.Event("change", { bubbles: true }));
    assert.deepEqual(lastParam(page, page.Core.PARAM.DRIVE_ENABLE), {
      param: page.Core.PARAM.DRIVE_ENABLE,
      value: 1,
    });
    assert.equal(page.document.getElementById("characterOut").textContent,
      "Drive");
    const sync = page.document.getElementById("syncEnable");
    sync.checked = true;
    sync.dispatchEvent(new page.window.Event("change", { bubbles: true }));
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.SYNC_ENABLE), {
      param: page.Core.PARAM.SYNC_ENABLE,
      value: 1,
    });
    assert.equal(page.document.getElementById("characterOut").textContent,
      "Drive + Sync");
    assert.equal(valueTextOf(page, "driveAmount"), "0%");
    commitEntry(page, "driveAmount", "30");
    assert.equal(valueTextOf(page, "driveAmount"), "30%");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.DRIVE_AMOUNT), {
      param: page.Core.PARAM.DRIVE_AMOUNT,
      value: Math.round((30 * 32767) / 100),
    });
    commitEntry(page, "foldAmount", "15");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.FOLD_AMOUNT), {
      param: page.Core.PARAM.FOLD_AMOUNT,
      value: Math.round((15 * 32767) / 100),
    });
    assert.equal(valueTextOf(page, "pitchDrift"), "5 ct");
    commitEntry(page, "pitchDrift", "30");
    assert.equal(valueTextOf(page, "pitchDrift"), "30 ct");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.PITCH_DRIFT_CENTS), {
      param: page.Core.PARAM.PITCH_DRIFT_CENTS,
      value: 30,
    });
    assert.equal(valueTextOf(page, "filterDrift"), "180 ct");
    commitEntry(page, "filterDrift", "600");
    assert.equal(valueTextOf(page, "filterDrift"), "600 ct");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.FILTER_DRIFT_CENTS), {
      param: page.Core.PARAM.FILTER_DRIFT_CENTS,
      value: 600,
    });
    commitEntry(page, "filterDrift", "605");
    assert.equal(valueTextOf(page, "filterDrift"), "600 ct",
      "the ten-cent step must reject misaligned exact entry");
    assert.equal(valueTextOf(page, "driftRate"), "0.080 Hz");
    commitEntry(page, "driftRate", "150");
    assert.equal(valueTextOf(page, "driftRate"), "0.150 Hz");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.DRIFT_RATE_MILLIHZ), {
      param: page.Core.PARAM.DRIFT_RATE_MILLIHZ,
      value: 150,
    });
    surfaceOf(page, "driftRate").blur();
    emitState(page, { driveAmount: 22938, foldAmount: 16384,
      pitchDriftCents: 12, filterDriftCents: 2400, driftRateMillihz: 400,
      driveEnabled: 0, foldEnabled: 1, syncEnabled: 0 });
    assert.equal(valueTextOf(page, "driveAmount"), "70%");
    assert.equal(valueTextOf(page, "foldAmount"), "50%");
    assert.equal(valueTextOf(page, "pitchDrift"), "12 ct");
    assert.equal(valueTextOf(page, "filterDrift"), "2400 ct");
    assert.equal(valueTextOf(page, "driftRate"), "0.400 Hz");
    assert.equal(page.document.getElementById("characterOut").textContent,
      "Fold");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Harmonic level fader and pan knob stay independent of Master volume", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, { harmonicLevel: 13107 });
    openSoundWorkspace(page);
    const level = surfaceOf(page, "harmonicLevel");
    assert.equal(valueTextOf(page, "harmonicLevel"), "40%");
    assert.equal(page.document.querySelectorAll("[id='masterVolume']").length, 1,
      "Master volume keeps exactly one editor");
    assert.equal(controlRoot(page, "harmonicLevel")
      .closest("#transport-bar"), null,
      "the layer level must not live in the transport bar");
    level.dispatchEvent(pointerEvent(page, "pointerdown",
      { clientY: 400, pointerId: 131 }));
    level.dispatchEvent(pointerEvent(page, "pointermove",
      { clientY: 370, pointerId: 131 }));
    level.dispatchEvent(pointerEvent(page, "pointerup",
      { clientY: 370, pointerId: 131 }));
    assert.equal(valueTextOf(page, "harmonicLevel"), "60%");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.HARMONIC_LEVEL), {
      param: page.Core.PARAM.HARMONIC_LEVEL,
      value: Math.round((60 * 32767) / 100),
    });
    const pan = surfaceOf(page, "pan");
    assert.ok(pan.querySelector(".ctl-neutral-mark"),
      "the bipolar pan control must mark its centre");
    assert.equal(valueTextOf(page, "pan"), "Center");
    commitEntry(page, "pan", "-40");
    assert.equal(valueTextOf(page, "pan"), "L 40%");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.HARMONIC_PAN), {
      param: page.Core.PARAM.HARMONIC_PAN,
      value: Math.round((-40 / 100) * 32767),
    });
    surfaceOf(page, "pan").blur();
    emitState(page, { harmonicPan: 13107 });
    assert.equal(valueTextOf(page, "pan"), "R 40%");
    pan.dispatchEvent(new page.window.MouseEvent("dblclick",
      { bubbles: true, cancelable: true }));
    assert.equal(valueTextOf(page, "pan"), "Center",
      "reset must restore the neutral pan centre");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.HARMONIC_PAN), {
      param: page.Core.PARAM.HARMONIC_PAN,
      value: 0,
    });
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("STATE updates respect focused, dragging and exact-entry Harmonic sessions", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openSoundWorkspace(page);
    const cutoff = surfaceOf(page, "filterCutoff");
    cutoff.focus();
    emitState(page, { filterCutoffHz: 250 });
    assert.equal(valueTextOf(page, "filterCutoff"), "10000 Hz",
      "a focused knob must keep its session value");
    cutoff.blur();
    emitState(page, { filterCutoffHz: 250 });
    assert.equal(valueTextOf(page, "filterCutoff"), "250 Hz",
      "external updates must render once the session ends");
    valueButtonOf(page, "attack").click();
    const attackEntry = entryOf(page, "attack");
    emitState(page, { attackMs: 200 });
    assert.equal(attackEntry.value, "1200",
      "an open exact entry must not be overwritten");
    assert.equal(valueTextOf(page, "attack"), "1200 ms");
    attackEntry.value = "900";
    attackEntry.dispatchEvent(keyEvent(page, "Enter"));
    assert.equal(valueTextOf(page, "attack"), "900 ms");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.HARMONIC_ATTACK_MS), {
      param: page.Core.PARAM.HARMONIC_ATTACK_MS,
      value: 900,
    });
    const resonance = surfaceOf(page, "filterResonance");
    resonance.dispatchEvent(pointerEvent(page, "pointerdown",
      { clientY: 300, pointerId: 141 }));
    emitState(page, { filterResonance: 22938 });
    assert.equal(valueTextOf(page, "filterResonance"), "27%",
      "a dragging knob must keep its session value");
    resonance.dispatchEvent(pointerEvent(page, "pointerup",
      { clientY: 300, pointerId: 141 }));
    emitState(page, { filterResonance: 22938 });
    assert.equal(valueTextOf(page, "filterResonance"), "70%",
      "external updates must render after the drag ends");
    setValue(page, page.document.getElementById("scale"), "6");
    let pads = [...page.document.getElementById("userScale")
      .querySelectorAll("button")];
    pads[1].click();
    emitState(page, { harmonicUserScale: 0x07fe });
    pads = [...page.document.getElementById("userScale")
      .querySelectorAll("button")];
    assert.equal(pads[1].classList.contains("active"), true,
      "a fresh user-scale edit must not be overwritten by STATE");
    await sleep(800);
    emitState(page, { harmonicUserScale: 0x07fe });
    pads = [...page.document.getElementById("userScale")
      .querySelectorAll("button")];
    assert.equal(pads[11].classList.contains("active"), false,
      "the external mask must apply once the edit session settles");
    assert.equal(pads[1].classList.contains("active"), true);
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

function textureGroups(page) {
  const subview = page.document.getElementById("sound-texture");
  assert.ok(subview, "the Texture subview must exist");
  const groups = new Map();
  for (const group of subview.querySelectorAll(".sound-group")) {
    const heading = group.querySelector("h4");
    assert.ok(heading, "every Texture group must have a heading");
    groups.set(heading.textContent.trim(), group);
  }
  return { subview, groups };
}

test("Sound provides a Texture subview organized along the source path", async () => {
  const page = await loadPage();
  try {
    openSoundWorkspace(page);
    const { subview, groups } = textureGroups(page);
    assert.equal(subview.closest("#workspace-sound") !== null, true,
      "the Texture subview must live in the Sound workspace");
    assert.ok(page.document.getElementById("textureActivity"),
      "Texture activity must remain reachable");
    assert.equal(page.document.getElementById("textureActivity")
      .closest("#sound-texture") !== null, true,
      "Texture activity must live in the Texture subview");
    assert.deepEqual([...groups.keys()],
      ["Source", "Filter / routing", "Dust", "Slow AM", "Output"],
      "the Texture groups must follow the source path");
    for (const id of ["texColor", "texDecorrelation", "texGate", "texBurst",
      "texAllOff"]) {
      groupMember(page, groups, "Source", id);
    }
    for (const id of ["texFilterMode", "texRouting", "texCutoff",
      "texResonance"]) {
      groupMember(page, groups, "Filter / routing", id);
    }
    for (const id of ["texDustDensity", "texDustLevel", "texBurstMs"]) {
      groupMember(page, groups, "Dust", id);
    }
    for (const id of ["texAmDepth", "texAmRate"]) {
      groupMember(page, groups, "Slow AM", id);
    }
    for (const id of ["texLevel", "texWidth", "texFxSend"]) {
      groupMember(page, groups, "Output", id);
    }
    for (const id of ["texLevel", "texFxSend"]) {
      assert.equal(controlRoot(page, id).classList.contains("ctl-fader"), true,
        `${id} must be a fader`);
    }
    for (const id of ["texDecorrelation", "texCutoff", "texResonance",
      "texDustDensity", "texDustLevel", "texBurstMs", "texAmDepth",
      "texAmRate", "texWidth"]) {
      assert.equal(controlRoot(page, id).classList.contains("ctl-knob"), true,
        `${id} must be a knob`);
    }
    assert.equal(controlRoot(page, "texCutoff").classList.contains(
      "ctl-size-medium"), true);
    assert.ok(surfaceOf(page, "texWidth").querySelector(".ctl-neutral-mark"),
      "the bipolar width control must mark its neutral 100%");
    assert.equal(subview.querySelectorAll(".step-grid").length, 0,
      "no step grids belong in the Texture subview");
    for (const id of ["texLane1Steps", "texLane2Steps", "texStepIndex"]) {
      const element = page.document.getElementById(id);
      assert.ok(element, `${id} must remain present`);
      assert.equal(element.closest("#sound-texture"), null,
        `${id} must not be duplicated in the Texture subview`);
      assert.equal(element.closest("#workspace-sequencer") !== null, true,
        `${id} must stay with lane editing in the Sequencer`);
    }
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Texture colour, decorrelation and categorical controls keep their values", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openSoundWorkspace(page);
    const { groups } = textureGroups(page);
    const colour = groupMember(page, groups, "Source", "texColor");
    assert.deepEqual([...colour.options].map((option) => option.textContent),
      ["White", "Pink", "Brown"],
      "the colour choices must remain White, Pink and Brown");
    assert.deepEqual([...colour.options].map((option) => option.value),
      ["0", "1", "2"]);
    emitState(page, { textureColor: 2 });
    assert.equal(colour.value, "2");
    setValue(page, colour, "0");
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.TEXTURE_COLOR), {
      param: page.Core.PARAM.TEXTURE_COLOR,
      value: 0,
    });
    const filterMode = groupMember(page, groups, "Filter / routing",
      "texFilterMode");
    assert.deepEqual([...filterMode.options].map((option) => option.textContent),
      ["LP", "BP", "HP"]);
    emitState(page, { textureFilterMode: 0 });
    assert.equal(filterMode.value, "0");
    setValue(page, filterMode, "2");
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.TEXTURE_FILTER_MODE), {
      param: page.Core.PARAM.TEXTURE_FILTER_MODE,
      value: 2,
    });
    const routing = groupMember(page, groups, "Filter / routing",
      "texRouting");
    assert.deepEqual([...routing.options].map((option) => option.textContent),
      ["Serial", "Parallel"]);
    emitState(page, { textureFilterRouting: 0 });
    assert.equal(routing.value, "0");
    setValue(page, routing, "1");
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.TEXTURE_FILTER_ROUTING), {
      param: page.Core.PARAM.TEXTURE_FILTER_ROUTING,
      value: 1,
    });
    emitState(page, { textureDecorrelation: 24576 });
    assert.equal(valueTextOf(page, "texDecorrelation"), "75%");
    commitEntry(page, "texDecorrelation", "60");
    assert.equal(valueTextOf(page, "texDecorrelation"), "60%");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.TEXTURE_DECORRELATION), {
      param: page.Core.PARAM.TEXTURE_DECORRELATION,
      value: Math.round((60 * 32767) / 100),
    });
    commitEntry(page, "texDecorrelation", "150");
    assert.equal(valueTextOf(page, "texDecorrelation"), "60%",
      "out-of-range decorrelation entry must be rejected");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.TEXTURE_DECORRELATION), {
      param: page.Core.PARAM.TEXTURE_DECORRELATION,
      value: Math.round((60 * 32767) / 100),
    }, "a rejected entry must not send a command");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Texture cutoff and resonance knobs preserve range and log mapping", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, { textureCutoffHz: 10000, textureResonance: 9000 });
    openSoundWorkspace(page);
    const cutoff = surfaceOf(page, "texCutoff");
    assert.equal(cutoff.getAttribute("aria-valuemin"), "20");
    assert.equal(cutoff.getAttribute("aria-valuemax"), "18000");
    assert.equal(cutoff.getAttribute("aria-valuenow"), "10000");
    assert.equal(valueTextOf(page, "texCutoff"), "10000 Hz");
    assert.equal(valueTextOf(page, "texResonance"), "27%",
      "the wire-to-percent resonance conversion must be preserved");
    cutoff.dispatchEvent(pointerEvent(page, "pointerdown",
      { clientY: 300, pointerId: 211 }));
    cutoff.dispatchEvent(pointerEvent(page, "pointermove",
      { clientY: 360, pointerId: 211 }));
    cutoff.dispatchEvent(pointerEvent(page, "pointerup",
      { clientY: 360, pointerId: 211 }));
    assert.equal(valueTextOf(page, "texCutoff"), "660 Hz",
      "the knob sweep must use the logarithmic hertz mapping");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.TEXTURE_CUTOFF_HZ), {
      param: page.Core.PARAM.TEXTURE_CUTOFF_HZ,
      value: 660,
    });
    commitEntry(page, "texCutoff", "250");
    assert.equal(valueTextOf(page, "texCutoff"), "250 Hz");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.TEXTURE_CUTOFF_HZ), {
      param: page.Core.PARAM.TEXTURE_CUTOFF_HZ,
      value: 250,
    }, "exact entry must accept a known hertz value directly");
    for (const invalid of ["15", "20000", "255"]) {
      commitEntry(page, "texCutoff", invalid);
      assert.equal(valueTextOf(page, "texCutoff"), "250 Hz",
        `invalid entry ${invalid} must be rejected`);
      await sleep(130);
      assert.deepEqual(lastParam(page, page.Core.PARAM.TEXTURE_CUTOFF_HZ), {
        param: page.Core.PARAM.TEXTURE_CUTOFF_HZ,
        value: 250,
      }, `invalid entry ${invalid} must not send a command`);
    }
    assert.equal(surfaceOf(page, "texResonance").getAttribute("aria-valuemin"),
      "0");
    assert.equal(surfaceOf(page, "texResonance").getAttribute("aria-valuemax"),
      "100");
    commitEntry(page, "texResonance", "40");
    assert.equal(valueTextOf(page, "texResonance"), "40%");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.TEXTURE_RESONANCE), {
      param: page.Core.PARAM.TEXTURE_RESONANCE,
      value: Math.round((40 * 32767) / 100),
    });
    commitEntry(page, "texResonance", "101");
    assert.equal(valueTextOf(page, "texResonance"), "40%",
      "resonance must be rejected above 100%");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Dust, burst length and slow AM knobs keep their conversions", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, { textureDustDensity: 16384, textureDustLevel: 22938,
      textureAmDepth: 6553, textureAmRateMillihz: 2500 });
    openSoundWorkspace(page);
    assert.equal(valueTextOf(page, "texDustDensity"), "50%");
    assert.equal(valueTextOf(page, "texDustLevel"), "70%");
    assert.equal(valueTextOf(page, "texAmDepth"), "20%");
    assert.equal(valueTextOf(page, "texAmRate"), "2.500 Hz",
      "the AM rate must display hertz units");
    assert.equal(surfaceOf(page, "texAmRate").getAttribute("aria-valuemin"),
      "10");
    assert.equal(surfaceOf(page, "texAmRate").getAttribute("aria-valuemax"),
      "5000");
    assert.equal(surfaceOf(page, "texBurstMs").getAttribute("aria-valuemin"),
      "10");
    assert.equal(surfaceOf(page, "texBurstMs").getAttribute("aria-valuemax"),
      "2000");
    commitEntry(page, "texDustDensity", "45");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.TEXTURE_DUST_DENSITY), {
      param: page.Core.PARAM.TEXTURE_DUST_DENSITY,
      value: Math.round((45 * 32767) / 100),
    });
    commitEntry(page, "texDustLevel", "30");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.TEXTURE_DUST_LEVEL), {
      param: page.Core.PARAM.TEXTURE_DUST_LEVEL,
      value: Math.round((30 * 32767) / 100),
    });
    commitEntry(page, "texDustLevel", "101");
    assert.equal(valueTextOf(page, "texDustLevel"), "30%",
      "dust level must be rejected above 100%");
    commitEntry(page, "texAmDepth", "25");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.TEXTURE_AM_DEPTH), {
      param: page.Core.PARAM.TEXTURE_AM_DEPTH,
      value: Math.round((25 * 32767) / 100),
    });
    commitEntry(page, "texAmRate", "500");
    assert.equal(valueTextOf(page, "texAmRate"), "0.500 Hz");
    await sleep(130);
    assert.deepEqual(lastParam(page,
      page.Core.PARAM.TEXTURE_AM_RATE_MILLIHZ), {
      param: page.Core.PARAM.TEXTURE_AM_RATE_MILLIHZ,
      value: 500,
    });
    for (const invalid of ["5", "5010", "55"]) {
      commitEntry(page, "texAmRate", invalid);
      assert.equal(valueTextOf(page, "texAmRate"), "0.500 Hz",
        `invalid AM rate ${invalid} must be rejected`);
      await sleep(130);
      assert.deepEqual(lastParam(page,
        page.Core.PARAM.TEXTURE_AM_RATE_MILLIHZ), {
        param: page.Core.PARAM.TEXTURE_AM_RATE_MILLIHZ,
        value: 500,
      }, `invalid AM rate ${invalid} must not send a command`);
    }
    commitEntry(page, "texBurstMs", "480");
    assert.equal(valueTextOf(page, "texBurstMs"), "480 ms");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.TEXTURE_BURST_MS), {
      param: page.Core.PARAM.TEXTURE_BURST_MS,
      value: 480,
    });
    for (const invalid of ["5", "2005", "125"]) {
      commitEntry(page, "texBurstMs", invalid);
      assert.equal(valueTextOf(page, "texBurstMs"), "480 ms",
        `invalid burst length ${invalid} must be rejected`);
      await sleep(130);
      assert.deepEqual(lastParam(page, page.Core.PARAM.TEXTURE_BURST_MS), {
        param: page.Core.PARAM.TEXTURE_BURST_MS,
        value: 480,
      }, `invalid burst length ${invalid} must not send a command`);
    }
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Texture level, width and FX send stay independent with correct wires", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, { textureLevel: 13107, textureWidth: 32767,
      textureFxSend: 0 });
    openSoundWorkspace(page);
    assert.equal(valueTextOf(page, "texLevel"), "40%");
    assert.equal(valueTextOf(page, "texWidth"), "200%");
    assert.equal(valueTextOf(page, "texFxSend"), "0%");
    assert.equal(page.document.querySelectorAll("[id='masterVolume']").length,
      1, "Master volume keeps exactly one editor");
    assert.equal(controlRoot(page, "texLevel").closest("#transport-bar"),
      null, "the Texture level must not live in the transport bar");
    const level = surfaceOf(page, "texLevel");
    level.dispatchEvent(pointerEvent(page, "pointerdown",
      { clientY: 400, pointerId: 221 }));
    level.dispatchEvent(pointerEvent(page, "pointermove",
      { clientY: 370, pointerId: 221 }));
    level.dispatchEvent(pointerEvent(page, "pointerup",
      { clientY: 370, pointerId: 221 }));
    assert.equal(valueTextOf(page, "texLevel"), "60%");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.TEXTURE_LEVEL), {
      param: page.Core.PARAM.TEXTURE_LEVEL,
      value: Math.round((60 * 32767) / 100),
    });
    commitEntry(page, "texWidth", "50");
    assert.equal(valueTextOf(page, "texWidth"), "50%");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.TEXTURE_WIDTH), {
      param: page.Core.PARAM.TEXTURE_WIDTH,
      value: Math.round((50 * 32767) / 200),
    }, "the width knob must keep the 0-200 percent wire mapping");
    surfaceOf(page, "texWidth").dispatchEvent(new page.window.MouseEvent(
      "dblclick", { bubbles: true, cancelable: true }));
    assert.equal(valueTextOf(page, "texWidth"), "100%",
      "reset must restore the neutral width");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.TEXTURE_WIDTH), {
      param: page.Core.PARAM.TEXTURE_WIDTH,
      value: Math.round((100 * 32767) / 200),
    });
    commitEntry(page, "texFxSend", "35");
    assert.equal(valueTextOf(page, "texFxSend"), "35%");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.TEXTURE_FX_SEND), {
      param: page.Core.PARAM.TEXTURE_FX_SEND,
      value: Math.round((35 * 32767) / 100),
    });
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Gate, Burst and Texture off keep immediate behaviour and state", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openSoundWorkspace(page);
    const gate = page.document.getElementById("texGate");
    gate.dispatchEvent(pointerEvent(page, "pointerdown", { pointerId: 231 }));
    assert.deepEqual(lastParam(page, page.Core.PARAM.TEXTURE_GATE), {
      param: page.Core.PARAM.TEXTURE_GATE,
      value: 127,
    }, "pressing Gate must immediately open the texture");
    gate.dispatchEvent(pointerEvent(page, "pointerup", { pointerId: 231 }));
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.TEXTURE_GATE), {
      param: page.Core.PARAM.TEXTURE_GATE,
      value: 0,
    }, "releasing Gate must immediately close the texture");
    gate.dispatchEvent(pointerEvent(page, "pointerdown", { pointerId: 232 }));
    gate.dispatchEvent(pointerEvent(page, "pointercancel",
      { pointerId: 232 }));
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.TEXTURE_GATE), {
      param: page.Core.PARAM.TEXTURE_GATE,
      value: 0,
    }, "a cancelled gate press must release the texture");
    page.document.getElementById("texBurst").click();
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.TEXTURE_BURST), {
      param: page.Core.PARAM.TEXTURE_BURST,
      value: 110,
    });
    page.document.getElementById("texAllOff").click();
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.TEXTURE_GATE), {
      param: page.Core.PARAM.TEXTURE_GATE,
      value: 0,
    }, "Texture off must retain its gate-clearing operation");
    emitState(page, { textureFlags: page.Core.TEXTURE_FLAGS.GATE });
    assert.equal(page.document.getElementById("textureActivity").textContent,
      "gate");
    assert.equal(gate.classList.contains("active"), true,
      "an engaged gate must be visibly active");
    emitState(page, { textureFlags: page.Core.TEXTURE_FLAGS.BURST });
    assert.equal(page.document.getElementById("textureActivity").textContent,
      "burst");
    assert.equal(gate.classList.contains("active"), false);
    emitState(page, { textureFlags: page.Core.TEXTURE_FLAGS.ACTIVE });
    assert.equal(page.document.getElementById("textureActivity").textContent,
      "active");
    emitState(page, { textureFlags: 0 });
    assert.equal(page.document.getElementById("textureActivity").textContent,
      "idle");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("STATE updates respect focused, dragging and exact-entry Texture sessions", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openSoundWorkspace(page);
    const cutoff = surfaceOf(page, "texCutoff");
    cutoff.focus();
    emitState(page, { textureCutoffHz: 250 });
    assert.equal(valueTextOf(page, "texCutoff"), "1200 Hz",
      "a focused knob must keep its session value");
    cutoff.blur();
    emitState(page, { textureCutoffHz: 250 });
    assert.equal(valueTextOf(page, "texCutoff"), "250 Hz",
      "external updates must render once the session ends");
    valueButtonOf(page, "texLevel").click();
    const levelEntry = entryOf(page, "texLevel");
    assert.equal(levelEntry.hidden, false);
    emitState(page, { textureLevel: 9830 });
    assert.equal(valueTextOf(page, "texLevel"), "75%",
      "an open exact entry must not be overwritten");
    levelEntry.value = "80";
    levelEntry.dispatchEvent(keyEvent(page, "Enter"));
    assert.equal(valueTextOf(page, "texLevel"), "80%");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.TEXTURE_LEVEL), {
      param: page.Core.PARAM.TEXTURE_LEVEL,
      value: Math.round((80 * 32767) / 100),
    });
    surfaceOf(page, "texLevel").blur();
    emitState(page, { textureLevel: 9830 });
    assert.equal(valueTextOf(page, "texLevel"), "30%",
      "external updates must render after the entry session ends");
    const resonance = surfaceOf(page, "texResonance");
    resonance.dispatchEvent(pointerEvent(page, "pointerdown",
      { clientY: 300, pointerId: 241 }));
    emitState(page, { textureResonance: 22938 });
    assert.equal(valueTextOf(page, "texResonance"), "37%",
      "a dragging knob must keep its session value");
    resonance.dispatchEvent(pointerEvent(page, "pointerup",
      { clientY: 300, pointerId: 241 }));
    emitState(page, { textureResonance: 22938 });
    assert.equal(valueTextOf(page, "texResonance"), "70%",
      "external updates must render after the drag ends");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

function percussionSubview(page) {
  const subview = page.document.getElementById("sound-percussion");
  assert.ok(subview, "the Percussion subview must exist");
  const groups = new Map();
  for (const group of subview.querySelectorAll(".sound-group")) {
    const heading = group.querySelector("h4");
    assert.ok(heading, "every Percussion group must have a heading");
    groups.set(heading.textContent.trim(), group);
  }
  return { subview, groups };
}

function percussionVoiceButton(page, voice) {
  const button = page.document.querySelector(
    `#percVoiceSelector button[data-voice="${voice}"]`);
  assert.ok(button, `voice selector button ${voice} must exist`);
  return button;
}

function selectPercussionVoice(page, voice) {
  percussionVoiceButton(page, voice).click();
}

function percussionVoiceParam(page, voice, field) {
  return page.Core.percussionParam(voice, field);
}

test("Sound provides a Percussion subview with a voice selector and one detailed editor", async () => {
  const page = await loadPage();
  try {
    openSoundWorkspace(page);
    const { subview, groups } = percussionSubview(page);
    assert.equal(subview.closest("#workspace-sound") !== null, true,
      "the Percussion subview must live in the Sound workspace");
    assert.equal(subview.querySelector(".sound-subview-title").textContent,
      "Percussion");
    assert.equal(page.document.getElementById("percActivity")
      .closest("#sound-percussion") !== null, true,
      "Percussion activity must live in the Percussion subview");
    assert.deepEqual([...groups.keys()], ["Voices", "Note map / choke"],
      "voice editing and the mapping overview must be separate groups");
    const selector = groupMember(page, groups, "Voices", "percVoiceSelector");
    const buttons = [...selector.querySelectorAll("button")];
    assert.equal(buttons.length, 4, "the selector must offer four voices");
    for (const [index, button] of buttons.entries()) {
      assert.equal(button.textContent.includes(`P${index + 1}`), true,
        `button ${index} must name voice P${index + 1}`);
      assert.equal(button.textContent.includes("idle"), true,
        "every voice must show its activity without expanding an editor");
      assert.equal(button.getAttribute("aria-pressed"), String(index === 0),
        "only the selected voice may be pressed");
    }
    const editor = groupMember(page, groups, "Voices", "percVoices");
    assert.equal(editor.querySelectorAll("select").length, 1,
      "the detailed editor must hold exactly one model select");
    assert.equal(page.document.querySelectorAll("#percModel").length, 1,
      "only one detailed editor may exist");
    assert.equal(page.document.getElementById("percModel").options.length, 4,
      "the model select must keep four models");
    assert.equal(page.document.getElementById("percAudition").textContent,
      "Audition");
    for (const id of ["percTune", "percDecay", "percTone", "percDirt",
      "percInharmonicity", "percPan"]) {
      assert.equal(controlRoot(page, id).classList.contains("ctl-knob"), true,
        `${id} must be a knob`);
    }
    for (const id of ["percLevel", "percFxSend"]) {
      assert.equal(controlRoot(page, id).classList.contains("ctl-fader"), true,
        `${id} must be a fader`);
    }
    assert.ok(surfaceOf(page, "percPan").querySelector(".ctl-neutral-mark"),
      "the bipolar pan control must mark its centre");
    for (const id of ["percTune", "percDecay", "percTone", "percDirt",
      "percInharmonicity", "percLevel", "percPan", "percFxSend",
      "percModel", "percAudition"]) {
      assert.equal(page.document.getElementById(id)
        .closest("#percVoices") !== null, true,
        `${id} must live in the detailed editor`);
    }
    for (let voice = 0; voice < 4; voice += 1) {
      const note = groupMember(page, groups, "Note map / choke",
        `percNote${voice}`);
      assert.equal(note.tagName, "INPUT",
        `voice ${voice + 1} must expose an editable note assignment`);
      const choke = groupMember(page, groups, "Note map / choke",
        `percChoke${voice}`);
      assert.deepEqual([...choke.options].map((option) => option.textContent),
        ["Off", "Group 1", "Group 2"]);
    }
    assert.equal(subview.querySelectorAll(".step-grid").length, 0,
      "no step grids belong in the Percussion subview");
    const lanes = page.document.getElementById("percLanes");
    assert.equal(lanes.closest("#workspace-sequencer") !== null, true,
      "percussion lane editing must stay in the Sequencer");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Percussion model selection keeps all four models and voice defaults", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openSoundWorkspace(page);
    const defaultModels = [0, 1, 2, 3];
    for (let voice = 0; voice < 4; voice += 1) {
      selectPercussionVoice(page, voice);
      const model = page.document.getElementById("percModel");
      assert.deepEqual([...model.options].map((option) => option.textContent),
        ["Pulse", "Noise", "Metal", "Modal"],
        "the model choices must remain Pulse, Noise, Metal and Modal");
      assert.equal(model.value, String(defaultModels[voice]),
        `voice P${voice + 1} must keep its default model`);
      assert.equal(page.document.querySelector("#percVoices .control-head label")
        .textContent, `Voice P${voice + 1}`,
        "the editor must name the selected voice");
    }
    selectPercussionVoice(page, 1);
    setValue(page, page.document.getElementById("percModel"), "0");
    assert.deepEqual(lastParam(page, percussionVoiceParam(page, 1,
      page.Core.PERCUSSION_PARAM.MODEL)), {
      param: percussionVoiceParam(page, 1, page.Core.PERCUSSION_PARAM.MODEL),
      value: 0,
    }, "changing the model must send the voice model parameter");
    assert.equal(surfaceOf(page, "percTune").getAttribute("aria-valuemin"),
      "20", "the Pulse model must expose its 20 Hz floor");
    assert.equal(surfaceOf(page, "percTune").getAttribute("aria-valuemax"),
      "200", "the Pulse model must expose its 200 Hz ceiling");
    assert.equal(valueTextOf(page, "percTune"), "200 Hz",
      "the tune display must adopt the model-specific safe range");
    commitEntry(page, "percTune", "100");
    await sleep(130);
    assert.deepEqual(lastParam(page, percussionVoiceParam(page, 1,
      page.Core.PERCUSSION_PARAM.TUNE_HZ)), {
      param: percussionVoiceParam(page, 1, page.Core.PERCUSSION_PARAM.TUNE_HZ),
      value: 100,
    }, "tune edits must send hertz on the voice parameter");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Tune and Decay preserve model-specific safe ranges and conversions", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openSoundWorkspace(page);
    const expectations = [
      { min: "20", max: "200", tune: "55 Hz", decay: "280 ms" },
      { min: "80", max: "8000", tune: "1800 Hz", decay: "180 ms" },
      { min: "400", max: "12000", tune: "6500 Hz", decay: "180 ms" },
      { min: "40", max: "4000", tune: "440 Hz", decay: "600 ms" },
    ];
    for (const [voice, expected] of expectations.entries()) {
      selectPercussionVoice(page, voice);
      const tune = surfaceOf(page, "percTune");
      assert.equal(tune.getAttribute("aria-valuemin"), expected.min,
        `voice P${voice + 1} must expose its model-specific tune floor`);
      assert.equal(tune.getAttribute("aria-valuemax"), expected.max,
        `voice P${voice + 1} must expose its model-specific tune ceiling`);
      assert.equal(valueTextOf(page, "percTune"), expected.tune);
      const decay = surfaceOf(page, "percDecay");
      assert.equal(decay.getAttribute("aria-valuemin"), "20");
      assert.equal(decay.getAttribute("aria-valuemax"), "3000");
      assert.equal(valueTextOf(page, "percDecay"), expected.decay);
    }
    selectPercussionVoice(page, 3);
    commitEntry(page, "percDecay", "1500");
    await sleep(130);
    assert.deepEqual(lastParam(page, percussionVoiceParam(page, 3,
      page.Core.PERCUSSION_PARAM.DECAY_MS)), {
      param: percussionVoiceParam(page, 3, page.Core.PERCUSSION_PARAM.DECAY_MS),
      value: 1500,
    }, "decay edits must send milliseconds on the voice parameter");
    commitEntry(page, "percTune", "3255");
    await sleep(130);
    assert.equal(valueTextOf(page, "percTune"), "3255 Hz",
      "tune must accept any hertz value inside the safe range");
    assert.deepEqual(lastParam(page, percussionVoiceParam(page, 3,
      page.Core.PERCUSSION_PARAM.TUNE_HZ)), {
      param: percussionVoiceParam(page, 3, page.Core.PERCUSSION_PARAM.TUNE_HZ),
      value: 3255,
    });
    commitEntry(page, "percTune", "2000");
    await sleep(130);
    for (const invalid of ["30", "5000"]) {
      commitEntry(page, "percTune", invalid);
      assert.equal(valueTextOf(page, "percTune"), "2000 Hz",
        `out-of-range entry ${invalid} must be rejected`);
    }
    commitEntry(page, "percDecay", "10");
    assert.equal(valueTextOf(page, "percDecay"), "1500 ms",
      "decay below the 20 ms floor must be rejected");
    await sleep(130);
    assert.deepEqual(lastParam(page, percussionVoiceParam(page, 3,
      page.Core.PERCUSSION_PARAM.DECAY_MS)), {
      param: percussionVoiceParam(page, 3, page.Core.PERCUSSION_PARAM.DECAY_MS),
      value: 1500,
    }, "rejected entries must not send a command");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Tone, Dirt, Inharmonicity, Level, Pan and FX send keep their wire conversions", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openSoundWorkspace(page);
    selectPercussionVoice(page, 2);
    commitEntry(page, "percTone", "64");
    await sleep(130);
    assert.deepEqual(lastParam(page, percussionVoiceParam(page, 2,
      page.Core.PERCUSSION_PARAM.TONE)), {
      param: percussionVoiceParam(page, 2, page.Core.PERCUSSION_PARAM.TONE),
      value: 64,
    }, "tone edits must send the 0-127 value");
    commitEntry(page, "percDirt", "40");
    await sleep(130);
    assert.deepEqual(lastParam(page, percussionVoiceParam(page, 2,
      page.Core.PERCUSSION_PARAM.DIRT)), {
      param: percussionVoiceParam(page, 2, page.Core.PERCUSSION_PARAM.DIRT),
      value: 40,
    });
    commitEntry(page, "percInharmonicity", "90");
    await sleep(130);
    assert.deepEqual(lastParam(page, percussionVoiceParam(page, 2,
      page.Core.PERCUSSION_PARAM.INHARMONICITY)), {
      param: percussionVoiceParam(page, 2,
        page.Core.PERCUSSION_PARAM.INHARMONICITY),
      value: 90,
    });
    commitEntry(page, "percLevel", "80");
    await sleep(130);
    assert.deepEqual(lastParam(page, percussionVoiceParam(page, 2,
      page.Core.PERCUSSION_PARAM.LEVEL)), {
      param: percussionVoiceParam(page, 2, page.Core.PERCUSSION_PARAM.LEVEL),
      value: Math.round((80 * 32767) / 100),
    }, "level edits must keep the percent-to-Q15 conversion");
    assert.equal(valueTextOf(page, "percPan"), "Center",
      "pan must show its centre at zero");
    commitEntry(page, "percPan", "-50");
    assert.equal(valueTextOf(page, "percPan"), "L 50%",
      "negative pan must format with a clear side and sign");
    await sleep(130);
    assert.deepEqual(lastParam(page, percussionVoiceParam(page, 2,
      page.Core.PERCUSSION_PARAM.PAN)), {
      param: percussionVoiceParam(page, 2, page.Core.PERCUSSION_PARAM.PAN),
      value: Math.round((-50 * 32767) / 100),
    });
    commitEntry(page, "percPan", "60");
    assert.equal(valueTextOf(page, "percPan"), "R 60%");
    await sleep(130);
    assert.deepEqual(lastParam(page, percussionVoiceParam(page, 2,
      page.Core.PERCUSSION_PARAM.PAN)), {
      param: percussionVoiceParam(page, 2, page.Core.PERCUSSION_PARAM.PAN),
      value: Math.round((60 * 32767) / 100),
    });
    commitEntry(page, "percFxSend", "25");
    await sleep(130);
    assert.deepEqual(lastParam(page, percussionVoiceParam(page, 2,
      page.Core.PERCUSSION_PARAM.FX_SEND)), {
      param: percussionVoiceParam(page, 2, page.Core.PERCUSSION_PARAM.FX_SEND),
      value: Math.round((25 * 32767) / 100),
    }, "the FX send fader must keep the percent-to-Q15 conversion");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("The compact overview edits every voice note and choke assignment", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openSoundWorkspace(page);
    const notes = [36, 38, 42, 45];
    const chokes = [0, 0, 1, 0];
    for (let voice = 0; voice < 4; voice += 1) {
      const note = page.document.getElementById(`percNote${voice}`);
      const choke = page.document.getElementById(`percChoke${voice}`);
      assert.ok(note, `percNote${voice} must exist`);
      assert.ok(choke, `percChoke${voice} must exist`);
      assert.equal(note.value, String(notes[voice]),
        `voice P${voice + 1} must show its configured note`);
      assert.equal(choke.value, String(chokes[voice]),
        `voice P${voice + 1} must show its choke group`);
      assert.equal(note.closest("#sound-percussion") !== null, true);
    }
    setValue(page, page.document.getElementById("percNote2"), "46");
    await settleSends();
    assert.deepEqual(lastParam(page, percussionVoiceParam(page, 2,
      page.Core.PERCUSSION_PARAM.NOTE)), {
      param: percussionVoiceParam(page, 2, page.Core.PERCUSSION_PARAM.NOTE),
      value: 46,
    }, "editing a note must send the voice note parameter");
    setValue(page, page.document.getElementById("percChoke2"), "2");
    await settleSends();
    assert.deepEqual(lastParam(page, percussionVoiceParam(page, 2,
      page.Core.PERCUSSION_PARAM.CHOKE_GROUP)), {
      param: percussionVoiceParam(page, 2,
        page.Core.PERCUSSION_PARAM.CHOKE_GROUP),
      value: 2,
    }, "editing a choke group must send the voice choke parameter");
    setValue(page, page.document.getElementById("percNote0"), "24");
    await settleSends();
    assert.deepEqual(lastParam(page, percussionVoiceParam(page, 0,
      page.Core.PERCUSSION_PARAM.NOTE)), {
      param: percussionVoiceParam(page, 0, page.Core.PERCUSSION_PARAM.NOTE),
      value: 24,
    });
    emitState(page, {
      percussionNote: [60, 61, 62, 63],
      percussionChokeGroup: [2, 1, 0, 0],
    });
    for (let voice = 0; voice < 4; voice += 1) {
      assert.equal(page.document.getElementById(`percNote${voice}`).value,
        String(60 + voice),
        "STATE must update the compact note assignments");
      assert.equal(page.document.getElementById(`percChoke${voice}`).value,
        String([2, 1, 0, 0][voice]),
        "STATE must update the compact choke assignments");
    }
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Audition targets the selected voice note and selector activity stays visible", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openSoundWorkspace(page);
    page.document.getElementById("percAudition").click();
    let frames = framesOf(page, page.Core.OP.PERCUSSION_NOTE_ON);
    assert.equal(frames.length, 1,
      "each audition click must send exactly one note-on");
    assert.equal(frames[0].payload[0], 36,
      "audition must trigger the selected voice's configured note");
    assert.equal(frames[0].payload[1], 110,
      "audition must keep the existing note-on velocity");
    selectPercussionVoice(page, 3);
    page.document.getElementById("percAudition").click();
    await settleSends();
    frames = framesOf(page, page.Core.OP.PERCUSSION_NOTE_ON);
    assert.equal(frames.length, 2,
      "audition must stay a one-shot operation per click");
    assert.equal(frames[1].payload[0], 45,
      "audition must follow the selected voice's own note");
    setValue(page, page.document.getElementById("percNote3"), "49");
    page.document.getElementById("percAudition").click();
    await settleSends();
    frames = framesOf(page, page.Core.OP.PERCUSSION_NOTE_ON);
    assert.equal(frames.length, 3);
    assert.equal(frames[2].payload[0], 49,
      "audition must follow the edited note immediately");
    emitState(page, { percussionFlags: [1, 0, 1, 0] });
    for (const voice of [0, 2]) {
      const button = percussionVoiceButton(page, voice);
      assert.equal(button.textContent.includes("active"), true,
        `voice P${voice + 1} activity must stay visible on the selector`);
      assert.equal(button.classList.contains("active"), true);
    }
    for (const voice of [1, 3]) {
      const button = percussionVoiceButton(page, voice);
      assert.equal(button.textContent.includes("idle"), true);
      assert.equal(button.classList.contains("active"), false);
    }
    assert.equal(page.document.getElementById("percActivity").textContent,
      "Pulse + Metal");
    emitState(page, { percussionFlags: [0, 0, 0, 0] });
    assert.equal(page.document.getElementById("percActivity").textContent,
      "idle");
    assert.equal(percussionVoiceButton(page, 0).textContent.includes("idle"),
      true);
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Switching voices preserves independent values without touching lane or transport", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {
      flags: page.Core.FLAGS.PLAYING | page.Core.FLAGS.BLE_CONNECTED,
    });
    openSequencer(page);
    selectLane(page, 5);
    assert.equal(page.document.getElementById("percStepLabel").textContent,
      "P3 / step 1");
    openSoundWorkspace(page);
    selectPercussionVoice(page, 1);
    commitEntry(page, "percTune", "3000");
    commitEntry(page, "percTone", "90");
    await sleep(260);
    const transportBefore = framesOf(page, page.Core.OP.SET_TRANSPORT).length;
    selectPercussionVoice(page, 2);
    assert.equal(valueTextOf(page, "percTune"), "6500 Hz",
      "the Metal voice must show its own tune");
    assert.equal(valueTextOf(page, "percTone"), "100",
      "the Metal voice must show its own tone");
    commitEntry(page, "percTone", "50");
    await sleep(130);
    selectPercussionVoice(page, 1);
    assert.equal(valueTextOf(page, "percTune"), "3000 Hz",
      "switching back must preserve the Noise voice's independent tune");
    assert.equal(valueTextOf(page, "percTone"), "90",
      "switching back must preserve the Noise voice's independent tone");
    selectPercussionVoice(page, 0);
    assert.equal(valueTextOf(page, "percTune"), "55 Hz",
      "the Pulse voice must keep its own value");
    assert.equal(valueTextOf(page, "percTone"), "20");
    assert.equal(page.document.getElementById("percStepLabel").textContent,
      "P3 / step 1",
      "voice switching must not alter the selected step");
    assert.equal(laneButton(page, 5).getAttribute("aria-pressed"), "true",
      "voice switching must not alter the selected Sequencer lane");
    assert.equal(framesOf(page, page.Core.OP.SET_TRANSPORT).length,
      transportBefore,
      "voice switching must not send transport commands");
    assert.equal(page.document.getElementById("play")
      .classList.contains("active"), true,
      "voice switching must not stop playback");
    page.document.querySelector('[data-workspace="perform"]').click();
    page.document.querySelector('[data-workspace="sound"]').click();
    assert.equal(percussionVoiceButton(page, 0)
      .getAttribute("aria-pressed"), "true",
      "the selected voice must survive workspace navigation");
    assert.equal(valueTextOf(page, "percTune"), "55 Hz",
      "the selected voice's values must survive workspace navigation");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("STATE updates respect focused, dragging and exact-entry Percussion sessions", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openSoundWorkspace(page);
    const tune = surfaceOf(page, "percTune");
    tune.focus();
    emitState(page, { percussionTune: [100, 100, 100, 100] });
    assert.equal(valueTextOf(page, "percTune"), "55 Hz",
      "a focused knob must keep its session value");
    tune.blur();
    emitState(page, { percussionTune: [100, 100, 100, 100] });
    assert.equal(valueTextOf(page, "percTune"), "100 Hz",
      "external updates must render once the session ends");
    valueButtonOf(page, "percLevel").click();
    const levelEntry = entryOf(page, "percLevel");
    assert.equal(levelEntry.hidden, false);
    emitState(page, { percussionLevel: [30000, 24000, 19000, 22000] });
    assert.equal(valueTextOf(page, "percLevel"), "79%",
      "an open exact entry must not be overwritten");
    levelEntry.value = "80";
    levelEntry.dispatchEvent(keyEvent(page, "Enter"));
    await sleep(130);
    assert.deepEqual(lastParam(page, percussionVoiceParam(page, 0,
      page.Core.PERCUSSION_PARAM.LEVEL)), {
      param: percussionVoiceParam(page, 0, page.Core.PERCUSSION_PARAM.LEVEL),
      value: Math.round((80 * 32767) / 100),
    });
    surfaceOf(page, "percLevel").blur();
    emitState(page, { percussionLevel: [30000, 24000, 19000, 22000] });
    assert.equal(valueTextOf(page, "percLevel"), "92%",
      "external updates must render once the entry session ends");
    const pan = surfaceOf(page, "percPan");
    pan.dispatchEvent(pointerEvent(page, "pointerdown",
      { clientY: 300, pointerId: 251 }));
    emitState(page, { percussionPan: [16384, 0, -8192, 0] });
    assert.equal(valueTextOf(page, "percPan"), "Center",
      "a dragging knob must keep its session value");
    pan.dispatchEvent(pointerEvent(page, "pointerup",
      { clientY: 300, pointerId: 251 }));
    emitState(page, { percussionPan: [16384, 0, -8192, 0] });
    assert.equal(valueTextOf(page, "percPan"), "R 50%",
      "external updates must render after the drag ends");
    selectPercussionVoice(page, 2);
    assert.equal(valueTextOf(page, "percLevel"), "58%",
      "each voice must render its own level");
    assert.equal(valueTextOf(page, "percPan"), "L 25%",
      "each voice must render its own signed pan");
    assert.equal(page.document.getElementById("percNote2").value, "42",
      "each voice must render its own note in the overview");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Transport and metronome operate from the persistent bar without duplicates", async () => {
  const page = await loadPage();
  try {
    assert.equal(page.document.querySelectorAll("[id='tempo']").length, 1,
      "only one tempo slider may exist");
    assert.equal(page.document.querySelectorAll("[id='tempoNumber']").length,
      1, "only one tempo number editor may exist");
    const tempoControl = page.document.getElementById("tempo")
      .closest(".control");
    assert.equal(tempoControl.closest("#transport-bar") !== null, true,
      "the tempo editor must live in the transport bar");
    assert.equal(page.document.getElementById("tempoNumber")
      .closest(".control") === tempoControl, true,
      "the tempo widgets must form one editor");
    const levelControl = page.document.getElementById("level")
      .closest(".control");
    assert.equal(levelControl.closest("#transport-bar") !== null, true,
      "the metronome level editor must live in the transport bar");
    assert.equal(levelControl.querySelector("label").textContent,
      "Metronome level");
    await connect(page);
    setValue(page, page.document.getElementById("tempoNumber"), "137");
    await settleSends();
    assert.equal(page.document.getElementById("tempoOut").textContent,
      "137 BPM");
    assert.deepEqual(lastParam(page, page.Core.PARAM.TEMPO), {
      param: page.Core.PARAM.TEMPO,
      value: 137,
    });
    setValue(page, page.document.getElementById("level"), "40", "input");
    assert.equal(page.document.getElementById("levelOut").textContent, "40%");
    await sleep(160);
    assert.deepEqual(lastParam(page, page.Core.PARAM.METRONOME_LEVEL), {
      param: page.Core.PARAM.METRONOME_LEVEL,
      value: Math.round((40 * 32767) / 100),
    });
    page.document.getElementById("play").click();
    await settleSends();
    assert.equal(lastFrameOf(page, page.Core.OP.SET_TRANSPORT).payload[0], 1);
    page.document.getElementById("stop").click();
    await settleSends();
    assert.equal(lastFrameOf(page, page.Core.OP.SET_TRANSPORT).payload[0], 0);
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Sequencer lane selector exposes all eight lanes and switches editors", async () => {
  const page = await loadPage();
  try {
    openSequencer(page);
    const selector = page.document.getElementById("laneSelector");
    assert.ok(selector, "the unified lane selector must exist");
    const buttons = [...selector.querySelectorAll("button")];
    assert.equal(buttons.length, 8, "every lane must be selectable");
    assert.deepEqual(buttons.map((button) => button.dataset.lane),
      ["0", "1", "2", "3", "4", "5", "6", "7"]);
    assert.deepEqual(buttons.map((button) =>
      button.querySelector(".lane-name").textContent), LANE_NAMES,
      "lane names must be the stable engine names in slot order");
    assert.equal(buttons[0].disabled, true,
      "lane selection must start disabled");
    await connect(page);
    emitState(page, {
      flags: page.Core.FLAGS.PLAYING | page.Core.FLAGS.BLE_CONNECTED,
      laneEnabled: 1, laneLength: 16, laneStep: 2,
      laneStateEnabled: [1, 0, 0, 0, 0, 0, 0, 1],
      laneStateLength: [16, 16, 16, 16, 16, 16, 16, 32],
      laneStateStep: [2, 0, 0, 0, 0, 0, 0, 7],
      textureLaneEnabled: [1, 0],
      textureLaneStep: [4, 0],
      percussionLaneEnabled: [0, 1, 1, 0],
      percussionLaneStep: [0, 3, 9, 0],
    });
    assert.equal(buttons[0].disabled, false);
    assert.deepEqual(buttons.map((button) =>
      button.querySelector(".lane-summary").textContent), [
      "active · 3/16", "active · 5/16", "off · 1/16", "off · 1/16",
      "active · 4/16", "active · 10/16", "off · 1/16", "active · 8/32",
    ], "each lane must summarize enabled state, activity and position");
    assert.equal(laneButton(page, 0).getAttribute("aria-pressed"), "true");
    const editors = laneEditors(page);
    const framesBefore = page.bluetooth.frames.length;
    const expectedVisible = {
      0: ["harmonicGrid", "harmonicInspector"],
      1: ["textureGrid", "textureInspector"],
      2: ["textureGrid", "textureInspector"],
      3: ["percussionGrid", "percussionInspector"],
      6: ["percussionGrid", "percussionInspector"],
      7: ["harmonicGrid", "harmonicInspector"],
    };
    for (const [slot, visibleKeys] of Object.entries(expectedVisible)) {
      selectLane(page, Number(slot));
      for (const button of buttons) {
        assert.equal(button.getAttribute("aria-pressed"),
          String(Number(button.dataset.lane) === Number(slot)),
          `slot ${slot} must be the only pressed lane`);
      }
      for (const [key, editor] of Object.entries(editors)) {
        const expected = visibleKeys.includes(key);
        assert.equal(editor.hidden, !expected,
          `${key} visibility must follow lane ${slot}`);
        assert.equal(editor.inert, !expected,
          `${key} must be inert unless it is the selected lane's editor`);
      }
      assert.equal(page.document.getElementById("rhythmControl").hidden,
        false, "the Rhythm editor must stay available for every lane");
      assert.equal(page.document.getElementById("laneSelectionName")
        .textContent, LANE_NAMES[Number(slot)]);
    }
    assert.equal(page.bluetooth.frames.length, framesBefore,
      "lane selection must be protocol silent");
    const hiddenToggle = page.document.getElementById("texStepGate");
    hiddenToggle.focus();
    assert.notEqual(page.document.activeElement, hiddenToggle,
      "a hidden lane's controls must not receive focus");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Common lane shell edits the selected lane through existing wire operations", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openSequencer(page);
    const enabled = page.document.getElementById("laneEnabled");
    const length = page.document.getElementById("laneLength");
    const division = page.document.getElementById("laneDivision");
    const direction = page.document.getElementById("laneDirection");
    const position = page.document.getElementById("lanePosition");
    const laneParam = (slot, field) => page.Core.laneParam(slot, field);
    enabled.checked = true;
    enabled.dispatchEvent(new page.window.Event("change", { bubbles: true }));
    assert.deepEqual(lastParam(page, laneParam(0, page.Core.LANE.ENABLED)),
      { param: laneParam(0, page.Core.LANE.ENABLED), value: 1 });
    setValue(page, length, "24");
    await settleSends();
    assert.deepEqual(lastParam(page, laneParam(0, page.Core.LANE.LENGTH)),
      { param: laneParam(0, page.Core.LANE.LENGTH), value: 24 });
    setValue(page, division, "3");
    await settleSends();
    assert.deepEqual(lastParam(page, laneParam(0, page.Core.LANE.DIVISION)),
      { param: laneParam(0, page.Core.LANE.DIVISION), value: 3 });
    setValue(page, direction, "2");
    await settleSends();
    assert.deepEqual(lastParam(page, laneParam(0, page.Core.LANE.DIRECTION)),
      { param: laneParam(0, page.Core.LANE.DIRECTION), value: 2 });
    selectLane(page, 7);
    setValue(page, length, "48");
    await settleSends();
    assert.deepEqual(lastParam(page, laneParam(7, page.Core.LANE.LENGTH)),
      { param: laneParam(7, page.Core.LANE.LENGTH), value: 48 },
      "the shared shell must edit Harmonic lane 7 for H2");
    enabled.checked = true;
    enabled.dispatchEvent(new page.window.Event("change", { bubbles: true }));
    await settleSends();
    assert.deepEqual(lastParam(page, laneParam(7, page.Core.LANE.ENABLED)),
      { param: laneParam(7, page.Core.LANE.ENABLED), value: 1 });
    selectLane(page, 1);
    enabled.checked = true;
    enabled.dispatchEvent(new page.window.Event("change", { bubbles: true }));
    await settleSends();
    assert.deepEqual(
      lastParam(page, page.Core.textureLaneParam(0, page.Core.LANE.ENABLED)),
      { param: page.Core.textureLaneParam(0, page.Core.LANE.ENABLED), value: 1 },
      "the shell must edit texture lane 0 through its own wire params");
    setValue(page, length, "32");
    await settleSends();
    assert.deepEqual(
      lastParam(page, page.Core.textureLaneParam(0, page.Core.LANE.LENGTH)),
      { param: page.Core.textureLaneParam(0, page.Core.LANE.LENGTH), value: 32 });
    selectLane(page, 4);
    enabled.checked = true;
    enabled.dispatchEvent(new page.window.Event("change", { bubbles: true }));
    await settleSends();
    assert.deepEqual(
      lastParam(page, page.Core.percussionLaneParam(1, page.Core.LANE.ENABLED)),
      { param: page.Core.percussionLaneParam(1, page.Core.LANE.ENABLED),
        value: 1 },
      "the shell must edit percussion lane 1 through its own wire params");
    setValue(page, division, "2");
    await settleSends();
    assert.deepEqual(
      lastParam(page, page.Core.percussionLaneParam(1, page.Core.LANE.DIVISION)),
      { param: page.Core.percussionLaneParam(1, page.Core.LANE.DIVISION),
        value: 2 });
    emitState(page, { laneStep: 4, laneLength: 24 });
    selectLane(page, 0);
    assert.equal(position.textContent, "5 / 24",
      "the shell must show the selected lane's playback position");
    emitState(page, {
      laneStateStep: [0, 0, 0, 0, 0, 0, 0, 9],
      laneStateLength: [16, 16, 16, 16, 16, 16, 16, 48],
    });
    selectLane(page, 7);
    assert.equal(position.textContent, "10 / 48");
    emitState(page, { textureLaneStep: [2, 6] });
    selectLane(page, 1);
    assert.equal(position.textContent, "3 / 16");
    selectLane(page, 2);
    assert.equal(position.textContent, "7 / 16");
    emitState(page, { percussionLaneStep: [1, 0, 0, 5] });
    selectLane(page, 3);
    assert.equal(position.textContent, "2 / 16");
    selectLane(page, 6);
    assert.equal(position.textContent, "6 / 16");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("H1 and H2 share one Harmonic grid and chord inspector with wire identity", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openSequencer(page);
    const grid = page.document.getElementById("laneSteps");
    assert.equal(grid.querySelectorAll("button").length, 16);
    const notePadsIn = () => [...page.document.getElementById("stepNotes")
      .querySelectorAll("button")];
    stepButton(page, "#laneSteps", 4).click();
    let pads = notePadsIn();
    assert.equal(pads.length, 12);
    pads[4].click();
    let frame = lastFrameOf(page, page.Core.OP.SET_LANE_STEPS);
    assert.equal(frame.payload[0], 0, "H1 edits must target wire lane 0");
    assert.equal(frame.payload[1], 4);
    assert.equal(frame.payload[2], 1);
    pads[0].click();
    assert.ok(stepButton(page, "#laneSteps", 4).textContent.includes(
      `${page.Core.noteName(48)} ${page.Core.noteName(52)}`),
      "chord notes must stay sorted");
    pads[0].click();
    assert.equal(stepButton(page, "#laneSteps", 4).textContent.includes(
      page.Core.noteName(48)), false,
      "toggling a note twice must remove it");
    pads = notePadsIn();
    pads[0].click();
    pads[2].click();
    pads[5].click();
    pads = notePadsIn();
    for (const index of [1, 3, 6, 7, 8, 9, 10, 11]) {
      assert.equal(pads[index].disabled, true,
        "a fifth chord note must be refused");
    }
    setValue(page, page.document.getElementById("stepVelocity"), "88");
    await settleSends();
    frame = lastFrameOf(page, page.Core.OP.SET_LANE_STEPS);
    assert.equal(frame.payload[0], 0,
      "velocity edits must keep targeting the selected Harmonic lane");
    page.document.getElementById("stepAudition").click();
    await settleSends();
    const noteOn = framesOf(page, page.Core.OP.NOTE_ON)
      .slice(-4).map((noteFrame) => [...noteFrame.payload]);
    assert.deepEqual(noteOn, [[48, 88], [50, 88], [52, 88], [53, 88]],
      "audition must play the whole chord at the step velocity");
    await sleep(400);
    const noteOff = framesOf(page, page.Core.OP.NOTE_OFF)
      .slice(-4).map((noteFrame) => [...noteFrame.payload]);
    assert.deepEqual(noteOff, [[48], [50], [52], [53]],
      "audition must release the chord");
    page.document.getElementById("stepClear").click();
    assert.equal(stepButton(page, "#laneSteps", 4)
      .classList.contains("has-notes"), false,
      "a cleared step must become a rest");
    assert.equal(page.document.getElementById("stepAudition")
      .textContent, "Audition step");
    selectLane(page, 7);
    stepButton(page, "#laneSteps", 1).click();
    pads = notePadsIn();
    pads[7].click();
    await settleSends();
    frame = lastFrameOf(page, page.Core.OP.SET_LANE_STEPS);
    assert.equal(frame.payload[0], page.Core.LANE_HARMONIC_SECOND,
      "H2 edits must target wire lane 7");
    assert.equal(frame.payload[1], 1);
    selectLane(page, 0);
    setValue(page, page.document.getElementById("stepOctave"), "4");
    stepButton(page, "#laneSteps", 2).click();
    pads = notePadsIn();
    assert.equal(pads[0].textContent, "C4",
      "the octave control must retune the inspector pads");
    pads[0].click();
    page.document.getElementById("stepAudition").click();
    await settleSends();
    const octaveOn = [...lastFrameOf(page, page.Core.OP.NOTE_ON).payload];
    assert.deepEqual(octaveOn, [60, 100],
      "the octave shift must reach the auditioned note");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Selected steps are retained per lane without touching transport or variations", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {
      flags: page.Core.FLAGS.PLAYING | page.Core.FLAGS.BLE_CONNECTED,
      variationActive: 1,
    });
    openSequencer(page);
    stepButton(page, "#laneSteps", 3).click();
    selectLane(page, 7);
    stepButton(page, "#laneSteps", 1).click();
    assert.equal(page.document.getElementById("stepIndex").value, "1");
    assert.equal(page.document.getElementById("rhythmLaneLabel").textContent,
      "H2", "the Rhythm editor must follow the selected lane");
    const framesBefore = page.bluetooth.frames.length;
    selectLane(page, 0);
    assert.equal(page.document.getElementById("stepIndex").value, "3",
      "H1 must retain its own selected step");
    assert.ok(stepButton(page, "#laneSteps", 3)
      .classList.contains("current"));
    selectLane(page, 7);
    assert.equal(page.document.getElementById("stepIndex").value, "1",
      "H2 must retain its own selected step");
    assert.equal(page.bluetooth.frames.length, framesBefore,
      "lane switching must not send any device command");
    assert.equal(page.document.getElementById("play")
      .classList.contains("active"), true,
      "lane switching must not stop playback");
    assert.equal(variationButton(page, 1).dataset.state, "active",
      "lane switching must not alter the active variation");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Rhythm follows the selected lane with no independent selector", async () => {
  const page = await loadPage();
  try {
    assert.equal(page.document.getElementById("rhythmLane"), null,
      "the independent Rhythm lane selector must be removed");
    await connect(page);
    emitState(page, {
      laneProbability: [100, 90, 80, 70, 60, 50, 40, 30],
      laneVelocityVariation: [0, 10, 20, 30, 40, 50, 60, 70],
      laneRatchet: [1, 2, 3, 4, 5, 6, 7, 8],
      laneSwing: [0, 5, 10, 15, 20, 25, 30, 35],
      laneMicrotiming: [0, -10, 20, -30, 40, -50, 60, -70],
      laneSeed: [1, 2, 3, 4, 5, 6, 7, 8],
    });
    openSequencer(page);
    selectLane(page, 5);
    assert.equal(page.document.getElementById("rhythmLaneLabel").textContent,
      "P3");
    assert.equal(page.document.getElementById("rhythmProbability").value,
      "50", "Rhythm values must bind to the selected lane");
    assert.equal(page.document.getElementById("rhythmMicrotiming").value,
      "-50", "signed microtiming must survive the lane binding");
    const param = (field) => page.Core.laneParam(5, field);
    setValue(page, page.document.getElementById("rhythmProbability"), "37");
    await settleSends();
    assert.deepEqual(lastParam(page, param(page.Core.LANE.PROBABILITY)),
      { param: param(page.Core.LANE.PROBABILITY), value: 37 });
    setValue(page, page.document.getElementById("rhythmVelocityVariation"),
      "12");
    await settleSends();
    assert.deepEqual(lastParam(page, param(page.Core.LANE.VELOCITY_VARIATION)),
      { param: param(page.Core.LANE.VELOCITY_VARIATION), value: 12 });
    setValue(page, page.document.getElementById("rhythmRatchet"), "3");
    await settleSends();
    assert.deepEqual(lastParam(page, param(page.Core.LANE.RATCHET)),
      { param: param(page.Core.LANE.RATCHET), value: 3 });
    setValue(page, page.document.getElementById("rhythmSwing"), "22");
    await settleSends();
    assert.deepEqual(lastParam(page, param(page.Core.LANE.SWING)),
      { param: param(page.Core.LANE.SWING), value: 22 });
    setValue(page, page.document.getElementById("rhythmMicrotiming"), "-40");
    await settleSends();
    assert.deepEqual(lastParam(page, param(page.Core.LANE.MICROTIMING)),
      { param: param(page.Core.LANE.MICROTIMING), value: -40 },
      "signed microtiming must keep its sign on the wire");
    setValue(page, page.document.getElementById("rhythmSeed"), "123456");
    await settleSends();
    assert.deepEqual(lastParam(page, param(page.Core.LANE.SEED)),
      { param: param(page.Core.LANE.SEED), value: 123456 });
    page.document.getElementById("rhythmSeedRandomize").click();
    await settleSends();
    const seedFrame = lastParam(page, param(page.Core.LANE.SEED));
    assert.ok((seedFrame.value >>> 0) <= 0xffffffff,
      "a randomized rhythm seed must stay inside the 32-bit range");
    selectLane(page, 0);
    assert.equal(page.document.getElementById("rhythmLaneLabel").textContent,
      "H1");
    assert.equal(page.document.getElementById("rhythmProbability").value,
      "100", "switching lanes must rebind the Rhythm values");
    assert.equal(page.document.getElementById("rhythmMicrotiming").value,
      "0");
    selectLane(page, 4);
    assert.equal(page.document.getElementById("rhythmProbability").value,
      "60");
    setValue(page, page.document.getElementById("rhythmProbability"), "55");
    await settleSends();
    assert.deepEqual(
      lastParam(page, page.Core.laneParam(4, page.Core.LANE.PROBABILITY)),
      { param: page.Core.laneParam(4, page.Core.LANE.PROBABILITY),
        value: 55 },
      "Rhythm edits must target the newly selected lane");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Euclidean controls remain complete inside a progressive-disclosure group", async () => {
  const page = await loadPage();
  try {
    const details = page.document.getElementById("rhythmEuclid");
    assert.equal(details.tagName, "DETAILS",
      "the Euclidean group must be a disclosure");
    for (const id of ["rhythmEuclidEnabled", "rhythmEuclidSteps",
      "rhythmEuclidPulses", "rhythmEuclidRotation", "rhythmEuclidApply"]) {
      const element = page.document.getElementById(id);
      assert.ok(element, `${id} must remain present`);
      assert.equal(element.closest("#rhythmEuclid") !== null, true,
        `${id} must live in the Euclidean disclosure`);
    }
    await connect(page);
    emitState(page, {});
    openSequencer(page);
    selectLane(page, 2);
    details.open = true;
    setValue(page, page.document.getElementById("rhythmEuclidSteps"), "16");
    setValue(page, page.document.getElementById("rhythmEuclidPulses"), "5");
    setValue(page, page.document.getElementById("rhythmEuclidRotation"), "2");
    page.document.getElementById("rhythmEuclidApply").click();
    await settleSends();
    const mask = page.Core.euclideanMask(16, 5, 2);
    const low = Number(mask & 0xffffffffn) | 0;
    const high = Number((mask >> 32n) & 0xffffffffn) | 0;
    const param = (field) => page.Core.laneParam(2, field);
    assert.deepEqual(lastParam(page, param(page.Core.LANE.EUCLID_ENABLED)),
      { param: param(page.Core.LANE.EUCLID_ENABLED), value: 1 },
      "applying a mask must enable Euclid for the selected lane");
    assert.deepEqual(lastParam(page, param(page.Core.LANE.EUCLID_MASK_LO)),
      { param: param(page.Core.LANE.EUCLID_MASK_LO), value: low });
    assert.deepEqual(lastParam(page, param(page.Core.LANE.EUCLID_MASK_HI)),
      { param: param(page.Core.LANE.EUCLID_MASK_HI), value: high });
    assert.equal(page.document.getElementById("rhythmEuclidEnabled").checked,
      true);
    page.document.getElementById("rhythmEuclidEnabled").checked = false;
    page.document.getElementById("rhythmEuclidEnabled")
      .dispatchEvent(new page.window.Event("change", { bubbles: true }));
    assert.deepEqual(lastParam(page, param(page.Core.LANE.EUCLID_ENABLED)),
      { param: param(page.Core.LANE.EUCLID_ENABLED), value: 0 });
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Patterns longer than sixteen steps use deliberate 16-step pages", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, { laneLength: 64 });
    openSequencer(page);
    const grid = page.document.getElementById("laneSteps");
    assert.equal(grid.querySelectorAll("button").length, 16,
      "a page must show sixteen steps");
    const pager = page.document.getElementById("lanePager");
    assert.equal(pager.hidden, false,
      "a 64-step pattern must offer deliberate pages");
    assert.equal(page.document.getElementById("lanePageOut").textContent,
      "Page 1 / 4");
    assert.equal(page.document.getElementById("lanePagePrev").disabled, true);
    page.document.getElementById("lanePageNext").click();
    assert.equal([...grid.querySelectorAll("button")][0].dataset.step, "16",
      "the next page must start at step 17");
    assert.equal(page.document.getElementById("lanePageOut").textContent,
      "Page 2 / 4");
    assert.equal(page.document.getElementById("stepIndex")
      .querySelectorAll("option").length, 64,
      "every step must stay reachable from the step select");
    setValue(page, page.document.getElementById("stepIndex"), "60");
    assert.equal([...grid.querySelectorAll("button")][0].dataset.step, "48",
      "selecting a step must reveal its page");
    assert.equal(page.document.getElementById("stepIndex").value, "60");
    assert.ok(stepButton(page, "#laneSteps", 60)
      .classList.contains("current"));
    assert.equal(grid.querySelectorAll("button").length, 16);
    emitState(page, { laneLength: 16 });
    assert.equal(pager.hidden, true,
      "a 16-step pattern must not show paging controls");
    emitState(page, { textureLaneLength: [64, 16] });
    selectLane(page, 1);
    assert.equal(page.document.getElementById("texPager").hidden, false);
    assert.equal(page.document.getElementById("texLane1Steps")
      .querySelectorAll("button").length, 16);
    page.document.getElementById("texPageNext").click();
    assert.equal([...page.document.getElementById("texLane1Steps")
      .querySelectorAll("button")][0].dataset.step, "16");
    selectLane(page, 2);
    assert.equal(page.document.getElementById("texPager").hidden, true);
    emitState(page, { percussionLaneLength: [64, 16, 16, 16] });
    selectLane(page, 3);
    assert.equal(page.document.getElementById("percPager").hidden, false);
    assert.equal(page.document.querySelector(
      "#percLanes [data-lane='0'] .step-grid")
      .querySelectorAll("button").length, 16);
    selectLane(page, 4);
    assert.equal(page.document.getElementById("percPager").hidden, true);
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Clear lane is separated from routine edits and requires confirmation", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openSequencer(page);
    const clear = page.document.getElementById("laneClear");
    assert.notEqual(clear.closest(".inline"),
      page.document.getElementById("laneEnabled").closest(".inline"),
      "Clear lane must be separated from the routine lane edits");
    clear.click();
    assert.equal(framesOf(page, page.Core.OP.CLEAR_LANE).length, 0,
      "the first press must not clear anything");
    assert.equal(clear.textContent, "Confirm clear lane",
      "the first press must ask for confirmation");
    clear.click();
    assert.equal(lastFrameOf(page, page.Core.OP.CLEAR_LANE).payload[0], 0,
      "confirming must clear the selected Harmonic lane 0");
    assert.equal(clear.textContent, "Clear lane");
    selectLane(page, 7);
    clear.click();
    selectLane(page, 0);
    assert.equal(clear.textContent, "Clear lane",
      "switching lanes must disarm a pending clear");
    clear.click();
    assert.equal(framesOf(page, page.Core.OP.CLEAR_LANE).length, 1,
      "a disarmed button must ask again before clearing");
    selectLane(page, 2);
    clear.click();
    clear.click();
    await settleSends();
    assert.equal(lastFrameOf(page, page.Core.OP.CLEAR_TEXTURE_LANE)
      .payload[0], 1,
      "clearing T2 must use the texture lane clear operation");
    selectLane(page, 6);
    clear.click();
    clear.click();
    await settleSends();
    assert.equal(lastFrameOf(page, page.Core.OP.CLEAR_PERCUSSION_LANE)
      .payload[0], 3,
      "clearing P4 must use the percussion lane clear operation");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Variation changes reload lane data and edits never target a stale lane", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openSequencer(page);
    selectLane(page, 7);
    const laneRequestsBefore = framesOf(page, page.Core.OP.GET_LANE).length;
    const textureRequestsBefore =
      framesOf(page, page.Core.OP.GET_TEXTURE_LANE).length;
    const percussionRequestsBefore =
      framesOf(page, page.Core.OP.GET_PERCUSSION_LANE).length;
    emitState(page, { variationActive: 1 });
    await settleSends();
    assert.ok(framesOf(page, page.Core.OP.GET_LANE).length >
      laneRequestsBefore,
      "a variation change must reload the Harmonic lane data");
    assert.ok(framesOf(page, page.Core.OP.GET_TEXTURE_LANE).length >
      textureRequestsBefore,
      "a variation change must reload the Texture lane data");
    assert.ok(framesOf(page, page.Core.OP.GET_PERCUSSION_LANE).length >
      percussionRequestsBefore,
      "a variation change must reload the Percussion lane data");
    stepButton(page, "#laneSteps", 0).click();
    const pad = [...page.document.getElementById("stepNotes")
      .querySelectorAll("button")][0];
    pad.click();
    assert.equal(lastFrameOf(page, page.Core.OP.SET_LANE_STEPS).payload[0],
      page.Core.LANE_HARMONIC_SECOND,
      "H2 edits must keep targeting lane 7 after the reload");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("P1 to P4 share one Percussion step inspector bound to the unified selection", async () => {
  const page = await loadPage();
  try {
    assert.equal(page.document.getElementById("percStepLane") === null, true,
      "the duplicate Percussion lane selector must be removed");
    await connect(page);
    emitState(page, {});
    openSequencer(page);
    selectLane(page, 3);
    assert.equal(page.document.getElementById("percStepLabel").textContent,
      "P1 / step 1");
    assert.equal(page.document.getElementById("percussionLaneName")
      .textContent, "P1");
    stepButton(page, "#percLanes [data-lane='0'] .step-grid", 2).click();
    percStepToggle(page, "percStepGate", true);
    let frame = lastFrameOf(page, page.Core.OP.SET_PERCUSSION_STEPS);
    assert.equal(frame.payload[0], 0,
      "P1 step edits must target percussion lane 0");
    assert.equal(frame.payload[1], 2,
      "P1 step edits must target the selected step");
    const framesBefore = page.bluetooth.frames.length;
    selectLane(page, 5);
    assert.equal(page.bluetooth.frames.length, framesBefore,
      "Percussion lane switching must stay protocol silent");
    assert.equal(page.document.getElementById("percStepLabel").textContent,
      "P3 / step 1");
    assert.equal(page.document.getElementById("percStepIndex").value, "0",
      "P3 must retain its own selected step");
    stepButton(page, "#percLanes [data-lane='2'] .step-grid", 5).click();
    percStepToggle(page, "percStepAccent", true);
    await settleSends();
    frame = lastFrameOf(page, page.Core.OP.SET_PERCUSSION_STEPS);
    assert.equal(frame.payload[0], 2,
      "P3 step edits must target percussion lane 2");
    assert.equal(frame.payload[1], 5);
    selectLane(page, 3);
    assert.equal(page.document.getElementById("percStepIndex").value, "2",
      "P1 must retain its own selected step");
    assert.equal(page.document.getElementById("rhythmLaneLabel").textContent,
      "P1", "the Rhythm editor must follow the selected Percussion lane");
    for (const [slot, lane] of [[3, 0], [4, 1], [5, 2], [6, 3]]) {
      selectLane(page, slot);
      stepButton(page, `#percLanes [data-lane='${lane}'] .step-grid`, 1)
        .click();
      percStepToggle(page, "percStepGate", true);
      await settleSends();
      frame = lastFrameOf(page, page.Core.OP.SET_PERCUSSION_STEPS);
      assert.equal(frame.payload[0], lane,
        `lane slot ${slot} edits must target wire lane ${lane}`);
    }
    emitState(page, { percussionLaneLength: [64, 64, 64, 64] });
    selectLane(page, 4);
    setValue(page, page.document.getElementById("percStepIndex"), "60");
    assert.equal([...page.document.querySelector(
      "#percLanes [data-lane='1'] .step-grid")
      .querySelectorAll("button")][0].dataset.step, "48",
      "selecting a step beyond the current page must reveal its page");
    assert.ok(stepButton(page, "#percLanes [data-lane='1'] .step-grid", 60)
      .classList.contains("current"));
    assert.equal(page.document.getElementById("percStepLabel").textContent,
      "P2 / step 61");
    assert.equal(page.document.getElementById("percStepIndex")
      .querySelectorAll("option").length, 64,
      "every step must stay reachable from the step select");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Percussion step inspector exposes every flag and value with existing ranges", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openSequencer(page);
    selectLane(page, 3);
    const specs = [
      ["percStepVelocity", "Velocity", 1, 127],
      ["percStepTune", "Tune offset", 0, 127],
      ["percStepDecay", "Decay scale", 0, 127],
      ["percStepTone", "Tone offset", 0, 127],
      ["percStepDirt", "Dirt offset", 0, 127],
    ];
    for (const [id, label, min, max] of specs) {
      const surface = surfaceOf(page, id);
      assert.equal(surface.getAttribute("aria-label"), label,
        `${id} must keep its existing name`);
      assert.equal(surface.getAttribute("aria-valuemin"), String(min),
        `${id} must keep its existing minimum`);
      assert.equal(surface.getAttribute("aria-valuemax"), String(max),
        `${id} must keep its existing maximum`);
    }
    for (const id of ["percStepGate", "percStepAccent"]) {
      const box = page.document.getElementById(id);
      assert.equal(box.tagName, "INPUT",
        `${id} must remain a one-shot step flag`);
      assert.equal(box.type, "checkbox");
    }
    const noteOnsBefore = framesOf(page,
      page.Core.OP.PERCUSSION_NOTE_ON).length;
    stepButton(page, "#percLanes [data-lane='0'] .step-grid", 2).click();
    percStepToggle(page, "percStepGate", true);
    percStepToggle(page, "percStepAccent", true);
    await settleSends();
    assert.equal(framesOf(page, page.Core.OP.PERCUSSION_NOTE_ON).length,
      noteOnsBefore,
      "Gate and Accent must stay one-shot step flags, never live triggers");
    assert.deepEqual(percStepBytesOf(page),
      [page.Core.PERCUSSION_STEP.GATE | page.Core.PERCUSSION_STEP.ACCENT,
        100, 64, 64, 64, 64],
      "a gated accented step must encode both flags with centre values");
    assert.ok(stepButton(page, "#percLanes [data-lane='0'] .step-grid", 2)
      .textContent.includes("GA"),
      "the grid must summarize gate and accent");
    percStepEntryCommit(page, "percStepVelocity", 88);
    percStepEntryCommit(page, "percStepTune", 70);
    percStepEntryCommit(page, "percStepDecay", 12);
    percStepEntryCommit(page, "percStepTone", 120);
    percStepEntryCommit(page, "percStepDirt", 0);
    await sleep(160);
    assert.deepEqual(percStepBytesOf(page),
      [page.Core.PERCUSSION_STEP.GATE | page.Core.PERCUSSION_STEP.ACCENT,
        88, 70, 12, 120, 0],
      "every step value must reach the wire through the compact controls");
    const framesBefore = framesOf(page,
      page.Core.OP.SET_PERCUSSION_STEPS).length;
    percStepEntryCommit(page, "percStepVelocity", 999);
    assert.equal(valueTextOf(page, "percStepVelocity"), "88",
      "exact entry must be validated against the existing range");
    await sleep(160);
    assert.equal(framesOf(page, page.Core.OP.SET_PERCUSSION_STEPS).length,
      framesBefore, "an out-of-range value must not reach the wire");
    const inspector = page.document.getElementById("percussionStepControl");
    for (const button of inspector.querySelectorAll("button")) {
      assert.equal(/audition/i.test(button.textContent), false,
        "the step inspector must not borrow the Sound Audition name");
    }
    assert.equal(page.document.getElementById("percAudition")
      .closest("#sound-percussion") !== null, true,
      "Audition must stay in the Sound workspace's Percussion subview");
    assert.equal(inspector.contains(
      page.document.getElementById("percAudition")), false,
      "the step inspector must not contain the Audition action");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Percussion clear step clears only the selected step and lane", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openSequencer(page);
    selectLane(page, 3);
    stepButton(page, "#percLanes [data-lane='0'] .step-grid", 2).click();
    percStepToggle(page, "percStepGate", true);
    percStepToggle(page, "percStepAccent", true);
    percStepEntryCommit(page, "percStepVelocity", 88);
    await sleep(160);
    assert.deepEqual(percStepBytesOf(page),
      [page.Core.PERCUSSION_STEP.GATE | page.Core.PERCUSSION_STEP.ACCENT,
        88, 64, 64, 64, 64]);
    selectLane(page, 6);
    stepButton(page, "#percLanes [data-lane='3'] .step-grid", 4).click();
    percStepToggle(page, "percStepGate", true);
    assert.equal(percStepBytesOf(page)[0], page.Core.PERCUSSION_STEP.GATE);
    selectLane(page, 3);
    stepButton(page, "#percLanes [data-lane='0'] .step-grid", 4).click();
    percStepToggle(page, "percStepGate", true);
    page.document.getElementById("percStepClear").click();
    await settleSends();
    assert.deepEqual(percStepBytesOf(page), [0, 100, 64, 64, 64, 64],
      "clearing a step must drop its flags while keeping the stored values");
    assert.equal(page.document.getElementById("percStepGate").checked,
      false, "clearing must reset the inspector Gate flag");
    assert.equal(page.document.getElementById("percStepAccent").checked,
      false, "clearing must reset the inspector Accent flag");
    assert.equal(stepButton(page, "#percLanes [data-lane='0'] .step-grid", 4)
      .classList.contains("has-notes"), false,
      "a cleared step must read as empty");
    assert.equal(stepButton(page, "#percLanes [data-lane='0'] .step-grid", 2)
      .classList.contains("has-notes"), true,
      "clear step must not touch other steps of the lane");
    selectLane(page, 6);
    assert.equal(stepButton(page, "#percLanes [data-lane='3'] .step-grid", 4)
      .classList.contains("has-notes"), true,
      "clear step must not touch the other Percussion lanes");
    const clearStepRow = page.document.getElementById("percStepClear")
      .closest(".inline");
    assert.notEqual(clearStepRow,
      page.document.getElementById("percStepIndex").closest(".inline"),
      "Clear step must be separated from routine step edits");
    assert.equal(page.document.getElementById("percussionStepControl")
      .contains(page.document.getElementById("laneClear")), false,
      "the destructive Clear lane must stay in the common lane shell");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("T1 and T2 share one Texture step inspector bound to the unified selection", async () => {
  const page = await loadPage();
  try {
    assert.equal(page.document.getElementById("texStepLane") === null, true,
      "the duplicate Texture lane selector must be removed");
    await connect(page);
    emitState(page, {});
    openSequencer(page);
    selectLane(page, 2);
    assert.equal(page.document.getElementById("texStepLabel").textContent,
      "T2 / step 1");
    assert.equal(page.document.getElementById("textureLaneName").textContent,
      "T2");
    stepButton(page, "#texLane2Steps", 3).click();
    assert.equal(page.document.getElementById("texStepIndex").value, "3");
    page.document.getElementById("texStepGate").checked = true;
    page.document.getElementById("texStepGate")
      .dispatchEvent(new page.window.Event("change", { bubbles: true }));
    let frame = lastFrameOf(page, page.Core.OP.SET_TEXTURE_STEPS);
    assert.equal(frame.payload[0], 1,
      "T2 step edits must target texture lane 1");
    assert.equal(frame.payload[1], 3,
      "T2 step edits must target the selected step");
    const framesBefore = page.bluetooth.frames.length;
    selectLane(page, 1);
    assert.equal(page.bluetooth.frames.length, framesBefore,
      "Texture lane switching must stay protocol silent");
    assert.equal(page.document.getElementById("texStepLabel").textContent,
      "T1 / step 1");
    assert.equal(page.document.getElementById("texStepIndex").value, "0",
      "T1 must retain its own selected step");
    stepButton(page, "#texLane1Steps", 5).click();
    page.document.getElementById("texStepBurstFlag").checked = true;
    page.document.getElementById("texStepBurstFlag")
      .dispatchEvent(new page.window.Event("change", { bubbles: true }));
    await settleSends();
    frame = lastFrameOf(page, page.Core.OP.SET_TEXTURE_STEPS);
    assert.equal(frame.payload[0], 0,
      "T1 step edits must target texture lane 0");
    assert.equal(frame.payload[1], 5);
    selectLane(page, 2);
    assert.equal(page.document.getElementById("texStepIndex").value, "3",
      "T2 must retain its own selected step");
    assert.equal(page.document.getElementById("rhythmLaneLabel").textContent,
      "T2", "the Rhythm editor must follow the selected Texture lane");
    emitState(page, { textureLaneLength: [64, 64] });
    selectLane(page, 1);
    setValue(page, page.document.getElementById("texStepIndex"), "60");
    assert.equal([...page.document.getElementById("texLane1Steps")
      .querySelectorAll("button")][0].dataset.step, "48",
      "selecting a step beyond the current page must reveal its page");
    assert.ok(stepButton(page, "#texLane1Steps", 60)
      .classList.contains("current"));
    assert.equal(page.document.getElementById("texStepLabel").textContent,
      "T1 / step 61");
    assert.equal(page.document.getElementById("texStepIndex")
      .querySelectorAll("option").length, 64,
      "every step must stay reachable from the step select");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

function texStepToggle(page, id, on) {
  const box = page.document.getElementById(id);
  box.checked = on;
  box.dispatchEvent(new page.window.Event("change", { bubbles: true }));
}

function texStepEntryCommit(page, id, value) {
  valueButtonOf(page, id).click();
  const entry = entryOf(page, id);
  entry.value = String(value);
  entry.dispatchEvent(keyEvent(page, "Enter"));
}

function texStepBytesOf(page) {
  const frame = lastFrameOf(page, page.Core.OP.SET_TEXTURE_STEPS);
  return [...frame.payload.slice(3)];
}

function percStepToggle(page, id, on) {
  const box = page.document.getElementById(id);
  box.checked = on;
  box.dispatchEvent(new page.window.Event("change", { bubbles: true }));
}

function percStepEntryCommit(page, id, value) {
  valueButtonOf(page, id).click();
  const entry = entryOf(page, id);
  entry.value = String(value);
  entry.dispatchEvent(keyEvent(page, "Enter"));
}

function percStepBytesOf(page) {
  const frame = lastFrameOf(page, page.Core.OP.SET_PERCUSSION_STEPS);
  return [...frame.payload.slice(3)];
}

test("Texture step inspector exposes every flag and value with existing ranges", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openSequencer(page);
    selectLane(page, 1);
    const specs = [
      ["texStepVelocity", "Velocity", 1, 127],
      ["texStepCutoff", "Cutoff", 0, 127],
      ["texStepResonance", "Resonance", 0, 127],
      ["texStepBurst", "Burst", 0, 127],
      ["texStepHoldValue", "Hold", 0, 127],
    ];
    for (const [id, label, min, max] of specs) {
      const surface = surfaceOf(page, id);
      assert.equal(surface.getAttribute("aria-label"), label,
        `${id} must keep its existing name`);
      assert.equal(surface.getAttribute("aria-valuemin"), String(min),
        `${id} must keep its existing minimum`);
      assert.equal(surface.getAttribute("aria-valuemax"), String(max),
        `${id} must keep its existing maximum`);
    }
    stepButton(page, "#texLane1Steps", 2).click();
    for (const [id] of [["texStepCutoff"], ["texStepResonance"],
      ["texStepBurst"], ["texStepHoldValue"]]) {
      assert.equal(controlRoot(page, id).classList.contains("ctl-inactive"),
        true, `${id} must be dimmed while its flag is off`);
    }
    texStepEntryCommit(page, "texStepCutoff", 12);
    await sleep(160);
    assert.deepEqual(texStepBytesOf(page),
      [0, 100, 12, 48, 14, 64],
      "a dimmed value must stay operable and reach the wire");
    texStepToggle(page, "texStepFilter", true);
    assert.equal(texStepBytesOf(page)[0], page.Core.TEXTURE_STEP.FILTER,
      "a filter step must encode the Filter flag");
    assert.equal(controlRoot(page, "texStepCutoff")
      .classList.contains("ctl-inactive"), false,
      "the cutoff value must be active while the Filter flag is on");
    assert.equal(controlRoot(page, "texStepHoldValue")
      .classList.contains("ctl-inactive"), true,
      "the hold value must stay dimmed until S&H is on");
    texStepToggle(page, "texStepGate", true);
    texStepToggle(page, "texStepBurstFlag", true);
    texStepToggle(page, "texStepHold", true);
    await settleSends();
    assert.equal(texStepBytesOf(page)[0],
      page.Core.TEXTURE_STEP.GATE | page.Core.TEXTURE_STEP.BURST |
      page.Core.TEXTURE_STEP.FILTER | page.Core.TEXTURE_STEP.HOLD,
      "every flag must be encodable together on one step");
    assert.ok(stepButton(page, "#texLane1Steps", 2).textContent.includes(
      "GBFH"), "the grid must summarize all four flags");
    texStepEntryCommit(page, "texStepVelocity", 88);
    texStepEntryCommit(page, "texStepResonance", 34);
    texStepEntryCommit(page, "texStepBurst", 21);
    texStepEntryCommit(page, "texStepHoldValue", 90);
    await sleep(160);
    assert.deepEqual(texStepBytesOf(page),
      [page.Core.TEXTURE_STEP.GATE | page.Core.TEXTURE_STEP.BURST |
        page.Core.TEXTURE_STEP.FILTER | page.Core.TEXTURE_STEP.HOLD,
        88, 12, 34, 21, 90],
      "every step value must reach the wire through the compact controls");
    const framesBefore = framesOf(page, page.Core.OP.SET_TEXTURE_STEPS).length;
    texStepEntryCommit(page, "texStepVelocity", 999);
    assert.equal(valueTextOf(page, "texStepVelocity"), "88",
      "exact entry must be validated against the existing range");
    await sleep(160);
    assert.equal(framesOf(page, page.Core.OP.SET_TEXTURE_STEPS).length,
      framesBefore, "an out-of-range value must not reach the wire");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Texture clear step clears only the selected step and keeps its values", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openSequencer(page);
    selectLane(page, 1);
    stepButton(page, "#texLane1Steps", 2).click();
    texStepToggle(page, "texStepGate", true);
    texStepEntryCommit(page, "texStepVelocity", 88);
    await sleep(160);
    assert.deepEqual(texStepBytesOf(page),
      [page.Core.TEXTURE_STEP.GATE, 88, 64, 48, 14, 64]);
    stepButton(page, "#texLane1Steps", 4).click();
    texStepToggle(page, "texStepHold", true);
    assert.equal(texStepBytesOf(page)[0], page.Core.TEXTURE_STEP.HOLD,
      "an S&H step must encode the S&H flag");
    page.document.getElementById("texStepClear").click();
    await settleSends();
    assert.deepEqual(texStepBytesOf(page), [0, 100, 64, 48, 14, 64],
      "clearing a step must drop its flags while keeping the stored values");
    assert.equal(stepButton(page, "#texLane1Steps", 4)
      .classList.contains("has-notes"), false,
      "a cleared step must read as empty");
    assert.equal(page.document.getElementById("texStepGate").checked, false);
    assert.equal(page.document.getElementById("texStepHold").checked, false,
      "clearing must reset the inspector flags");
    assert.equal(stepButton(page, "#texLane1Steps", 2)
      .classList.contains("has-notes"), true,
      "clear step must not touch other steps of the lane");
    selectLane(page, 2);
    assert.equal(stepButton(page, "#texLane2Steps", 4)
      .classList.contains("has-notes"), false,
      "clear step must not touch the other Texture lane");
    const clearStepRow = page.document.getElementById("texStepClear")
      .closest(".inline");
    assert.notEqual(clearStepRow,
      page.document.getElementById("texStepIndex").closest(".inline"),
      "Clear step must be separated from routine step edits");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

function openFxWorkspace(page) {
  page.document.querySelector(
    '#workspace-nav [data-workspace="fx"]').click();
}

function fxPanel(page, id) {
  const marker = page.document.getElementById(id);
  assert.ok(marker, `${id} must exist`);
  const panel = marker.closest(".control");
  assert.ok(panel, `${id} must live in a processor panel`);
  return panel;
}

function fxGroup(page, panel, title) {
  const groups = [...panel.querySelectorAll(".sound-group")];
  const group = groups.find((candidate) =>
    candidate.querySelector("h4")?.textContent.trim() === title);
  assert.ok(group, `${title} group must exist`);
  return group;
}

test("FX & Mod presents Delay and Reverb processor panels with fader sends", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openFxWorkspace(page);
    const delay = fxPanel(page, "delayActivity");
    const reverb = fxPanel(page, "reverbActivity");
    assert.notEqual(delay, reverb,
      "Delay and Reverb must be distinct processor panels");
    assert.equal(delay.querySelector(".control-head label").textContent,
      "Delay");
    assert.equal(reverb.querySelector(".control-head label").textContent,
      "Reverb");
    assert.equal(delay.closest("#workspace-fx") !== null, true);
    assert.equal(reverb.closest("#workspace-fx") !== null, true);
    for (const id of ["delayHarmonicSend", "delayTextureSend",
      "delayPercussionSend", "reverbHarmonicSend", "reverbTextureSend",
      "reverbPercussionSend", "delayWet", "reverbWet"]) {
      const root = controlRoot(page, id);
      assert.equal(root.classList.contains("ctl"), true, `${id} must exist`);
      assert.equal(root.classList.contains("ctl-fader"), true,
        `${id} must be a fader`);
    }
    for (const [id, label] of [
      ["delayHarmonicSend", "Harmonic send"],
      ["delayTextureSend", "Texture send"],
      ["delayPercussionSend", "Percussion send"],
      ["reverbHarmonicSend", "Harmonic send"],
      ["reverbTextureSend", "Texture send"],
      ["reverbPercussionSend", "Percussion send"],
      ["delayWet", "Wet mix"],
      ["reverbWet", "Wet mix"],
    ]) {
      assert.equal(surfaceOf(page, id).getAttribute("aria-label"), label,
        `${id} must keep its send label`);
    }
    emitState(page, {
      delayHarmonicSend: 12000,
      delayTextureSend: 8000,
      delayPercussionSend: 32767,
      reverbHarmonicSend: 4000,
      reverbTextureSend: 16000,
      reverbPercussionSend: 0,
      textureFxSend: 8000,
      delayWet: 10000,
      reverbWet: 12000,
    });
    assert.equal(valueTextOf(page, "delayHarmonicSend"), "37%");
    assert.equal(valueTextOf(page, "delayTextureSend"), "24%");
    assert.equal(valueTextOf(page, "delayPercussionSend"), "100%");
    assert.equal(valueTextOf(page, "reverbHarmonicSend"), "12%");
    assert.equal(valueTextOf(page, "reverbTextureSend"), "49%");
    assert.equal(valueTextOf(page, "reverbPercussionSend"), "0%");
    assert.equal(valueTextOf(page, "delayWet"), "31%",
      "wet mixes must keep the existing Q15 rounding");
    assert.equal(valueTextOf(page, "reverbWet"), "37%");
    assert.equal(valueTextOf(page, "texFxSend"), "24%",
      "the Sound workspace FX send must mirror the delay Texture send level");
    commitEntry(page, "delayHarmonicSend", "50");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.DELAY_HARMONIC_SEND), {
      param: page.Core.PARAM.DELAY_HARMONIC_SEND,
      value: Math.round((50 * 32767) / 100),
    }, "delay send edits must keep the percent-to-Q15 conversion");
    commitEntry(page, "reverbPercussionSend", "60");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.REVERB_PERCUSSION_SEND), {
      param: page.Core.PARAM.REVERB_PERCUSSION_SEND,
      value: Math.round((60 * 32767) / 100),
    }, "reverb send edits must keep the percent-to-Q15 conversion");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Delay processor keeps Time, Taps, Mode, Feedback, Damping and Movement", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openFxWorkspace(page);
    const delay = fxPanel(page, "delayActivity");
    for (const id of ["delayTime", "delayFeedback", "delayDamping",
      "delayModDepth", "delayModRate"]) {
      const root = controlRoot(page, id);
      assert.equal(root.classList.contains("ctl-knob"), true,
        `${id} must be a knob`);
      assert.equal(delay.contains(root), true,
        `${id} must stay in the Delay panel`);
    }
    const taps = page.document.getElementById("delayTaps");
    assert.equal(taps.tagName, "SELECT", "Taps must remain a discrete select");
    assert.deepEqual([...taps.options].map((option) => option.textContent),
      ["1", "2", "3", "4"]);
    const mode = page.document.getElementById("delayMode");
    assert.equal(mode.tagName, "SELECT", "Mode must remain a discrete select");
    assert.deepEqual([...mode.options].map((option) => option.textContent),
      ["Ping-pong", "Multi-tap"]);
    assert.equal(surfaceOf(page, "delayTime").getAttribute("aria-valuemin"),
      "1");
    assert.equal(surfaceOf(page, "delayTime").getAttribute("aria-valuemax"),
      "279");
    assert.equal(valueTextOf(page, "delayTime"), "120 ms");
    assert.equal(entryOf(page, "delayModDepth").max, "20",
      "delay movement depth must keep its 0-20 ms range");
    assert.equal(entryOf(page, "delayModRate").max, "5000",
      "delay movement rate must keep its 0-5000 mHz range");
    const movement = fxGroup(page, delay, "Movement");
    assert.equal(movement.contains(controlRoot(page, "delayModDepth")), true,
      "delay mod depth must be grouped under Movement");
    assert.equal(movement.contains(controlRoot(page, "delayModRate")), true,
      "delay mod rate must be grouped under Movement");
    commitEntry(page, "delayTime", "200");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.DELAY_TIME_MS), {
      param: page.Core.PARAM.DELAY_TIME_MS,
      value: 200,
    });
    setValue(page, taps, "2");
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.DELAY_TAPS), {
      param: page.Core.PARAM.DELAY_TAPS,
      value: 2,
    });
    setValue(page, mode, "1");
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.DELAY_MODE), {
      param: page.Core.PARAM.DELAY_MODE,
      value: 1,
    });
    commitEntry(page, "delayFeedback", "50");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.DELAY_FEEDBACK), {
      param: page.Core.PARAM.DELAY_FEEDBACK,
      value: 15000,
    }, "feedback edits must keep the percent-to-30000 conversion");
    commitEntry(page, "delayDamping", "60");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.DELAY_DAMPING), {
      param: page.Core.PARAM.DELAY_DAMPING,
      value: Math.round((60 * 32767) / 100),
    });
    commitEntry(page, "delayWet", "31");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.DELAY_WET), {
      param: page.Core.PARAM.DELAY_WET,
      value: Math.round((31 * 32767) / 100),
    });
    commitEntry(page, "delayModDepth", "12");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.DELAY_MOD_DEPTH_MS), {
      param: page.Core.PARAM.DELAY_MOD_DEPTH_MS,
      value: 12,
    });
    commitEntry(page, "delayModRate", "900");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.DELAY_MOD_RATE_MILLIHZ), {
      param: page.Core.PARAM.DELAY_MOD_RATE_MILLIHZ,
      value: 900,
    });
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Reverb processor keeps Size, Damping, Wet, Movement and status semantics", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openFxWorkspace(page);
    const reverb = fxPanel(page, "reverbActivity");
    for (const id of ["reverbSize", "reverbDamping", "reverbModDepth",
      "reverbModRate"]) {
      const root = controlRoot(page, id);
      assert.equal(root.classList.contains("ctl-knob"), true,
        `${id} must be a knob`);
      assert.equal(reverb.contains(root), true,
        `${id} must stay in the Reverb panel`);
    }
    assert.equal(valueTextOf(page, "reverbSize"), "60%");
    assert.equal(entryOf(page, "reverbModDepth").max, "10",
      "reverb movement depth must keep its 0-10 ms range");
    assert.equal(entryOf(page, "reverbModRate").max, "1000",
      "reverb movement rate must keep its 0-1000 mHz range");
    const movement = fxGroup(page, reverb, "Movement");
    assert.equal(movement.contains(controlRoot(page, "reverbModDepth")), true);
    assert.equal(movement.contains(controlRoot(page, "reverbModRate")), true);
    commitEntry(page, "reverbSize", "75");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.REVERB_SIZE), {
      param: page.Core.PARAM.REVERB_SIZE,
      value: 75,
    }, "size edits must keep the direct 0-100 value");
    commitEntry(page, "reverbDamping", "43");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.REVERB_DAMPING), {
      param: page.Core.PARAM.REVERB_DAMPING,
      value: Math.round((43 * 32767) / 100),
    });
    commitEntry(page, "reverbWet", "37");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.REVERB_WET), {
      param: page.Core.PARAM.REVERB_WET,
      value: Math.round((37 * 32767) / 100),
    });
    commitEntry(page, "reverbModDepth", "6");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.REVERB_MOD_DEPTH_MS), {
      param: page.Core.PARAM.REVERB_MOD_DEPTH_MS,
      value: 6,
    });
    commitEntry(page, "reverbModRate", "300");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.REVERB_MOD_RATE_MILLIHZ), {
      param: page.Core.PARAM.REVERB_MOD_RATE_MILLIHZ,
      value: 300,
    });
    emitState(page, { reverbSize: 80, reverbFeedback: 22600,
      reverbHarmonicSend: 4000 });
    assert.equal(page.document.getElementById("reverbActivity").textContent,
      "80%, 73% fb",
      "reverb status must keep its size and feedback summary");
    emitState(page, { delayMode: 1, delayTimeMs: 240,
      delayHarmonicSend: 4000 });
    assert.equal(page.document.getElementById("delayActivity").textContent,
      "multi, 240 ms",
      "delay status must keep its mode and time summary");
    emitState(page, { delayHarmonicSend: 0, delayTextureSend: 0,
      delayPercussionSend: 0, delayFlags: 0 });
    assert.equal(page.document.getElementById("delayActivity").textContent,
      "idle");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Eight modulation routes form scannable rows with signed amounts", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openFxWorkspace(page);
    assert.equal(page.document.getElementById("modMatrix")
      .closest("#workspace-fx") !== null, true);
    const rows = [...page.document.querySelectorAll("#modMatrix .mod-route")];
    assert.equal(rows.length, 8, "the matrix must expose eight routes");
    for (let route = 0; route < 8; route += 1) {
      const row = rows[route];
      const source = page.document.getElementById(`modSource${route}`);
      const destination = page.document.getElementById(`modDest${route}`);
      const bipolar = page.document.getElementById(`modBipolar${route}`);
      assert.ok(source, `modSource${route} must exist`);
      assert.ok(destination, `modDest${route} must exist`);
      assert.ok(bipolar, `modBipolar${route} must exist`);
      assert.equal(row.contains(source), true,
        `route ${route + 1} must keep its source in one row`);
      assert.equal(row.contains(destination), true,
        `route ${route + 1} must keep its destination in one row`);
      assert.equal(row.contains(bipolar), true,
        `route ${route + 1} must keep its polarity control in one row`);
      assert.equal(source.options.length, 21,
        "each source must offer Off plus all twenty sources");
      assert.equal(destination.options.length, 15,
        "each destination must offer Off plus all fourteen destinations");
      const amount = controlRoot(page, `modAmount${route}`);
      assert.equal(amount.classList.contains("ctl-knob"), true,
        "the route amount must be a knob");
      assert.equal(row.contains(amount), true,
        "the route amount must stay in its row");
      const surface = surfaceOf(page, `modAmount${route}`);
      assert.equal(surface.getAttribute("aria-valuemin"), "-100");
      assert.equal(surface.getAttribute("aria-valuemax"), "100");
      assert.equal(surface.getAttribute("aria-valuenow"), "0");
      assert.equal(valueTextOf(page, `modAmount${route}`), "0%",
        "a zeroed amount must read as an explicit zero");
      assert.ok(amount.querySelector(".ctl-neutral-mark"),
        "the amount knob must mark its zero");
    }
    commitEntry(page, "modAmount0", "-40");
    await sleep(130);
    assert.equal(valueTextOf(page, "modAmount0"), "-40%");
    assert.deepEqual(
      lastParam(page, page.Core.modSlotParam(0, page.Core.PARAM.MOD_SLOT_AMOUNT)), {
        param: page.Core.modSlotParam(0, page.Core.PARAM.MOD_SLOT_AMOUNT),
        value: Math.round((-40 * 32767) / 100),
      }, "negative amounts must keep the signed Q15 conversion");
    commitEntry(page, "modAmount0", "50");
    await sleep(130);
    assert.equal(valueTextOf(page, "modAmount0"), "+50%");
    assert.deepEqual(
      lastParam(page, page.Core.modSlotParam(0, page.Core.PARAM.MOD_SLOT_AMOUNT)), {
        param: page.Core.modSlotParam(0, page.Core.PARAM.MOD_SLOT_AMOUNT),
        value: Math.round((50 * 32767) / 100),
      }, "positive amounts must keep the signed Q15 conversion");
    setValue(page, page.document.getElementById("modSource0"), "1");
    await settleSends();
    assert.deepEqual(
      lastParam(page, page.Core.modSlotParam(0, page.Core.PARAM.MOD_SLOT_SOURCE)), {
        param: page.Core.modSlotParam(0, page.Core.PARAM.MOD_SLOT_SOURCE),
        value: 1,
      });
    setValue(page, page.document.getElementById("modDest0"), "7");
    await settleSends();
    assert.deepEqual(
      lastParam(page, page.Core.modSlotParam(0, page.Core.PARAM.MOD_SLOT_DEST)), {
        param: page.Core.modSlotParam(0, page.Core.PARAM.MOD_SLOT_DEST),
        value: 7,
      });
    const bipolar = page.document.getElementById("modBipolar0");
    bipolar.checked = true;
    bipolar.dispatchEvent(new page.window.Event("change", { bubbles: true }));
    await settleSends();
    assert.deepEqual(
      lastParam(page, page.Core.modSlotParam(0, page.Core.PARAM.MOD_SLOT_BIPOLAR)), {
        param: page.Core.modSlotParam(0, page.Core.PARAM.MOD_SLOT_BIPOLAR),
        value: 1,
      });
    emitState(page, {
      modSlotSource: [1, 4],
      modSlotDestination: [7, 10],
      modSlotAmount: [-13107, 16384],
      modSlotBipolar: [1, 0],
    });
    assert.equal(page.document.getElementById("modSource0").value, "1");
    assert.equal(page.document.getElementById("modDest0").value, "7");
    assert.equal(valueTextOf(page, "modAmount0"), "-40%",
      "STATE must render route amounts through the bipolar knob");
    assert.equal(page.document.getElementById("modBipolar0").checked, true);
    assert.equal(valueTextOf(page, "modAmount1"), "+50%");
    assert.equal(page.document.getElementById("modActivity").textContent,
      "2 routes", "the matrix must count its active routes");
    emitState(page, {});
    assert.equal(page.document.getElementById("modActivity").textContent,
      "idle");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Modulation sources retain every setting inside collapsible groups", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openFxWorkspace(page);
    const groups = [...page.document.querySelectorAll("#modSources details")];
    assert.equal(groups.length, 4,
      "sources must use four collapsible groups");
    assert.deepEqual(groups.map((group) =>
      group.querySelector("summary").textContent.trim()),
      ["LFOs", "Random walks", "Sample & hold", "MIDI CC"]);
    for (const group of groups) {
      assert.equal(group.open, false,
        "source groups must start collapsed");
    }
    for (let index = 0; index < 4; index += 1) {
      const rate = page.document.getElementById(`modLfoRate${index}`);
      const shape = page.document.getElementById(`modLfoShape${index}`);
      const phase = page.document.getElementById(`modLfoPhase${index}`);
      assert.ok(rate, `modLfoRate${index} must exist`);
      assert.ok(shape, `modLfoShape${index} must exist`);
      assert.ok(phase, `modLfoPhase${index} must exist`);
      assert.equal(groups[0].contains(rate), true);
      assert.equal(rate.min, "1");
      assert.equal(rate.max, "40000");
      assert.equal(phase.min, "0");
      assert.equal(phase.max, "359");
      assert.deepEqual([...shape.options].map((option) => option.textContent),
        ["Sine", "Triangle", "Saw up", "Saw down", "Square"]);
    }
    for (let index = 0; index < 2; index += 1) {
      const walkRate = page.document.getElementById(`modWalkRate${index}`);
      const walkSeed = page.document.getElementById(`modWalkSeed${index}`);
      const shSeed = page.document.getElementById(`modShSeed${index}`);
      assert.ok(walkRate && walkSeed && shSeed);
      assert.equal(groups[1].contains(walkRate), true);
      assert.equal(groups[2].contains(shSeed), true);
      assert.equal(walkRate.min, "1");
      assert.equal(walkRate.max, "10000");
      assert.equal(walkSeed.max, "4294967295");
      assert.equal(shSeed.max, "4294967295");
    }
    for (let index = 0; index < 4; index += 1) {
      const number = page.document.getElementById(`modCcNumber${index}`);
      assert.ok(number, `modCcNumber${index} must exist`);
      assert.equal(groups[3].contains(number), true);
      assert.equal(number.min, "0");
      assert.equal(number.max, "127");
    }
    emitState(page, {
      modLfoRate: [220, 73, 110, 157],
      modLfoShape: [3, 1, 2, 4],
      modLfoPhase: [45, 90, 180, 270],
      modWalkRate: [55, 67],
      modWalkSeed: [123456, 789],
      modShSeed: [4242, 99],
      modCcController: [21, 17, 18, 19],
    });
    assert.equal(page.document.getElementById("modLfoRate0").value, "220");
    assert.equal(page.document.getElementById("modLfoShape0").value, "3");
    assert.equal(page.document.getElementById("modLfoPhase0").value, "45");
    assert.equal(page.document.getElementById("modWalkRate0").value, "55");
    assert.equal(page.document.getElementById("modWalkSeed0").value, "123456");
    assert.equal(page.document.getElementById("modShSeed0").value, "4242");
    assert.equal(page.document.getElementById("modCcNumber0").value, "21");
    setValue(page, page.document.getElementById("modLfoRate0"), "240");
    await settleSends();
    assert.deepEqual(
      lastParam(page, page.Core.modLfoParam(0, page.Core.PARAM.MOD_LFO_RATE)), {
        param: page.Core.modLfoParam(0, page.Core.PARAM.MOD_LFO_RATE),
        value: 240,
      });
    setValue(page, page.document.getElementById("modLfoShape0"), "4");
    await settleSends();
    assert.deepEqual(
      lastParam(page, page.Core.modLfoParam(0, page.Core.PARAM.MOD_LFO_SHAPE)), {
        param: page.Core.modLfoParam(0, page.Core.PARAM.MOD_LFO_SHAPE),
        value: 4,
      });
    setValue(page, page.document.getElementById("modLfoPhase0"), "90");
    await settleSends();
    assert.deepEqual(
      lastParam(page, page.Core.modLfoParam(0, page.Core.PARAM.MOD_LFO_PHASE)), {
        param: page.Core.modLfoParam(0, page.Core.PARAM.MOD_LFO_PHASE),
        value: 90,
      });
    setValue(page, page.document.getElementById("modWalkRate0"), "60");
    await settleSends();
    assert.deepEqual(
      lastParam(page, page.Core.modWalkParam(0, page.Core.PARAM.MOD_WALK_RATE)), {
        param: page.Core.modWalkParam(0, page.Core.PARAM.MOD_WALK_RATE),
        value: 60,
      });
    setValue(page, page.document.getElementById("modWalkSeed0"), "999");
    await settleSends();
    assert.deepEqual(
      lastParam(page, page.Core.modWalkParam(0, page.Core.PARAM.MOD_WALK_SEED)), {
        param: page.Core.modWalkParam(0, page.Core.PARAM.MOD_WALK_SEED),
        value: 999,
      });
    setValue(page, page.document.getElementById("modShSeed0"), "777");
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.modShParam(0)), {
      param: page.Core.modShParam(0),
      value: 777,
    });
    setValue(page, page.document.getElementById("modCcNumber0"), "74");
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.modCcParam(0)), {
      param: page.Core.modCcParam(0),
      value: 74,
    });
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Live source values report generated levels as read-only feedback", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openFxWorkspace(page);
    const valueIds = [
      ...[0, 1, 2, 3].map((index) => `modLfoValue${index}`),
      ...[0, 1].map((index) => `modWalkValue${index}`),
      ...[0, 1].map((index) => `modShValue${index}`),
      ...[0, 1, 2, 3].map((index) => `modCcValue${index}`),
    ];
    for (const id of valueIds) {
      const element = page.document.getElementById(id);
      assert.ok(element, `${id} must exist`);
      assert.equal(element.tagName, "OUTPUT",
        `${id} must be read-only feedback, not an editable field`);
      assert.equal(element.driftControl, undefined,
        `${id} must not expose an editing control API`);
    }
    const values = new Array(page.Core.MOD_SOURCE.COUNT).fill(0);
    values[page.Core.MOD_SOURCE.LFO1] = 9830;
    values[page.Core.MOD_SOURCE.WALK1] = -9830;
    values[page.Core.MOD_SOURCE.SH1] = 16384;
    values[page.Core.MOD_SOURCE.CC1] = 3277;
    emitState(page, { modSourceValue: values });
    assert.equal(page.document.getElementById("modLfoValue0").textContent,
      "30%");
    assert.equal(page.document.getElementById("modWalkValue0").textContent,
      "-30%");
    assert.equal(page.document.getElementById("modShValue0").textContent,
      "50%");
    assert.equal(page.document.getElementById("modCcValue0").textContent,
      "10%");
    const liveValue = page.document.getElementById("modLfoValue0");
    liveValue.click();
    assert.equal(page.document.activeElement !== liveValue, true,
      "clicking a live value must never open an editing session");
    assert.equal(liveValue.querySelector("input"), null,
      "a live value must not contain an editable field");
    assert.equal(liveValue.textContent, "30%",
      "clicking a live value must not change the reported level");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("STATE updates respect focused, dragging and exact-entry FX sessions", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {});
    openFxWorkspace(page);
    valueButtonOf(page, "delayTime").click();
    const entry = entryOf(page, "delayTime");
    entry.value = "222";
    emitState(page, { delayTimeMs: 90 });
    assert.equal(entry.hidden, false,
      "an open exact-entry session must survive a STATE update");
    entry.dispatchEvent(keyEvent(page, "Enter"));
    assert.equal(valueTextOf(page, "delayTime"), "222 ms");
    await sleep(130);
    assert.deepEqual(lastParam(page, page.Core.PARAM.DELAY_TIME_MS), {
      param: page.Core.PARAM.DELAY_TIME_MS,
      value: 222,
    });
    const sizeSurface = surfaceOf(page, "reverbSize");
    sizeSurface.focus();
    emitState(page, { reverbSize: 90 });
    assert.equal(valueTextOf(page, "reverbSize"), "60%",
      "a focused knob must not be overwritten by STATE");
    sizeSurface.blur();
    emitState(page, { reverbSize: 90 });
    assert.equal(valueTextOf(page, "reverbSize"), "90%",
      "after focus leaves, STATE must render");
    const rate = page.document.getElementById("modLfoRate0");
    rate.focus();
    emitState(page, { modLfoRate: [300, 73, 110, 157] });
    assert.equal(rate.value, "50",
      "a focused source input must keep the user's value");
    rate.blur();
    emitState(page, { modLfoRate: [300, 73, 110, 157] });
    assert.equal(rate.value, "300",
      "after focus leaves, STATE must update the source input");
    const amount = surfaceOf(page, "modAmount3");
    amount.dispatchEvent(pointerEvent(page, "pointerdown",
      { clientY: 300, pointerId: 51 }));
    amount.dispatchEvent(pointerEvent(page, "pointermove",
      { clientY: 270, pointerId: 51 }));
    assert.equal(valueTextOf(page, "modAmount3"), "+10%");
    emitState(page, { modSlotAmount: [0, 0, 0, 32767, 0, 0, 0, 0] });
    assert.equal(valueTextOf(page, "modAmount3"), "+10%",
      "a dragging amount knob must not be overwritten by STATE");
    amount.dispatchEvent(pointerEvent(page, "pointerup",
      { clientY: 270, pointerId: 51 }));
    emitState(page, { modSlotAmount: [0, 0, 0, 32767, 0, 0, 0, 0] });
    assert.equal(valueTextOf(page, "modAmount3"), "+100%",
      "after the drag ends, STATE must render the route amount");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

function openScenesWorkspace(page) {
  page.document.querySelector('[data-workspace="scenes"]').click();
  const scenes = page.document.getElementById("workspace-scenes");
  assert.equal(scenes.hidden, false, "the Scenes workspace must be reachable");
  return scenes;
}

function visibleFactoryOptions(page) {
  return [...page.document.getElementById("factoryScene").querySelectorAll("option")]
    .filter((option) => !option.hidden);
}

test("Scenes separates Factory browser, User slots, Volatile, Archive and Startup areas", async () => {
  const page = await loadPage();
  try {
    const scenes = openScenesWorkspace(page);
    const groups = [...page.document.getElementById("factoryScene")
      .querySelectorAll("optgroup")];
    assert.equal(groups.map((group) => group.label).join("|"),
      page.Core.FACTORY_SCENE_GROUPS.map((group) => group.label).join("|"),
      "factory scenes must be grouped as the catalog defines");
    const options = [...page.document.getElementById("factoryScene")
      .querySelectorAll("option")];
    assert.equal(options.length, page.Core.FACTORY_SCENES.length,
      "the factory browser must list every factory scene");
    for (const option of options) {
      assert.equal(option.textContent, page.Core.FACTORY_SCENES[Number(option.value)],
        "factory option values must remain the stable catalog indices");
    }
    for (const group of groups) {
      const spec = page.Core.FACTORY_SCENE_GROUPS
        .find((entry) => entry.label === group.label);
      assert.equal([...group.querySelectorAll("option")]
        .map((option) => Number(option.value)).join(","),
        Array.from({ length: spec.last - spec.first + 1 },
          (_, index) => spec.first + index).join(","),
        `group ${spec.label} must hold its own catalog range`);
    }
    const areas = {
      factory: page.document.getElementById("factoryLoad").closest(".control"),
      slots: page.document.getElementById("sceneSlotSave").closest(".control"),
      volatile: page.document.getElementById("sceneSave").closest(".control"),
      archive: page.document.getElementById("sceneDownload").closest(".control"),
      startup: page.document.getElementById("autostart").closest(".control"),
    };
    assert.equal(new Set(Object.values(areas)).size, 5,
      "factory, user slots, volatile, archive and startup must be distinct areas");
    for (const [name, area] of Object.entries(areas)) {
      assert.ok(area, `${name} area must exist`);
      assert.equal(scenes.contains(area), true,
        `${name} area must live in the Scenes workspace`);
    }
    assert.equal(areas.archive.contains(
      page.document.getElementById("sceneImport")), true,
      "Import JSON must be grouped with Download JSON in the Archive area");
    assert.equal(areas.archive.contains(
      page.document.getElementById("archiveStatus")), true,
      "Archive must own its operation status");
    assert.equal(areas.slots.contains(
      page.document.getElementById("slotGrid")), true,
      "the User slots area must hold the eight-slot occupancy overview");
    assert.equal(
      page.document.querySelectorAll("#slotGrid .slot-cell").length,
      page.Core.SCENE_SLOT_COUNT,
      "eight slot cells must render for the user slots");
    assert.equal(areas.factory.contains(
      page.document.getElementById("factorySearch")), true,
      "the Factory browser must offer search beside the catalog");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Factory search filters the catalog by name without changing stable IDs", async () => {
  const page = await loadPage();
  try {
    openScenesWorkspace(page);
    const search = page.document.getElementById("factorySearch");
    assert.ok(search, "the factory browser must offer a search field");
    assert.equal(search.disabled, false,
      "search filters the local catalog and stays available");
    const count = page.document.getElementById("factorySearchOut");
    assert.match(count.textContent, /114 scenes/,
      "the unfiltered catalog must show all 114 scenes");
    setValue(page, search, "dub", "input");
    const visible = visibleFactoryOptions(page);
    assert.ok(visible.length > 0 && visible.length < page.Core.FACTORY_SCENES.length,
      "a matching query must narrow the catalog");
    const expected = page.Core.FACTORY_SCENES
      .map((name, index) => ({ name, index }))
      .filter(({ name }) => /dub/i.test(name));
    assert.equal(visible.map((option) => Number(option.value)).join(","),
      expected.map(({ index }) => index).join(","),
      "search results must keep their stable factory IDs");
    assert.match(count.textContent,
      new RegExp(`${expected.length} of 114 scenes`),
      "the search must report how many scenes match");
    for (const option of visible) {
      assert.match(option.textContent, /dub/i);
    }
    setValue(page, search, "", "input");
    assert.equal(visibleFactoryOptions(page).length,
      page.Core.FACTORY_SCENES.length,
      "clearing the search must restore the whole catalog");
    setValue(page, search, "zzz-no-such-scene", "input");
    assert.equal(visibleFactoryOptions(page).length, 0,
      "an unmatched query must show no scenes");
    setValue(page, search, "", "input");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Factory load is explicit and confirms the selected scene at the transport boundary", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    openScenesWorkspace(page);
    const load = page.document.getElementById("factoryLoad");
    const status = page.document.getElementById("factoryStatus");
    const search = page.document.getElementById("factorySearch");
    assert.equal(load.disabled, false);
    setValue(page, page.document.getElementById("factoryScene"), "9");
    const framesBefore = page.bluetooth.frames.length;
    assert.equal(page.bluetooth.frames.length, framesBefore,
      "selecting a factory scene alone must not recall anything");
    load.click();
    await flushPageTasks();
    assert.equal(lastFrameOf(page, page.Core.OP.SCENE_FACTORY_LOAD).payload[0], 9,
      "the explicit load must send the selected stable factory ID");
    assert.equal(status.textContent, `${page.Core.FACTORY_SCENES[9]} loaded`,
      "the status must confirm the completed load");
    assert.equal(/current scene/i.test(status.textContent), false,
      "a confirmed operation is not an authoritative scene identity");
    setValue(page, search, "orbital", "input");
    const visible = visibleFactoryOptions(page);
    assert.equal(visible.length, 1,
      "the search must narrow to the matching scene");
    const orbital = page.Core.FACTORY_SCENES.indexOf("Kingston Orbital");
    assert.equal(Number(visible[0].value), orbital);
    page.document.getElementById("factoryScene").value = visible[0].value;
    load.click();
    await flushPageTasks();
    assert.equal(lastFrameOf(page, page.Core.OP.SCENE_FACTORY_LOAD).payload[0],
      orbital,
      "selecting a search result must load the intended scene");
    assert.equal(status.textContent, "Kingston Orbital loaded");
    page.bluetooth.ackResults[page.Core.OP.SCENE_FACTORY_LOAD] = 3;
    load.click();
    await flushPageTasks();
    assert.equal(status.textContent,
      "Factory load failed: DRIFT scene storage is busy",
      "a rejected load must surface an actionable failure");
    assert.equal(/current scene/i.test(status.textContent), false);
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("User slots show occupied state from the slot mask and save and load deliberately", async () => {
  const page = await loadPage();
  try {
    page.bluetooth.slotMask = 0x00a5;
    await connect(page);
    await flushPageTasks();
    openScenesWorkspace(page);
    const status = page.document.getElementById("slotStatus");
    const cells = [...page.document.querySelectorAll("#slotGrid .slot-cell")];
    assert.equal(cells.length, page.Core.SCENE_SLOT_COUNT);
    for (let slot = 0; slot < page.Core.SCENE_SLOT_COUNT; slot += 1) {
      const occupied = (0x00a5 & (1 << slot)) !== 0;
      assert.equal(cells[slot].dataset.occupied, String(occupied),
        `slot ${slot + 1} occupancy must come from the device slot mask`);
      assert.equal(cells[slot].textContent.includes(occupied ? "saved" : "empty"),
        true, `slot ${slot + 1} must state its occupancy in words`);
    }
    const select = page.document.getElementById("sceneSlot");
    assert.equal(select.options[0].textContent, "1 *",
      "the slot picker must keep its occupied marker");
    setValue(page, select, "3");
    page.document.getElementById("sceneSlotSave").click();
    await flushPageTasks();
    assert.equal(lastFrameOf(page, page.Core.OP.SCENE_SLOT_SAVE).payload[0], 3,
      "Save slot must target the selected slot");
    assert.equal(status.textContent, "Slot 4 saved",
      "a successful save must keep its confirmed message");
    page.bluetooth.ackResults[page.Core.OP.SCENE_SLOT_SAVE] = 1;
    page.bluetooth.ackDetails[page.Core.OP.SCENE_SLOT_SAVE] = 2;
    page.document.getElementById("sceneSlotSave").click();
    await flushPageTasks();
    assert.equal(status.textContent, "Slot save failed: scene storage failed",
      "a rejected save must keep its actionable failure");
    delete page.bluetooth.ackResults[page.Core.OP.SCENE_SLOT_SAVE];
    delete page.bluetooth.ackDetails[page.Core.OP.SCENE_SLOT_SAVE];
    setValue(page, select, "6");
    page.document.getElementById("sceneSlotLoad").click();
    await flushPageTasks();
    assert.equal(lastFrameOf(page, page.Core.OP.SCENE_SLOT_LOAD).payload[0], 6,
      "Load slot must target the selected slot");
    assert.equal(status.textContent, "Slot 7 loaded");
    page.bluetooth.ackResults[page.Core.OP.SCENE_SLOT_LOAD] = 1;
    page.bluetooth.ackDetails[page.Core.OP.SCENE_SLOT_LOAD] = 1;
    page.document.getElementById("sceneSlotLoad").click();
    await flushPageTasks();
    assert.equal(status.textContent,
      "Slot load failed: no scene is saved in this slot",
      "a rejected load must keep its actionable failure");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Copy to slot names the selected factory scene and destination before copying", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    openScenesWorkspace(page);
    const plan = page.document.getElementById("factoryCopyPlan");
    const status = page.document.getElementById("factoryStatus");
    assert.ok(plan, "the copy operation must show its plan before running");
    setValue(page, page.document.getElementById("factoryScene"), "2");
    assert.match(plan.textContent, /Rust Mechanics/,
      "the plan must name the selected factory scene");
    assert.match(plan.textContent, /user slot 1/,
      "the plan must name the destination user slot");
    setValue(page, page.document.getElementById("sceneSlot"), "5");
    assert.match(plan.textContent, /Rust Mechanics/);
    assert.match(plan.textContent, /user slot 6/,
      "the plan must follow the destination selection");
    const framesBefore = page.bluetooth.frames.length;
    assert.equal(page.bluetooth.frames.length, framesBefore,
      "updating the copy plan must not send anything");
    page.document.getElementById("factoryCopy").click();
    await flushPageTasks();
    const copy = lastFrameOf(page, page.Core.OP.SCENE_FACTORY_COPY);
    assert.equal(copy.payload[0], 2,
      "the copy must send the selected factory scene");
    assert.equal(copy.payload[1], 5,
      "the copy must send the explicit destination slot");
    assert.equal(status.textContent, "Rust Mechanics copied to slot 6",
      "the status must confirm scene and destination");
    page.bluetooth.ackResults[page.Core.OP.SCENE_FACTORY_COPY] = 1;
    page.bluetooth.ackDetails[page.Core.OP.SCENE_FACTORY_COPY] = 7;
    page.document.getElementById("factoryCopy").click();
    await flushPageTasks();
    assert.equal(status.textContent, "Factory copy failed: invalid scene slot",
      "a rejected copy must surface its failure");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Volatile scene actions stay separate and report save and recall results", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    openScenesWorkspace(page);
    const status = page.document.getElementById("sceneStatus");
    const save = page.document.getElementById("sceneSave");
    const recall = page.document.getElementById("sceneRecall");
    assert.notEqual(save.closest(".control"),
      page.document.getElementById("sceneSlotSave").closest(".control"),
      "volatile actions must be separated from persistent user slots");
    assert.notEqual(save.closest(".control"),
      page.document.getElementById("factoryLoad").closest(".control"),
      "volatile actions must be separated from read-only factory content");
    save.click();
    await flushPageTasks();
    assert.ok(framesOf(page, page.Core.OP.SCENE_SAVE).length > 0,
      "the volatile save must reach the transport");
    assert.equal(status.textContent, "Scene save requested");
    page.bluetooth.ackResults[page.Core.OP.SCENE_SAVE] = 1;
    save.click();
    await flushPageTasks();
    assert.equal(status.textContent, "Scene save rejected",
      "a rejected volatile save must be reported");
    delete page.bluetooth.ackResults[page.Core.OP.SCENE_SAVE];
    recall.click();
    await flushPageTasks();
    assert.ok(framesOf(page, page.Core.OP.SCENE_RECALL).length > 0,
      "the volatile recall must reach the transport");
    assert.equal(status.textContent, "Scene recall requested");
    page.bluetooth.ackResults[page.Core.OP.SCENE_RECALL] = 1;
    recall.click();
    await flushPageTasks();
    assert.equal(status.textContent, "No saved scene or recall rejected",
      "a rejected volatile recall must be reported");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Archive keeps transfer messaging and Startup keeps the power-on parameter", async () => {
  const page = await loadPage();
  try {
    openScenesWorkspace(page);
    const archiveStatus = page.document.getElementById("archiveStatus");
    assert.ok(archiveStatus, "Archive must own a status output");
    assert.equal(page.document.getElementById("sceneDownload").disabled, true,
      "archive entry points start disabled like every device control");
    await connect(page);
    assert.equal(page.document.getElementById("sceneDownload").disabled, false);
    page.bluetooth.emit(page.Core.encodeFrame(page.Core.OP.ACK, 200,
      Uint8Array.of(page.Core.OP.SCENE_ABORT, 0)));
    assert.equal(archiveStatus.textContent, "Scene transfer cancelled",
      "an interrupted transfer must stay reported beside the archive actions");
    page.bluetooth.emit(page.Core.encodeFrame(page.Core.OP.ACK, 201,
      Uint8Array.of(page.Core.OP.SCENE_COMMIT, 1, 4, 0)));
    assert.match(archiveStatus.textContent, /Scene import rejected: scene checksum does not match/,
      "a rejected commit must surface its integrity failure beside the archive actions");
    const autostart = page.document.getElementById("autostart");
    const startup = autostart.closest(".control");
    assert.notEqual(startup,
      page.document.getElementById("sceneDownload").closest(".control"),
      "Startup settings must be their own area");
    emitState(page, {
      flags: page.Core.FLAGS.BLE_CONNECTED | page.Core.FLAGS.AUTOSTART,
    });
    assert.equal(autostart.checked, true,
      "the startup toggle must render the persistent device parameter");
    assert.match(page.document.getElementById("startupStatus").textContent,
      /Resumes playing on power-on/,
      "the startup summary must reflect the reported device state");
    emitState(page, { flags: page.Core.FLAGS.BLE_CONNECTED });
    assert.equal(autostart.checked, false);
    assert.match(page.document.getElementById("startupStatus").textContent,
      /Restores without playing/);
    autostart.checked = true;
    autostart.dispatchEvent(new page.window.Event("change", { bubbles: true }));
    await flushPageTasks();
    assert.deepEqual(lastParam(page, page.Core.PARAM.AUTOSTART), {
      param: page.Core.PARAM.AUTOSTART,
      value: 1,
    }, "toggling startup must keep the existing parameter semantics");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

function openDiagnostics(page) {
  page.document.querySelector('[data-workspace="diagnostics"]').click();
  const diagnostics = page.document.getElementById("workspace-diagnostics");
  assert.equal(diagnostics.hidden, false,
    "the Diagnostics workspace must be reachable");
  return diagnostics;
}

function summaryRow(page, key) {
  const row = page.document.querySelector(
    `#diagSummary .diag-row[data-key="${key}"]`);
  assert.ok(row, `the diagnostics summary must expose its ${key} row`);
  return row;
}

function rowValue(row) {
  return row.querySelector("span:last-child").textContent;
}

function rowCue(row) {
  const cue = row.querySelector(".diag-cue");
  return cue ? cue.textContent : null;
}

test("Diagnostics opens with health, timing, fault, audio and memory summaries", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {
      flags: page.Core.FLAGS.PLAYING | page.Core.FLAGS.BLE_CONNECTED,
      cpuPermille: 37, renderAvg: 107, renderMax: 240,
      heapFree: 200000, heapLargest: 110000,
      masterPeak: 21000, masterSaturated: 0,
    });
    assert.equal(page.document.getElementById("workspace-diagnostics").hidden,
      true, "Diagnostics must not reserve space in the default layout");
    openDiagnostics(page);
    const summary = page.document.getElementById("diagSummary");
    assert.equal(summary.closest("#workspace-diagnostics") !== null, true);
    assert.ok(summary.compareDocumentPosition(
      page.document.getElementById("diagAdvanced")) &
      page.window.Node.DOCUMENT_POSITION_FOLLOWING,
      "the summary must open the workspace before the advanced detail");
    let health = summaryRow(page, "health");
    assert.equal(rowValue(health), "Healthy");
    assert.equal(health.dataset.state, "ok");
    assert.equal(rowCue(health), "\u2713",
      "the healthy state must carry a non-colour cue");
    const timing = summaryRow(page, "timing");
    assert.equal(rowValue(timing), "3.7% · avg 107 us · max 240 us");
    let faults = summaryRow(page, "faults");
    assert.equal(rowValue(faults), "0");
    assert.equal(faults.dataset.state, "ok");
    assert.equal(rowCue(faults), "\u2713",
      "zero faults must be distinguishable without colour");
    const audio = summaryRow(page, "audio");
    assert.equal(rowValue(audio), "Playing · peak 21000");
    assert.equal(audio.dataset.state, "ok");
    const memory = summaryRow(page, "memory");
    assert.equal(rowValue(memory), "Heap 195.3 kB free · largest 107.4 kB");

    emitState(page, {
      flags: page.Core.FLAGS.PLAYING | page.Core.FLAGS.BLE_CONNECTED,
      underruns: 2, queueOverflows: 1, deadline: 3, dropped: 0,
      controlDropped: 2, controlOverflows: 1,
      masterPeak: 21000, masterSaturated: 33,
    });
    health = summaryRow(page, "health");
    assert.equal(rowValue(health), "Faults detected");
    assert.equal(health.dataset.state, "fault");
    assert.equal(rowCue(health), "\u2715",
      "the fault state must carry a non-colour cue distinct from ok");
    faults = summaryRow(page, "faults");
    assert.equal(rowValue(faults), "9 faults");
    assert.equal(faults.dataset.state, "fault");
    assert.equal(rowCue(faults), "\u2715");
    const saturatedAudio = summaryRow(page, "audio");
    assert.match(rowValue(saturatedAudio), /33 saturated/);
    assert.equal(saturatedAudio.dataset.state, "warn");
    assert.equal(rowCue(saturatedAudio), "\u25B2",
      "the warning state must carry its own non-colour cue");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Advanced diagnostics keeps every complete value group under a disclosure", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {
      bpm: 137, cpuPermille: 37, heapFree: 200000,
      masterPeak: 21000, underruns: 2,
    });
    openDiagnostics(page);
    const details = page.document.getElementById("diagAdvanced");
    assert.equal(details.tagName, "DETAILS",
      "the deep state detail must be an advanced disclosure");
    assert.equal(details.open, false,
      "the complete detail must start collapsed");
    assert.equal(details.querySelector("summary").textContent.trim(),
      "Advanced diagnostics");
    assert.equal(page.document.getElementById("diag")
      .closest("#diagAdvanced") !== null, true,
      "the complete values must live under the advanced disclosure");
    details.open = true;
    const titles = [...details.querySelectorAll(".diag-group h3")]
      .map((heading) => heading.textContent.trim());
    assert.deepEqual(titles, [
      "Harmonic", "Transport", "Sequencer", "Texture", "Percussion",
      "Delay", "Reverb", "Master", "Audio clock", "Memory and tasks",
      "Fault counters",
    ], "every complete diagnostic group must remain available");
    const rowsByLabel = new Map([...details.querySelectorAll(".diag-row")]
      .map((row) => [row.querySelector("span").textContent, row]));
    assert.equal(rowValue(rowsByLabel.get("Tempo")), "137 BPM");
    assert.equal(rowValue(rowsByLabel.get("CPU")), "3.7%");
    assert.equal(rowValue(rowsByLabel.get("Heap free")), "195.3 kB");
    assert.equal(rowValue(rowsByLabel.get("Peak")), "21000");
    const underruns = rowsByLabel.get("Underruns");
    assert.equal(rowValue(underruns), "2");
    assert.equal(underruns.dataset.state, "fault");
    assert.equal(rowCue(underruns), "\u2715",
      "a nonzero fault counter must carry a non-colour fault cue");
    emitState(page, { underruns: 0, queueOverflows: 0, deadline: 0,
      dropped: 0, controlDropped: 0, controlOverflows: 0 });
    const cleared = [...details.querySelectorAll(".diag-row")]
      .find((row) => row.querySelector("span").textContent === "Underruns");
    assert.equal(rowValue(cleared), "0");
    assert.equal(cleared.dataset.state, undefined,
      "a zeroed fault counter must not show a fault state");
    assert.equal(rowCue(cleared), null);
    assert.equal([...details.querySelectorAll(".diag-row")]
      .some((row) => row.dataset.state === "fault"), false,
      "a fault-free STATE must leave no fault rows in the detail");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Diagnostic Tone, Refresh State and the severity-aware log live in Diagnostics", async () => {
  const page = await loadPage();
  try {
    for (const id of ["tone", "requestState", "log", "diag"]) {
      const element = page.document.getElementById(id);
      assert.equal(element.closest("#workspace-diagnostics") !== null, true,
        `${id} must live in Diagnostics`);
      assert.equal(element.closest("#workspace-perform"), null,
        `${id} must not take space in Perform`);
    }
    const log = page.document.getElementById("log");
    assert.equal(log.getAttribute("aria-live"), "polite",
      "the log must keep its accessible live-status behaviour");
    assert.equal(log.getAttribute("role"), "log");
    await connect(page);
    emitState(page, {});
    const tone = page.document.getElementById("tone");
    assert.equal(tone.checked, false);
    tone.checked = true;
    tone.dispatchEvent(new page.window.Event("change", { bubbles: true }));
    assert.deepEqual(lastParam(page, page.Core.PARAM.TONE_ENABLE), {
      param: page.Core.PARAM.TONE_ENABLE,
      value: 1,
    }, "enabling the tone must send the existing maintenance parameter");
    emitState(page, {
      flags: page.Core.FLAGS.BLE_CONNECTED | page.Core.FLAGS.TONE,
    });
    assert.equal(tone.checked, true,
      "STATE must remain authoritative for the tone toggle");
    tone.checked = false;
    tone.dispatchEvent(new page.window.Event("change", { bubbles: true }));
    await settleSends();
    assert.deepEqual(lastParam(page, page.Core.PARAM.TONE_ENABLE), {
      param: page.Core.PARAM.TONE_ENABLE,
      value: 0,
    });
    const stateRequestsBefore = framesOf(page, page.Core.OP.GET_STATE).length;
    page.document.getElementById("requestState").click();
    await settleSends();
    assert.equal(framesOf(page, page.Core.OP.GET_STATE).length,
      stateRequestsBefore + 1,
      "Refresh state must send the existing GET_STATE operation");
    openDiagnostics(page);
    const lines = () => [...log.children];
    assert.ok(lines().some((line) =>
      line.textContent.includes("\u2713") &&
      line.textContent.includes("Connected over Bluetooth")),
      "a successful action must log a readable success severity");
    page.bluetooth.ackResults[page.Core.OP.SCENE_FACTORY_LOAD] = 3;
    page.document.getElementById("factoryLoad").click();
    await flushPageTasks();
    const failure = lines().at(-1);
    assert.ok(failure.textContent.includes("\u2715") &&
      failure.textContent.includes("Factory scene load failed"),
      "a failed action must log a readable failure severity");
    for (let index = 0; index < 90; index += 1) {
      page.document.getElementById("factoryLoad").click();
      await flushPageTasks();
    }
    assert.equal(log.childElementCount, 80,
      "the log must retain its bounded history");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("Viewing or leaving Diagnostics never stops transport or issues maintenance commands", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, {
      flags: page.Core.FLAGS.PLAYING | page.Core.FLAGS.BLE_CONNECTED,
    });
    page.document.getElementById("play").click();
    assert.equal(lastFrameOf(page, page.Core.OP.SET_TRANSPORT).payload[0], 1);
    const framesBefore = page.bluetooth.frames.length;
    const transportFramesBefore =
      framesOf(page, page.Core.OP.SET_TRANSPORT).length;
    const stateRequestsBefore = framesOf(page, page.Core.OP.GET_STATE).length;
    openDiagnostics(page);
    assert.equal(page.document.getElementById("play")
      .classList.contains("active"), true,
      "viewing Diagnostics must not stop playback");
    page.document.querySelector('[data-workspace="perform"]').click();
    openDiagnostics(page);
    page.document.querySelector('[data-workspace="scenes"]').click();
    assert.equal(page.bluetooth.frames.length, framesBefore,
      "navigating around Diagnostics must not send any command");
    assert.equal(framesOf(page, page.Core.OP.SET_TRANSPORT).length,
      transportFramesBefore,
      "leaving Diagnostics must not touch the transport");
    assert.equal(framesOf(page, page.Core.OP.GET_STATE).length,
      stateRequestsBefore,
      "viewing Diagnostics must not issue maintenance refresh commands");
    assert.equal(page.document.getElementById("tone").checked, false,
      "navigation must not toggle maintenance controls");
    assert.equal(page.document.getElementById("play")
      .classList.contains("active"), true);
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("protocol mismatch shows a banner naming both versions without disabling the surface", async () => {
  const ranges = [
    [23 - 2, 23 - 1],
    [23 + 1, 23 + 2],
  ];
  for (const range of ranges) {
    const page = await loadPage({ protocolRange: range });
    try {
      await connect(page);
      const banner = page.document.getElementById("protocolBanner");
      const bannerText = page.document.getElementById("protocolBannerText");
      assert.equal(banner.hidden, false,
        "a range that excludes the application protocol must warn");
      assert.equal(banner.closest("#workspace-root"), null,
        "the warning must live in the shared shell, not in a workspace");
      assert.equal(banner.getAttribute("role"), "status");
      assert.match(bannerText.textContent,
        new RegExp(`application protocol version ${page.Core.VERSION}`),
        "the warning must name the compiled application protocol version");
      assert.ok(bannerText.textContent.includes(
        `${range[0]}\u2013${range[1]}`),
      "the warning must name the instrument protocol range");
      assert.equal(page.document.getElementById("play").disabled, false,
        "a mismatch must not disable the surface");
      assert.equal(page.bluetooth.gatt.connected, true,
        "a mismatch must not disconnect the instrument");

      page.document.querySelector('[data-workspace="diagnostics"]').click();
      assert.equal(banner.hidden, false,
        "the warning must remain visible in every workspace");
      page.document.querySelector('[data-workspace="perform"]').click();

      const framesBefore = page.bluetooth.frames.length;
      page.document.getElementById("play").click();
      await settleSends();
      const sent = page.bluetooth.frames.slice(framesBefore);
      assert.ok(sent.some((frame) =>
        frame.opcode === page.Core.OP.SET_TRANSPORT &&
        frame.payload[0] === 1),
      "the surface must still send ordinary commands after a mismatch");
      assert.equal(sent.some((frame) =>
        frame.opcode === page.Core.OP.SET_TRANSPORT &&
        frame.payload[0] === 0), false,
      "a mismatch must never send Stop");
      assert.equal(sent.some((frame) =>
        frame.opcode === page.Core.OP.SET_PARAM), false,
      "a mismatch must never send a configuration frame");
      assert.deepEqual(readConsoleErrors(page), []);
    } finally {
      await page.close();
    }
  }
});

test("a matching hello shows no protocol banner", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    const banner = page.document.getElementById("protocolBanner");
    assert.equal(banner.hidden, true,
      "a compatible instrument range must not warn");
    assert.equal(page.document.getElementById("protocolBannerText")
      .textContent, "");
  } finally {
    await page.close();
  }
});

test("undecodable frames are recorded in Diagnostics and the surface stays usable", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    openDiagnostics(page);
    const log = page.document.getElementById("log");
    const before = log.childElementCount;
    page.bluetooth.emit(Uint8Array.from(
      Array.from({ length: 64 }, () => 0x00)));
    await flushPageTasks();
    assert.equal(log.childElementCount, before + 1,
      "one burst of garbage must add at most one diagnostics line");
    const line = log.lastElementChild;
    assert.match(line.textContent, /Dropped .*byte.*DRIFT frame/,
      "the diagnostics log must explain the decode failure");
    assert.equal(line.dataset.kind, "bad");

    emitState(page, {
      cpuPermille: 37, renderAvg: 107, renderMax: 240,
    });
    assert.equal(rowValue(summaryRow(page, "timing")),
      "3.7% · avg 107 us · max 240 us",
      "STATE updates must keep arriving after an undecodable frame");
    assert.equal(page.document.getElementById("play").disabled, false,
      "the surface must remain usable after an undecodable frame");

    for (let index = 0; index < 120; index += 1) {
      page.bluetooth.emit(Uint8Array.of(0x00));
    }
    await flushPageTasks();
    assert.ok(log.childElementCount <= 80,
      "a long burst of garbage must stay inside the bounded log");
  } finally {
    await page.close();
  }
});

test("About shows every version row and is reachable from Perform and Diagnostics", async () => {
  const page = await loadPage();
  try {
    const trigger = page.document.getElementById("aboutOpen");
    const dialog = page.document.getElementById("aboutDialog");
    const panel = page.document.getElementById("aboutPanel");
    assert.ok(trigger, "the About trigger must exist in the shared shell");
    assert.equal(trigger.closest("#workspace-root"), null,
      "About must be reachable outside every workspace");
    assert.equal(dialog.hidden, true, "About must start hidden");
    assert.equal(panel.getAttribute("role"), "dialog");
    assert.equal(panel.getAttribute("aria-modal"), "true");
    assert.equal(panel.getAttribute("aria-labelledby"), "aboutTitle");
    assert.equal(page.document.getElementById("aboutFirmwareVersion")
      .textContent, "not connected");
    assert.equal(page.document.getElementById("aboutProtocolRange")
      .textContent, "not connected");

    trigger.click();
    assert.equal(dialog.hidden, false,
      "About must open from the Perform workspace");
    assert.equal(page.document.getElementById("aboutAppVersion")
      .textContent, APP_VERSION,
    "About must show the explicit application version");
    assert.equal(page.document.getElementById("aboutAppProtocol")
      .textContent, String(page.Core.VERSION),
    "About must show the compiled application protocol version");
    assert.equal(page.document.getElementById("aboutSceneSchema")
      .textContent,
    `${page.Core.SCENE_SCHEMA_MAJOR}.${page.Core.SCENE_SCHEMA_MINOR}`,
    "About must use the Scene schema constant exposed by the core");
    assert.equal(page.document.getElementById("aboutPanel")
      .textContent.includes("Apache-2.0"), true,
    "About must name the Apache-2.0 licence identity");
    assert.match(page.document.getElementById("aboutPanel").textContent,
      /LICENSE/);
    assert.match(page.document.getElementById("aboutPanel").textContent,
      /NOTICE/);
    assert.match(page.document.getElementById("aboutPanel").textContent,
      /No warranty/i);
    assert.match(page.document.getElementById("aboutPanel").textContent,
      /Hearing safety/i);
    assert.match(page.document.getElementById("aboutPanel").textContent,
      /Apache License\s+Version 2\.0/,
    "About must show the full Apache-2.0 licence text");
    assert.match(page.document.getElementById("aboutPanel").textContent,
      /Copyright \(c\) 2026 psyriccio/,
    "About must show the project copyright");
    for (const component of [
      "ESP-IDF", "NimBLE", "FreeRTOS", "Tauri", "btleplug", "esbuild",
      "happy-dom",
    ]) {
      assert.ok(page.document.getElementById("aboutNoticeText")
        .textContent.includes(component),
      `About notices must name ${component}`);
    }
    assert.match(page.document.getElementById("aboutNoticeText").textContent,
      /THIRD_PARTY_NOTICES\.md/,
    "About notices must point at the generated inventory");
    assert.ok(page.document.getElementById("aboutLicenseText")
      .textContent.length > 10000,
    "About must embed the complete licence text, not only a reference");
    const legalCss = pageCss().match(
      /\.about-legal-text\s*\{[^}]*\}/);
    assert.ok(legalCss, "About legal text needs a stylesheet rule");
    assert.match(legalCss[0], /max-height:\s*\d+px/,
      "the legal text must be bounded");
    assert.match(legalCss[0], /overflow:\s*auto/,
      "the legal text must scroll inside the dialog");
    page.document.getElementById("aboutClose").click();
    assert.equal(dialog.hidden, true);

    await connect(page);
    trigger.click();
    assert.equal(page.document.getElementById("aboutFirmwareVersion")
      .textContent, "1.0.0",
    "About must show major.minor.patch from the hello reply");
    assert.equal(page.document.getElementById("aboutProtocolRange")
      .textContent,
    `${page.Core.VERSION}\u2013${page.Core.VERSION}`,
    "About must show the instrument protocol range from the hello reply");
    page.document.getElementById("aboutClose").click();

    openDiagnostics(page);
    trigger.click();
    assert.equal(dialog.hidden, false,
      "About must open from the Diagnostics workspace");
    page.document.getElementById("aboutClose").click();
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("About closes with Escape, restores focus and stays out of the tab order while hidden", async () => {
  const page = await loadPage();
  try {
    const trigger = page.document.getElementById("aboutOpen");
    const dialog = page.document.getElementById("aboutDialog");
    const panel = page.document.getElementById("aboutPanel");
    const close = page.document.getElementById("aboutClose");
    assert.equal(panel.hasAttribute("inert"), true,
      "the hidden dialog must be inert");
    assert.equal(trigger.getAttribute("aria-expanded"), "false");

    trigger.click();
    assert.equal(panel.hasAttribute("inert"), false,
      "the open dialog must be interactive");
    assert.equal(trigger.getAttribute("aria-expanded"), "true");
    assert.equal(page.document.activeElement, close,
      "opening About must move focus into the dialog");

    panel.dispatchEvent(new page.window.KeyboardEvent("keydown", {
      key: "Escape",
      bubbles: true,
      cancelable: true,
    }));
    assert.equal(dialog.hidden, true, "Escape must close About");
    assert.equal(panel.hasAttribute("inert"), true,
      "the closed dialog must return to an inert hidden state");
    assert.equal(trigger.getAttribute("aria-expanded"), "false");
    assert.equal(page.document.activeElement, trigger,
      "closing About must return focus to its trigger");

    const background = page.document.getElementById("play");
    background.focus();
    trigger.click();
    close.click();
    assert.equal(dialog.hidden, true);
    assert.equal(page.document.activeElement, trigger);
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("About is reachable in the native desktop and Android shells", async () => {
  for (const options of [
    {},
    { userAgent: "Mozilla/5.0 (Linux; Android 14; Pixel 8) AppleWebKit/537.36" },
  ]) {
    const page = await loadNativePage(options);
    try {
      const trigger = page.document.getElementById("aboutOpen");
      assert.equal(trigger.hidden, false,
        "the shell must offer About on this platform");
      trigger.click();
      assert.equal(page.document.getElementById("aboutDialog").hidden, false);
      assert.equal(page.document.getElementById("aboutAppVersion").textContent,
        APP_VERSION);
    } finally {
      await page.close();
    }
  }
});

function pageCss() {
  return html.slice(html.indexOf("<style>") + 7, html.indexOf("</style>"));
}

function cssRuleOf(css, selector) {
  const match = css.match(new RegExp(
    selector.replace(/[.*+?^${}()|[\]\\]/g, "\\$&") + "\\s*\\{[^}]*\\}"));
  return match ? match[0] : null;
}

test("stylesheet delivers the wide editing range, spacing scale and contained grids", async () => {
  const css = pageCss();
  const mainRule = cssRuleOf(css, "main");
  assert.ok(mainRule, "a main rule must exist");
  const maxWidth = Number((/max-width:\s*(\d+)px/.exec(mainRule) || [])[1]);
  assert.ok(maxWidth >= 1440 && maxWidth <= 1600,
    `the editing maximum must sit in the 1440-1600 px range, found ${maxWidth}`);
  for (const token of ["--space-1: 8px", "--space-2: 16px", "--space-3: 24px"]) {
    assert.ok(css.includes(token), `the spacing scale must define ${token}`);
  }
  const inlineRule = cssRuleOf(css, ".inline");
  assert.ok(inlineRule, "parameter rows must have a rule");
  assert.ok(/display:\s*grid/.test(inlineRule),
    "parameter rows must use CSS Grid tracks, not arbitrary flex wrapping");
  assert.ok(/grid-template-columns/.test(inlineRule),
    "parameter rows must declare predictable tracks");
  assert.equal(/flex-wrap/.test(inlineRule), false,
    "parameter rows must not rely on flex wrapping");
  const stepGridRule = cssRuleOf(css, ".step-grid");
  assert.ok(stepGridRule, "step grids must have a rule");
  assert.ok(/overflow-x:\s*auto/.test(stepGridRule),
    "step grid overflow must stay contained inside the grid");
  assert.ok(/minmax\(0,\s*1fr\)|minmax\(42px,\s*1fr\)/.test(stepGridRule),
    "step grid tracks must not force page-level overflow");
  for (const size of ["large", "medium", "compact"]) {
    assert.ok(css.includes(`.ctl-size-${size}`),
      `the named control size ${size} must exist`);
  }
});

test("responsive breakpoints cover wide desktop, 1024, 768 and ~390 layouts", async () => {
  const css = pageCss();
  const wideQuery = css.slice(css.indexOf("@media (min-width: 1128px)"));
  assert.ok(wideQuery.length > 0,
    "a wide-desktop breakpoint must exist");
  const workspaceRule = cssRuleOf(wideQuery, ".workspace");
  assert.ok(workspaceRule,
    "the wide breakpoint must define workspace tracks");
  assert.ok(/repeat\(2,\s*minmax\(0,\s*1fr\)\)/.test(workspaceRule),
    "the wide workspace must use two predictable grid tracks");
  assert.ok(/grid-column:\s*1\s*\/\s*-1/.test(wideQuery),
    "wide controls must be able to span the full workspace");
  assert.ok(/@media \(max-width: 768px\)/.test(css),
    "a tablet breakpoint must exist");
  assert.ok(/@media \(max-width: 430px\)/.test(css),
    "a phone breakpoint must exist");
  assert.ok(/scroll-padding-top/.test(css),
    "the sticky transport must not cover focused content");
});

test("wide workspaces span grids and the keyboard across both tracks", async () => {
  const page = await loadPage();
  try {
    for (const id of ["notePads", "harmonicGridControl", "textureLaneControl",
      "percussionLanesControl"]) {
      const control = page.document.getElementById(id).closest(".control");
      assert.ok(control, `${id} must live in a control`);
      assert.equal(control.classList.contains("workspace-wide"), true,
        `${id} must span the wide workspace`);
    }
  } finally {
    await page.close();
  }
});

test("faders adapt to horizontal presentation without changing values or semantics", async () => {
  const css = pageCss();
  const narrowCss = css.slice(css.indexOf("@media (max-width: 768px)"));
  assert.ok(/\.ctl\.ctl-fader \.ctl-surface\s*\{[^}]*height:\s*44px/.test(narrowCss),
    "narrow layouts must present faders horizontally");
  assert.ok(/width:\s*calc\(var\(--ctl-pos/.test(narrowCss),
    "the horizontal fill must follow the control position");
  assert.ok(/\.ctl\.ctl-fader \.ctl-handle\s*\{[^}]*left:\s*calc\(var\(--ctl-pos/
    .test(narrowCss),
    "the horizontal handle must follow the control position");
  assert.ok(css.match(/\.ctl\.ctl-knob\.ctl-size-large \.ctl-surface\s*\{[^}]*width:\s*88px/),
    "the knob classes must have matching geometry rules");
  assert.ok(css.match(/\.ctl\.ctl-fader\.ctl-size-medium \.ctl-surface\s*\{[^}]*height:\s*104px/),
    "the fader classes must have matching geometry rules");

  const page = await loadPage();
  try {
    await connect(page);
    emitState(page, { masterVolume: 13107 });
    const surface = surfaceOf(page, "masterVolume");
    assert.equal(surface.getAttribute("aria-orientation"), "vertical",
      "a desktop fader must announce its vertical orientation");
    assert.equal(controlRoot(page, "masterVolume").style
      .getPropertyValue("--ctl-pos"), "0.4",
      "the fader position must be exposed for responsive geometry");
    assert.equal(valueTextOf(page, "masterVolume"), "40%");
  } finally {
    await page.close();
  }

  const narrow = await loadPage({ narrow: true });
  try {
    await connect(narrow);
    emitState(narrow, { masterVolume: 13107 });
    const surface = surfaceOf(narrow, "masterVolume");
    assert.equal(surface.getAttribute("aria-orientation"), "horizontal",
      "a narrow-viewport fader must announce its horizontal orientation");
    assert.equal(valueTextOf(narrow, "masterVolume"), "40%",
      "the narrow presentation must not change the value");
    surface.dispatchEvent(pointerEvent(narrow, "pointerdown",
      { clientY: 400, pointerId: 61 }));
    surface.dispatchEvent(pointerEvent(narrow, "pointermove",
      { clientY: 360, pointerId: 61 }));
    surface.dispatchEvent(pointerEvent(narrow, "pointerup",
      { clientY: 360, pointerId: 61 }));
    assert.equal(valueTextOf(narrow, "masterVolume"), "67%",
      "vertical drag must keep the same pointer semantics");
    await sleep(90);
    const frames = paramFrames(narrow)
      .filter((frame) => frame.param === narrow.Core.PARAM.MASTER_VOLUME);
    assert.deepEqual(frames[frames.length - 1], {
      param: narrow.Core.PARAM.MASTER_VOLUME,
      value: Math.round((67 * 32767) / 100),
    }, "the horizontal presentation must send the same parameter values");
    const entry = entryOf(narrow, "masterVolume");
    valueButtonOf(narrow, "masterVolume").click();
    entry.value = "25";
    entry.dispatchEvent(keyEvent(narrow, "Enter"));
    assert.equal(valueTextOf(narrow, "masterVolume"), "25%",
      "exact entry must keep working in the narrow presentation");
  } finally {
    await narrow.close();
  }
});

test("interactive hit areas around 40-44 px and focus visibility are declared", async () => {
  const css = pageCss();
  const buttonRule = cssRuleOf(css, "button");
  assert.ok(/min-height:\s*4[04]px/.test(buttonRule),
    "primary buttons must keep an approximately 40-44 px hit area");
  const navRule = cssRuleOf(css, ".workspace-nav button");
  assert.ok(navRule && /min-height:\s*4[34]px/.test(navRule),
    "navigation buttons must keep a 44 px hit area");
  const stepRule = cssRuleOf(css, ".step-grid button");
  assert.ok(stepRule && /min-height:\s*44px/.test(stepRule),
    "step buttons must keep a 44 px hit area");
  const summaryRule = cssRuleOf(css, "details.advanced > summary");
  assert.ok(summaryRule && /min-height:\s*40px/.test(summaryRule),
    "disclosures must keep an approximately 40 px hit area");
  assert.ok(/\.ctl-size-compact \.ctl-surface::after\s*\{[^}]*inset:\s*-6px/
    .test(css),
    "compact knobs must extend their hit area beyond the visual size");
  for (const selector of ["button:focus-visible", "select:focus-visible",
    "input:focus-visible", "summary:focus-visible",
    ".ctl-surface:focus-visible"]) {
    assert.ok(css.includes(selector),
      `keyboard focus must be visibly styled for ${selector}`);
  }
  assert.ok(/@media \(prefers-reduced-motion:\s*reduce\)/.test(css),
    "the reduced-motion preference must be respected");
});

test("tab order follows the visual task and hidden workspaces stay unfocusable", async () => {
  const page = await loadPage();
  try {
    const doc = page.document;
    const follows = (a, b) =>
      Boolean(a.compareDocumentPosition(b) &
        page.window.Node.DOCUMENT_POSITION_FOLLOWING);
    assert.ok(follows(doc.getElementById("bleConnect"),
      doc.getElementById("workspace-nav")),
      "the connection header must come before navigation");
    assert.ok(follows(doc.getElementById("workspace-nav"),
      doc.getElementById("transport-bar")),
      "navigation must come before the transport bar");
    assert.ok(follows(doc.getElementById("transport-bar"),
      doc.getElementById("workspace-perform")),
      "the transport bar must come before workspace content");
    assert.equal(doc.querySelectorAll("h1").length, 1,
      "the application must expose exactly one top-level heading");
    const nav = doc.getElementById("workspace-nav");
    const buttons = [...nav.querySelectorAll("button")];
    for (const button of buttons) {
      const workspace = doc.getElementById(
        `workspace-${button.dataset.workspace}`);
      const headings = workspace.querySelectorAll("h2");
      assert.equal(headings.length, 1,
        `${button.dataset.workspace} must expose one semantic heading`);
      assert.equal(headings[0].textContent.trim(), button.textContent.trim(),
        `${button.dataset.workspace} heading must match its navigation label`);
    }
    const selected = nav.querySelector('[aria-current="page"]');
    assert.equal(selected.textContent.trim(), "Perform");
    for (const button of buttons.slice(1)) {
      const workspace = doc.getElementById(
        `workspace-${button.dataset.workspace}`);
      assert.equal(workspace.inert, true,
        `${button.dataset.workspace} must stay unfocusable while hidden`);
    }
  } finally {
    await page.close();
  }
});

function accessibleNameOf(doc, element) {
  const label = element.getAttribute("aria-label");
  if (label && label.trim()) {
    return label.trim();
  }
  const id = element.getAttribute("id");
  if (id) {
    const explicit = doc.querySelector(`label[for="${id}"]`);
    if (explicit && explicit.textContent.trim()) {
      return explicit.textContent.trim();
    }
  }
  const wrapper = element.closest("label");
  if (wrapper && wrapper.textContent.trim()) {
    return wrapper.textContent.trim();
  }
  return element.textContent.trim();
}

test("every interactive control exposes an accessible name and slider metadata", async () => {
  const page = await loadPage();
  try {
    await connect(page);
    const doc = page.document;
    const missingNames = [];
    const audit = (scope) => {
      for (const element of scope.querySelectorAll(
        "button, select, input, summary")) {
        if (element.hidden || element.closest("[hidden]")) {
          continue;
        }
        if (!accessibleNameOf(doc, element)) {
          missingNames.push(element.id || element.outerHTML.slice(0, 60));
        }
      }
    };
    audit(doc.querySelector("header"));
    audit(doc.getElementById("transport-bar"));
    audit(doc.getElementById("workspace-nav"));
    const nav = doc.getElementById("workspace-nav");
    for (const button of nav.querySelectorAll("button")) {
      button.click();
      audit(doc.getElementById(`workspace-${button.dataset.workspace}`));
    }
    assert.deepEqual(missingNames, [],
      "no interactive control may lack an accessible name");

    const sliders = [...doc.querySelectorAll('[role="slider"]')];
    assert.ok(sliders.length >= 40,
      "the custom control system must still expose its sliders");
    const missingMetadata = [];
    for (const slider of sliders) {
      const label = slider.getAttribute("aria-label");
      const min = Number(slider.getAttribute("aria-valuemin"));
      const max = Number(slider.getAttribute("aria-valuemax"));
      const now = slider.getAttribute("aria-valuenow");
      const text = slider.getAttribute("aria-valuetext");
      if (!label || !Number.isFinite(min) || !Number.isFinite(max) ||
          max <= min || now === null || text === null) {
        missingMetadata.push(slider.getAttribute("aria-label"));
      }
    }
    assert.deepEqual(missingMetadata, [],
      "every slider must expose name, range and value metadata");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("state cues never rely on colour alone", async () => {
  const css = pageCss();
  assert.ok(/border-style:\s*dashed/.test(css),
    "the queued variation state must add a dashed border cue");
  assert.ok(/button\.active\s*\{[^}]*outline/.test(css),
    "the active state must add an outline cue");
  assert.ok(/button\.pending\s*\{[^}]*box-shadow/.test(css),
    "the pending state must add an inset shadow cue");
  assert.ok(/cursor:\s*not-allowed/.test(css),
    "the disabled state must add a cursor cue next to its opacity");
  const nonNeutral = /\.ctl\.is-non-neutral \.ctl-value\s*\{[^}]*text-decoration/
    .test(css);
  assert.ok(nonNeutral,
    "the shaped macro state must add an underline cue beside its colour");
  const page = await loadPage();
  try {
    await connect(page);
    await enablePerformMacros(page);
    emitState(page, { macros: [102, 64, 64, 64, 64, 13] });
    assert.equal(controlRoot(page, "macroDensity").classList.contains(
      "is-non-neutral"), true);
    emitState(page, { variationActive: 1, variationRequested: 2 });
    const queued = variationButton(page, 2);
    assert.equal(queued.classList.contains("queued"), true,
      "the queued state must be class-addressable");
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});

test("contract audit: pre-redesign capabilities remain reachable without duplicates", async () => {
  const page = await loadPage();
  try {
    const doc = page.document;
    for (const gone of ["performMasterVolume", "rhythmLane", "texStepLane",
      "percStepLane"]) {
      assert.equal(doc.getElementById(gone), null,
        `the superseded ${gone} control must not exist`);
    }
    assert.equal(doc.querySelectorAll("[id='masterVolume']").length, 1,
      "Master volume must keep exactly one editor");
    assert.equal(doc.querySelectorAll("[id='tempo']").length, 1,
      "Tempo must keep exactly one editor");
    assert.equal(doc.querySelectorAll("#laneSelector button").length, 8,
      "all eight lanes must use one selection model");
    const inventory = {
      "workspace-perform": ["performMacrosEnabled", "macroDensity", "macroChaos",
        "generativeRegenerate", "generativeSeed", "notePads", "harmonicMode",
        "octave", "velocity", "glide", "bend", "allNotes", "performScenePick",
        "performSceneLoad", "performSceneStatus"],
      "workspace-sequencer": ["laneSelector", "laneEnabled", "laneLength",
        "laneDivision", "laneDirection", "lanePosition", "laneClear",
        "laneSteps", "stepIndex", "stepOctave", "stepVelocity", "stepNotes",
        "stepAudition", "stepClear", "texLane1Steps", "texLane2Steps",
        "texStepIndex", "texStepGate", "texStepBurstFlag", "texStepFilter",
        "texStepHold", "texStepClear", "percStepIndex", "percStepGate",
        "percStepAccent", "percStepClear", "rhythmProbability",
        "rhythmVelocityVariation", "rhythmRatchet", "rhythmSwing",
        "rhythmMicrotiming", "rhythmSeed", "rhythmEuclid"],
      "workspace-sound": ["qualityProfile", "harmonicVoices", "root", "scale",
        "quantize", "rangeLow", "rangeHigh", "userScale", "osc1Wave",
        "osc1Level", "osc2Wave", "osc2Level", "osc2Ratio", "osc2Coarse",
        "pwm", "dissonance", "attack", "release", "filterMode", "filterCutoff",
        "filterResonance", "filterEnvAmount", "filterAttack", "filterDecay",
        "filterSustain", "filterRelease", "driveEnable", "foldEnable",
        "syncEnable", "driveAmount", "foldAmount", "pitchDrift", "filterDrift",
        "driftRate", "harmonicLevel", "pan", "texColor", "texDecorrelation",
        "texGate", "texBurst", "texAllOff", "texFilterMode", "texRouting",
        "texCutoff", "texResonance", "texDustDensity", "texDustLevel",
        "texBurstMs", "texAmDepth", "texAmRate", "texLevel", "texWidth",
        "texFxSend", "percVoiceSelector", "percModel", "percAudition",
        "percTune", "percDecay", "percTone", "percDirt", "percInharmonicity",
        "percLevel", "percPan", "percFxSend", "percNote0", "percChoke0"],
      "workspace-fx": ["delayTime", "delayTaps", "delayMode", "delayFeedback",
        "delayDamping", "delayWet", "delayModDepth", "delayModRate",
        "delayHarmonicSend", "delayTextureSend", "delayPercussionSend",
        "reverbSize", "reverbDamping", "reverbWet", "reverbModDepth",
        "reverbModRate", "reverbHarmonicSend", "reverbTextureSend",
        "reverbPercussionSend", "modMatrix", "modSources", "modLfoRate0",
        "modWalkRate0", "modShSeed0", "modCcNumber0", "modLfoValue0"],
      "workspace-scenes": ["factoryScene", "factoryLoad", "factorySearch",
        "factorySearchOut", "factoryCopy", "factoryCopyPlan", "slotGrid",
        "sceneSlot", "sceneSlotSave", "sceneSlotLoad", "sceneSave",
        "sceneRecall", "sceneDownload", "sceneImport", "sceneFile",
        "autostart", "startupStatus"],
      "workspace-diagnostics": ["diagSummary", "diagAdvanced", "diag", "tone",
        "requestState", "log"],
    };
    for (const [workspaceId, ids] of Object.entries(inventory)) {
      for (const id of ids) {
        const element = doc.getElementById(id);
        assert.ok(element, `${id} must exist`);
        assert.equal(element.closest(`#${workspaceId}`) !== null, true,
          `${id} must be reachable in ${workspaceId}`);
      }
    }
    for (const id of ["play", "stop", "tempo", "tempoNumber", "level",
      "masterVolume", "panic", "variationButtons"]) {
      const element = doc.getElementById(id);
      assert.ok(element, `${id} must exist`);
      assert.equal(element.closest("#transport-bar") !== null, true,
        `${id} must stay in the persistent transport bar`);
    }
    for (const id of ["status", "statusText", "bleConnect", "serialConnect",
      "reconnect", "disconnect"]) {
      const element = doc.getElementById(id);
      assert.ok(element, `${id} must exist`);
      assert.equal(element.closest("header") !== null, true,
        `${id} must stay in the persistent connection header`);
    }
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});
