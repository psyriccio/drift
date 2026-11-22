// Scenes workspace: factory browser, user slots, save/recall, archive
// transfer and the Perform scene picker (the picker is a scene operation that
// happens to live in the Perform workspace).

import * as Core from "../core/index.js";
import {
  client, transport, ui,
} from "./session.js";
import {
  log, registerControlPart,
} from "./shell.js";
import {
  sendAction,
} from "./commands.js";
import {
  onPerformPresetLoaded,
} from "./perform.js";

function buildFactorySceneOptions() {
  ui.factoryScene.replaceChildren();
  for (const { label, first, last } of Core.FACTORY_SCENE_GROUPS) {
    const group = document.createElement("optgroup");
    group.label = label;
    for (let index = first; index <= last; index += 1) {
      const option = document.createElement("option");
      option.value = String(index);
      option.textContent = Core.FACTORY_SCENES[index];
      group.append(option);
    }
    ui.factoryScene.append(group);
  }
}

function applyFactorySearch() {
  const query = ui.factorySearch.value.trim().toLowerCase();
  let visible = 0;
  for (const group of ui.factoryScene.querySelectorAll("optgroup")) {
    let groupVisible = 0;
    for (const option of group.querySelectorAll("option")) {
      const match = !query ||
        option.textContent.toLowerCase().includes(query);
      option.hidden = !match;
      if (match) {
        groupVisible += 1;
        visible += 1;
      }
    }
    group.hidden = groupVisible === 0;
  }
  ui.factorySearchOut.textContent = query
    ? `${visible} of ${Core.FACTORY_SCENES.length} scenes`
    : `${Core.FACTORY_SCENES.length} scenes`;
}

ui.factorySearch.addEventListener("input", applyFactorySearch);

let sceneSlotMask = 0;
const slotCells = [];

function buildSlotOverview() {
  slotCells.length = 0;
  ui.slotGrid.replaceChildren();
  for (let slot = 0; slot < Core.SCENE_SLOT_COUNT; slot += 1) {
    const cell = document.createElement("div");
    cell.className = "slot-cell";
    cell.dataset.slot = String(slot);
    cell.dataset.occupied = "false";
    const name = document.createElement("span");
    name.className = "slot-cell-name";
    name.textContent = `Slot ${slot + 1}`;
    const state = document.createElement("span");
    state.className = "slot-cell-state";
    state.textContent = "empty";
    cell.append(name, state);
    ui.slotGrid.append(cell);
    slotCells.push(cell);
  }
}

function updateFactoryCopyPlan() {
  const factory = Math.max(0, Math.min(Core.FACTORY_SCENES.length - 1,
    Math.round(Number(ui.factoryScene.value) || 0)));
  const name = Core.FACTORY_SCENES[factory] || "Factory scene";
  const slot = Math.max(0, Math.min(Core.SCENE_SLOT_COUNT - 1,
    Math.round(Number(ui.sceneSlot.value) || 0)));
  ui.factoryCopyPlan.textContent = `Copy "${name}" → user slot ${slot + 1}`;
}

ui.factoryScene.addEventListener("change", updateFactoryCopyPlan);
ui.sceneSlot.addEventListener("change", updateFactoryCopyPlan);

export function buildPerformScenePicker() {
  const source = ui.performSceneSource.value;
  const previous = ui.performScenePick.value;
  ui.performScenePick.replaceChildren();
  if (source === "user") {
    for (let slot = 0; slot < Core.SCENE_SLOT_COUNT; slot += 1) {
      const option = document.createElement("option");
      option.value = String(slot);
      option.textContent = `Slot ${slot + 1}` +
        ((sceneSlotMask & (1 << slot)) !== 0 ? " (saved)" : " (empty)");
      ui.performScenePick.append(option);
    }
  } else {
    for (const { label, first, last } of Core.FACTORY_SCENE_GROUPS) {
      const group = document.createElement("optgroup");
      group.label = label;
      for (let index = first; index <= last; index += 1) {
        const option = document.createElement("option");
        option.value = String(index);
        option.textContent = Core.FACTORY_SCENES[index];
        group.append(option);
      }
      ui.performScenePick.append(group);
    }
  }
  if ([...ui.performScenePick.options].some((option) =>
    option.value === previous)) {
    ui.performScenePick.value = previous;
  }
}

