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
      } else if (decoded.opcode === fake.Core.OP.SCENE_FACTORY_LOAD ||
                 decoded.opcode === fake.Core.OP.SCENE_SLOT_LOAD) {
        const payload = Uint8Array.of(decoded.opcode, 0);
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
    assert.deepEqual(lastParam(page, page.Core.PARAM.VARIATION_MODE), {
      param: page.Core.PARAM.VARIATION_MODE,
      value: page.Core.VARIATION_MODE.PROBABILITY,
    });
    setValue(page, page.document.getElementById("variationProbability"), "60");
    assert.deepEqual(lastParam(page, page.Core.PARAM.VARIATION_PROBABILITY), {
      param: page.Core.PARAM.VARIATION_PROBABILITY,
      value: 60,
    });
    setValue(page, page.document.getElementById("variationSeed"), "999");
    assert.deepEqual(lastParam(page, page.Core.PARAM.VARIATION_SEED), {
      param: page.Core.PARAM.VARIATION_SEED,
      value: 999,
    });
    page.document.getElementById("variationSeedRandomize").click();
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
    assert.deepEqual(lastParam(page, page.Core.PARAM.GENERATIVE_SEED), {
      param: page.Core.PARAM.GENERATIVE_SEED,
      value: 777,
    });
    page.document.getElementById("generativeSeedRandomize").click();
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
      assert.deepEqual(lastParam(page, param), { param, value },
        `${id} must send its parameter`);
    }
    const harmonicOne = page.document.querySelector(
      "#generativeLocks input[data-bit='0']");
    harmonicOne.checked = true;
    harmonicOne.dispatchEvent(new page.window.Event("change", { bubbles: true }));
    assert.deepEqual(lastParam(page, page.Core.PARAM.GENERATIVE_LOCK_MASK), {
      param: page.Core.PARAM.GENERATIVE_LOCK_MASK,
      value: 0x8001,
    }, "the global lock must occupy bit 0x8000, not alias a lane bit");
    const flatSecond = page.document.querySelector(
      "#generativeDegrees input[data-degree='1']");
    flatSecond.checked = false;
    flatSecond.dispatchEvent(new page.window.Event("change", { bubbles: true }));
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
    assert.deepEqual([...lastFrameOf(page, page.Core.OP.NOTE_OFF).payload],
      [note]);
    setValue(page, page.document.getElementById("harmonicMode"), "2");
    const dronePad = pads.querySelectorAll("button")[5];
    const droneNote = Number(dronePad.dataset.note);
    dronePad.dispatchEvent(pointerEvent(page, "pointerdown", { pointerId: 82 }));
    assert.deepEqual([...lastFrameOf(page, page.Core.OP.NOTE_ON).payload],
      [droneNote, 100]);
    dronePad.dispatchEvent(pointerEvent(page, "pointerup", { pointerId: 82 }));
    assert.equal(framesOf(page, page.Core.OP.NOTE_OFF).length, 1,
      "a drone note must latch across pointerup");
    dronePad.dispatchEvent(pointerEvent(page, "pointerdown", { pointerId: 83 }));
    assert.deepEqual([...lastFrameOf(page, page.Core.OP.NOTE_ON).payload],
      [droneNote, 100], "re-pressing a drone note retriggers it");
    page.document.getElementById("allNotes").click();
    assert.equal(framesOf(page, page.Core.OP.ALL_NOTES_OFF).length, 1);
    page.document.getElementById("panic").click();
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
    assert.equal(lastFrameOf(page, page.Core.OP.SET_TRANSPORT).payload[0], 1);
    page.document.getElementById("stop").click();
    assert.equal(lastFrameOf(page, page.Core.OP.SET_TRANSPORT).payload[0], 0);
    assert.deepEqual(readConsoleErrors(page), []);
  } finally {
    await page.close();
  }
});
