// Connection module: the single place that owns a control transport, the
// connect/disconnect/reconnect flow, the polling timer and link-loss
// rendering. Transport instances only come from the host selector here.

import * as Core from "../core/index.js";
import {
  HOST_ENVIRONMENT,
  TRANSPORT_KIND,
} from "../transport/contract.js";
import {
  createTransportHost,
} from "../transport/host.js";
import {
  initAndroidPermissions,
} from "./android-permissions.js";
import {
  createDevicePicker,
} from "./device-picker.js";
import {
  readRememberedDevice, rememberDevice, safeStorage,
} from "./device-store.js";
import {
  client, lastKind, setClient, setHelloInfo, setLastKind, setRememberedDevice,
  setTransport, transport, ui,
} from "./session.js";
import {
  log, refreshReconnect, setControls, setStatus,
} from "./shell.js";
import {
  applyProtocolCompatibility, clearProtocolCompatibility,
} from "./compatibility.js";
import {
  renderAbout,
} from "./about.js";
import {
  connectionFailureMessage,
} from "./connection-errors.js";
import {
  refreshSceneSlots, renderSlotMask,
} from "./scenes.js";
import {
  receiveLaneChunk, receivePercussionLaneChunk, receiveTextureLaneChunk,
  requestLane, requestLane2, requestPercussionLanes, requestTextureLanes,
} from "./sequencer.js";

const transportHost = createTransportHost();
let pollTimer = null;
let lastBleDevice = null;
let lastSerialDevice = null;
let remembered = null;
let picker = null;

function devicePicker() {
  if (!picker) {
    picker = createDevicePicker({
      dialog: ui.devicePicker,
      list: ui.devicePickerList,
      cancel: ui.devicePickerCancel,
      returnFocus: () => ui.bleConnect,
    });
  }
  return picker;
}

function androidHost() {
  try {
    return /Android/i.test(String(globalThis.navigator?.userAgent ?? ""));
  } catch (error) {
    return false;
  }
}

function cancelBluetooth(message) {
  log(message, "warn");
  setStatus("Bluetooth unavailable", "bad");
  setControls(false);
}

function stopPolling() {
  if (pollTimer) {
    clearInterval(pollTimer);
    pollTimer = null;
  }
}

function rememberHello(hello) {
  setHelloInfo(hello);
  applyProtocolCompatibility(hello);
  renderAbout();
}

function forgetHello() {
  setHelloInfo(null);
  clearProtocolCompatibility();
  renderAbout();
}

function startSerialPolling() {
  stopPolling();
  pollTimer = setInterval(() => {
    // Android and desktop webviews suspend timers while hidden, but honour the
    // visibility state explicitly so no request can be queued behind a frozen
    // webview.
    if (globalThis.document && globalThis.document.hidden) {
      return;
    }
    if (client && transport) {
      client.requestState().catch(() => {});
    }
  }, 250);
}

// After the webview is resumed, the instrument may have changed while the
// surface was suspended. Ask for one fresh State and the lane and Scene
// information the visible workspace depends on. This never connects, never
// resets the workspace or selected lane, and never sends Stop.
async function resyncAfterResume() {
  if (!client || !transport) {
    return;
  }
  try {
    await client.requestState();
  } catch (error) {
    log(`Could not refresh after resuming: ${error.message}`, "warn");
    return;
  }
  requestLane();
  requestLane2();
  requestTextureLanes();
  requestPercussionLanes();
  refreshSceneSlots();
}

function handleVisibilityChange() {
  const documentRef = globalThis.document;
  if (!documentRef) {
    return;
  }
  if (documentRef.hidden) {
    stopPolling();
    return;
  }
  if (!transport || !client) {
    return;
  }
  if (transport.kind === TRANSPORT_KIND.SERIAL) {
    startSerialPolling();
  }
  void resyncAfterResume();
}

async function disconnectCurrent() {
  stopPolling();
  if (transport) {
    const current = transport;
    setTransport(null);
    try {
      await current.disconnect();
    } catch (error) {
      log(`Disconnect failed: ${error.message}`, "bad");
    }
  }
  setClient(null);
  forgetHello();
  setControls(false);
  setStatus("Disconnected");
}

