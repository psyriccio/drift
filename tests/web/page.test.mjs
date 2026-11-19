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