ui.performSceneSource.addEventListener("change", buildPerformScenePicker);
ui.performSceneLoad.addEventListener("click", async () => {
  if (!client || !transport) {
    ui.performSceneStatus.textContent = "Connect DRIFT before loading a scene";
    return;
  }
  if (ui.performSceneSource.value === "user") {
    const slot = Math.max(0, Math.min(Core.SCENE_SLOT_COUNT - 1,
      Math.round(Number(ui.performScenePick.value) || 0)));
    ui.performSceneStatus.textContent = `Loading slot ${slot + 1}`;
    try {
      const ack = await client.loadSceneSlot(slot);
      if (ack.result !== 0) {
        throw Core.sceneSlotAckError(ack);
      }
      ui.performSceneStatus.textContent = `Slot ${slot + 1} loaded`;
      log(`Scene loaded from slot ${slot + 1}`, "good");
      onPerformPresetLoaded();
      refreshSceneSlots();
    } catch (error) {
      ui.performSceneStatus.textContent =
        `Slot load failed: ${error.message}`;
      log(`Scene slot load failed: ${error.message}`, "bad");
    }
  } else {
    const factory = Math.max(0,
      Math.min(Core.FACTORY_SCENES.length - 1,
        Math.round(Number(ui.performScenePick.value) || 0)));
    const name = Core.FACTORY_SCENES[factory] || "Factory scene";
    ui.performSceneStatus.textContent = `Loading ${name}`;
    try {
      const ack = await client.loadFactoryScene(factory);
      if (ack.result !== 0) {
        throw Core.sceneSlotAckError(ack);
      }
      ui.performSceneStatus.textContent = `${name} loaded`;
      log(`Factory scene loaded: ${name}`, "good");
      onPerformPresetLoaded();
    } catch (error) {
      ui.performSceneStatus.textContent = `Load failed: ${error.message}`;
      log(`Factory scene load failed: ${error.message}`, "bad");
    }
  }
});

export function renderSlotMask(mask) {
  sceneSlotMask = mask >>> 0;
  const options = ui.sceneSlot.options;
  for (let index = 0; index < Core.SCENE_SLOT_COUNT; index += 1) {
    const present = (mask & (1 << index)) !== 0;
    if (options[index]) {
      options[index].textContent = present ? `${index + 1} *` : `${index + 1}`;
    }
    const cell = slotCells[index];
    if (cell) {
      cell.dataset.occupied = String(present);
      cell.querySelector(".slot-cell-state").textContent =
        present ? "saved" : "empty";
    }
  }
  if (ui.performSceneSource.value === "user") {
    buildPerformScenePicker();
  }
}

export async function refreshSceneSlots() {
  if (!client) {
    return;
  }
  try {
    renderSlotMask(await client.requestSceneSlots());
  } catch (error) {
    log(`Scene slot list failed: ${error.message}`, "bad");
  }
}

