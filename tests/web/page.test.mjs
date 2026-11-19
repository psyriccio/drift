import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import path from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";
import { Browser } from "happy-dom";

const here = path.dirname(fileURLToPath(import.meta.url));
const root = path.resolve(here, "..", "..");
const html = await readFile(path.join(root, "web", "index.html"), "utf8");

function createFakeBluetooth() {
  const fake = {
    Core: null,
    frames: [],
    commandUuid: "",
    stateUuid: "",
    helloValue: new Uint8Array(0),
    stateListeners: new Set(),
    deviceListeners: new Set(),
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
    async writeValueWithResponse(frame) {
      const decoded = fake.Core.decodeFrame(frame);
      assert.ok(decoded, "page must send valid protocol frames");
      fake.frames.push(decoded);
      if (decoded.opcode === fake.Core.OP.SCENE_SLOT_INFO) {
        const payload = Uint8Array.of(fake.Core.OP.SCENE_SLOT_INFO, 0, 0, 0);
        queueMicrotask(() => {
          fake.emit(fake.Core.encodeFrame(fake.Core.OP.ACK, decoded.seq, payload));
        });
      }
    },
  };
  const state = {
    async startNotifications() {},
    async stopNotifications() {},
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
    gatt: fake.gatt,
    addEventListener(_type, listener) {
      fake.deviceListeners.add(listener);
    },
    removeEventListener(_type, listener) {
      fake.deviceListeners.delete(listener);
    },
  };
  return {
    requestDevice: async () => fake.device,
    fake,
  };
}

async function loadPage() {
  const browser = new Browser({
    settings: {
      enableJavaScriptEvaluation: true,
      suppressInsecureJavaScriptEnvironmentWarning: true,
      suppressCodeGenerationFromStringsWarning: true,
    },
  });
  const page = browser.newPage();
  page.url = "http://localhost/";
  const bluetooth = createFakeBluetooth();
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
  helloPayload.setUint16(0, Core.VERSION, true);
  helloPayload.setUint16(2, Core.VERSION, true);
  helloPayload.setUint16(4, 1, true);
  helloPayload.setUint16(6, 0, true);
  helloPayload.setUint16(8, 0, true);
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

const MACRO_IDS = [
  "macroDensity", "macroMotion", "macroTension",
  "macroSpace", "macroDirt", "macroChaos",
];
const MACRO_LABELS = ["Density", "Motion", "Tension", "Space", "Dirt", "Chaos"];

function neutralMacros() {
  return [64, 64, 64, 64, 64, 64];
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
      lane2Steps: "workspace-sequencer",
      texLane1Steps: "workspace-sequencer",
      percLanes: "workspace-sequencer",
      rhythmLane: "workspace-sequencer",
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

test("Perform macros render as large knobs with neutral marks and accessible values", async () => {
  const page = await loadPage();
  try {
    await connect(page);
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