async function attachTransport(nextTransport, label) {
  await disconnectCurrent();
  setTransport(nextTransport);
  transport.onDisconnect = () => {
    stopPolling();
    setClient(null);
    setTransport(null);
    forgetHello();
    if (label === "Bluetooth") {
      setStatus("Bluetooth disconnected", "warn");
      log("Bluetooth link dropped; audio continues on DRIFT", "bad");
    } else {
      setStatus("Serial disconnected", "warn");
    }
    setControls(false);
  };
  setClient(new Core.DriftClient(transport, {
    onState: renderState,
    onSlotMask: renderSlotMask,
    onHello: (hello) => {
      rememberHello(hello);
      log(`DRIFT protocol v${hello.protocolMin} firmware ${hello.major}.${hello.minor}.${hello.patch}`, "good");
    },
    onDecodeError: (message) => log(message, "bad"),
    onAck: (ack) => {
      if (ack.opcode === Core.OP.SCENE_SAVE) {
        ui.sceneStatus.textContent = ack.result === 0
          ? "Scene save requested"
          : "Scene save rejected";
      } else if (ack.opcode === Core.OP.SCENE_RECALL) {
        ui.sceneStatus.textContent = ack.result === 0
          ? "Scene recall requested"
          : "No saved scene or recall rejected";
      } else if (ack.opcode === Core.OP.GET_SCENE) {
        ui.archiveStatus.textContent = ack.result === 0
          ? "Scene export requested"
          : "Scene export rejected";
      } else if (ack.opcode === Core.OP.SCENE_COMMIT) {
        ui.archiveStatus.textContent = ack.result === 0
          ? "Scene imported and recalled"
          : `Scene import rejected: ${Core.sceneAckError(ack).message}`;
      } else if (ack.opcode === Core.OP.SCENE_ABORT) {
        ui.archiveStatus.textContent = "Scene transfer cancelled";
      }
      if (ack.result !== 0) {
        const slotAck = ack.opcode === Core.OP.SCENE_SLOT_SAVE ||
          ack.opcode === Core.OP.SCENE_SLOT_LOAD;
        const error = slotAck
          ? Core.sceneSlotAckError(ack)
          : Core.sceneAckError(ack);
        log(`Command rejected: ${error.message}`, "bad");
      }
    },
    onLane: receiveLaneChunk,
    onTextureLane: receiveTextureLaneChunk,
    onPercussionLane: receivePercussionLaneChunk,
  }));
  setControls(true);
  setStatus(`Connecting ${label}`, "warn");
  if (nextTransport.kind === TRANSPORT_KIND.BLUETOOTH) {
    await nextTransport.initialize();
    await client.requestState();
  } else {
    await client.hello();
    await client.requestState();
  }
  requestLane();
  requestLane2();
  requestTextureLanes();
  requestPercussionLanes();
  refreshSceneSlots();
  setStatus(`${label} connected`, "live");
  log(`Connected over ${label}`, "good");
}

async function connectBluetooth(preselected = null) {
  try {
    const next = transportHost.create(TRANSPORT_KIND.BLUETOOTH);
    let device = preselected;
    if (device) {
      log(`Reconnecting to ${device.name}`, "warn");
    } else if (typeof next.scanDevices === "function") {
      device = await scanAndChoose(next);
      if (!device) {
        return;
      }
    } else {
      device = await next.pickDevice();
      if (!device) {
        cancelBluetooth("Bluetooth connection cancelled");
        return;
      }
    }
    await next.connect(device);
    lastBleDevice = device;
    setLastKind(TRANSPORT_KIND.BLUETOOTH);
    await attachTransport(next, "Bluetooth");
    if (transportHost.environment === HOST_ENVIRONMENT.NATIVE) {
      remembered = rememberDevice(safeStorage(), device);
      setRememberedDevice(remembered);
      refreshReconnect();
      if (remembered) {
        ui.reconnect.title = `Reconnect to ${remembered.name}`;
      }
    }
  } catch (error) {
    log(
      `Bluetooth connection failed: ${connectionFailureMessage(error, {
        android: androidHost(),
      })}`,
      "bad",
    );
    setStatus("Bluetooth unavailable", "bad");
    setControls(false);
  }
}