ui.sceneSave.addEventListener("click", () => {
  ui.sceneStatus.textContent = "Scene save requested";
  sendAction(() => client.saveScene());
});
ui.sceneRecall.addEventListener("click", () => {
  ui.sceneStatus.textContent = "Scene recall requested";
  sendAction(async () => {
    await client.recallScene();
    onPerformPresetLoaded();
  });
});
ui.sceneDownload.addEventListener("click", async () => {
  if (!client || !transport) {
    ui.archiveStatus.textContent = "Connect DRIFT before downloading";
    return;
  }
  ui.archiveStatus.textContent = "Capturing scene";
  try {
    const bytes = await client.downloadScene({
      onProgress: (done, total) => {
        const percent = total > 0 ? Math.floor((done * 100) / total) : 0;
        ui.archiveStatus.textContent = `Downloading scene ${percent}%`;
      },
    });
    const scene = Core.decodeSceneBinary(bytes);
    const text = JSON.stringify(scene, null, 2);
    const blob = new Blob([text], { type: "application/json" });
    const url = URL.createObjectURL(blob);
    const link = document.createElement("a");
    link.href = url;
    link.download = `drift-scene-${new Date().toISOString()
      .replace(/[:.]/g, "-")}.json`;
    document.body.append(link);
    link.click();
    link.remove();
    setTimeout(() => URL.revokeObjectURL(url), 1000);
    ui.archiveStatus.textContent =
      `Downloaded ${bytes.length}-byte scene (schema 1)`;
    log("Scene exported as JSON", "good");
  } catch (error) {
    ui.archiveStatus.textContent = `Download failed: ${error.message}`;
    log(`Scene download failed: ${error.message}`, "bad");
  }
});
ui.sceneSlotSave.addEventListener("click", async () => {
  if (!client || !transport) {
    ui.slotStatus.textContent = "Connect DRIFT before saving a slot";
    return;
  }
  const slot = Number(ui.sceneSlot.value);
  ui.slotStatus.textContent = `Saving slot ${slot + 1}`;
  try {
    const ack = await client.saveSceneSlot(slot);
    if (ack.result !== 0) {
      throw Core.sceneSlotAckError(ack);
    }
    ui.slotStatus.textContent = `Slot ${slot + 1} saved`;
    log(`Scene saved to slot ${slot + 1}`, "good");
    refreshSceneSlots();
  } catch (error) {
    ui.slotStatus.textContent = `Slot save failed: ${error.message}`;
    log(`Scene slot save failed: ${error.message}`, "bad");
  }
});
ui.sceneSlotLoad.addEventListener("click", async () => {
  if (!client || !transport) {
    ui.slotStatus.textContent = "Connect DRIFT before loading a slot";
    return;
  }
  const slot = Number(ui.sceneSlot.value);
  ui.slotStatus.textContent = `Loading slot ${slot + 1}`;
  try {
    const ack = await client.loadSceneSlot(slot);
    if (ack.result !== 0) {
      throw Core.sceneSlotAckError(ack);
    }
    ui.slotStatus.textContent = `Slot ${slot + 1} loaded`;
    log(`Scene loaded from slot ${slot + 1}`, "good");
    onPerformPresetLoaded();
    refreshSceneSlots();
  } catch (error) {
    ui.slotStatus.textContent = `Slot load failed: ${error.message}`;
    log(`Scene slot load failed: ${error.message}`, "bad");
  }
});
ui.factoryLoad.addEventListener("click", async () => {
  if (!client || !transport) {
    ui.factoryStatus.textContent = "Connect DRIFT before loading a factory scene";
    return;
  }
  const factory = Number(ui.factoryScene.value);
  const name = Core.FACTORY_SCENES[factory] || "Factory scene";
  ui.factoryStatus.textContent = `Loading ${name}`;
  try {
    const ack = await client.loadFactoryScene(factory);
    if (ack.result !== 0) {
      throw Core.sceneSlotAckError(ack);
    }
    ui.factoryStatus.textContent = `${name} loaded`;
    log(`Factory scene loaded: ${name}`, "good");
    onPerformPresetLoaded();
  } catch (error) {
    ui.factoryStatus.textContent = `Factory load failed: ${error.message}`;
    log(`Factory scene load failed: ${error.message}`, "bad");
  }
});
ui.factoryCopy.addEventListener("click", async () => {
  if (!client || !transport) {
    ui.factoryStatus.textContent = "Connect DRIFT before copying a factory scene";
    return;
  }
  const factory = Number(ui.factoryScene.value);
  const slot = Number(ui.sceneSlot.value);
  const name = Core.FACTORY_SCENES[factory] || "Factory scene";
  ui.factoryStatus.textContent = `Copying ${name} to slot ${slot + 1}`;
  try {
    const ack = await client.copyFactoryScene(factory, slot);
    if (ack.result !== 0) {
      throw Core.sceneSlotAckError(ack);
    }
    ui.factoryStatus.textContent = `${name} copied to slot ${slot + 1}`;
    log(`Factory ${name} copied to slot ${slot + 1}`, "good");
    refreshSceneSlots();
  } catch (error) {
    ui.factoryStatus.textContent = `Factory copy failed: ${error.message}`;
    log(`Factory scene copy failed: ${error.message}`, "bad");
  }
});
ui.autostart.addEventListener("change", () => {
  sendAction(() => client.setParam(Core.PARAM.AUTOSTART,
    ui.autostart.checked ? 1 : 0));
});
ui.sceneImport.addEventListener("click", () => ui.sceneFile.click());
ui.sceneFile.addEventListener("change", async () => {
  const file = ui.sceneFile.files && ui.sceneFile.files[0];
  ui.sceneFile.value = "";
  if (!file) {
    return;
  }
  if (!client || !transport) {
    ui.archiveStatus.textContent = "Connect DRIFT before importing";
    return;
  }
  try {
    const text = await file.text();
    let scene;
    try {
      scene = JSON.parse(text);
    } catch (error) {
      throw new Error(`JSON could not be parsed: ${error.message}`);
    }
    const invalid = Core.validateSceneJson(scene);
    if (invalid) {
      throw new Error(invalid);
    }
    const bytes = Core.encodeSceneJson(scene);
    ui.archiveStatus.textContent = `Importing ${bytes.length}-byte scene`;
    await client.uploadScene(bytes, {
      onProgress: (done, total) => {
        const percent = total > 0 ? Math.floor((done * 100) / total) : 0;
        ui.archiveStatus.textContent = `Importing scene ${percent}%`;
      },
    });
    ui.archiveStatus.textContent = "Scene imported and recalled";
    log("Scene imported from JSON", "good");
    onPerformPresetLoaded();
  } catch (error) {
    ui.archiveStatus.textContent = `Import failed: ${error.message}`;
    log(`Scene import failed: ${error.message}`, "bad");
  }
});

export function initScenes() {
  buildFactorySceneOptions();
  applyFactorySearch();
  buildSlotOverview();
  updateFactoryCopyPlan();
  buildPerformScenePicker();
  registerControlPart((enabled) => {
    for (const element of [
      ui.sceneSave, ui.sceneRecall, ui.sceneDownload, ui.sceneImport,
      ui.sceneFile, ui.sceneSlot, ui.sceneSlotSave, ui.sceneSlotLoad,
      ui.factoryScene, ui.factoryLoad, ui.factoryCopy, ui.autostart,
      ui.performSceneSource, ui.performScenePick, ui.performSceneLoad,
    ]) {
      element.disabled = !enabled;
    }
  });
}