// Scan, then either connect the single instrument directly or ask the user to
// choose. A native scan that finds nothing is a failure, not a cancel.
async function scanAndChoose(next) {
  setStatus("Scanning for DRIFT instruments", "warn");
  const devices = await next.scanDevices();
  if (devices.length === 0) {
    throw new Error(
      "No DRIFT instrument was found. Make sure it is switched on and within " +
      "range.",
    );
  }
  if (devices.length === 1) {
    log(`Found ${devices[0].name}`, "good");
    return devices[0];
  }
  setStatus("Choose a DRIFT instrument", "warn");
  log(`${devices.length} DRIFT instruments found; choose one from the list`,
    "warn");
  const chosen = await devicePicker().choose(devices);
  if (!chosen) {
    cancelBluetooth("Bluetooth connection cancelled: no DRIFT instrument selected");
    return null;
  }
  return chosen;
}

async function connectSerial() {
  try {
    const next = transportHost.create(TRANSPORT_KIND.SERIAL);
    let device = lastSerialDevice;
    if (!device) {
      device = await next.pickDevice();
      if (!device) {
        log("Serial connection cancelled", "warn");
        setStatus("Serial unavailable", "bad");
        setControls(false);
        return;
      }
    }
    await next.connect(device);
    lastSerialDevice = device;
    setLastKind(TRANSPORT_KIND.SERIAL);
    await attachTransport(next, "Serial");
    startSerialPolling();
  } catch (error) {
    log(`Serial connection failed: ${error.message}`, "bad");
    setStatus("Serial unavailable", "bad");
    setControls(false);
  }
}


ui.bleConnect.addEventListener("click", () => connectBluetooth());
ui.serialConnect.addEventListener("click", connectSerial);
ui.reconnect.addEventListener("click", () => {
  if (lastKind === TRANSPORT_KIND.SERIAL) {
    connectSerial();
    return;
  }
  const target = lastBleDevice || remembered;
  if (lastKind === TRANSPORT_KIND.BLUETOOTH || target) {
    connectBluetooth(target);
  }
});
ui.disconnect.addEventListener("click", async () => {
  await disconnectCurrent();
  log("Disconnected without stopping audio");
});

let renderState = null;

export function initConnection(onState) {
    renderState = onState;
  initAndroidPermissions({ ui, log });
  if (transportHost.environment === HOST_ENVIRONMENT.NATIVE) {
    remembered = readRememberedDevice(safeStorage());
    setRememberedDevice(remembered);
    if (remembered) {
      ui.reconnect.title = `Reconnect to ${remembered.name}`;
      log(`Reconnect is available for ${remembered.name}`, "warn");
    }
  }
  setStatus("Disconnected");
  if (!transportHost.available(TRANSPORT_KIND.BLUETOOTH)) {
    ui.bleConnect.disabled = true;
    ui.bleConnect.title =
      transportHost.unavailableReason(TRANSPORT_KIND.BLUETOOTH);
    if (androidHost()) {
      setStatus("Bluetooth not available in this build", "bad");
    }
    log(transportHost.unavailableReason(TRANSPORT_KIND.BLUETOOTH), "bad");
}
if (!transportHost.has(TRANSPORT_KIND.SERIAL)) {
  ui.serialConnect.hidden = true;
  ui.serialConnect.disabled = true;
  ui.serialConnect.title =
    transportHost.unavailableReason(TRANSPORT_KIND.SERIAL);
} else if (!transportHost.available(TRANSPORT_KIND.SERIAL)) {
  ui.serialConnect.disabled = true;
  ui.serialConnect.title =
    transportHost.unavailableReason(TRANSPORT_KIND.SERIAL);
  log(transportHost.unavailableReason(TRANSPORT_KIND.SERIAL), "bad");
}
refreshReconnect();
log(transportHost.has(TRANSPORT_KIND.SERIAL)
  ? "Ready. Connect over Bluetooth or Serial."
  : "Ready. Connect over Bluetooth.");
if (globalThis.document &&
    typeof globalThis.document.addEventListener === "function") {
  globalThis.document.addEventListener("visibilitychange", handleVisibilityChange);
}
}
