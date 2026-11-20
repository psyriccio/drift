// Device picker: an accessible modal list of scanned DRIFT instruments.
//
// The picker owns only presentation and focus. It never scans and never
// connects; the connection module decides which device list to show and what
// to do with the chosen DeviceInfo.

const FOCUSABLE = [
  "button:not([disabled])",
  "[href]",
  "input:not([disabled])",
  "select:not([disabled])",
  "textarea:not([disabled])",
  "[tabindex]:not([tabindex='-1'])",
].join(", ");

/**
 * Format the signal strength shown next to an instrument name.
 *
 * @param {{ rssi?: number }} device
 * @returns {string}
 */
export function signalText(device) {
  const rssi = Number(device && device.rssi);
  if (Number.isFinite(rssi)) {
    return `${Math.round(rssi)} dBm`;
  }
  return "signal unknown";
}

/**
 * Create a picker bound to the template elements.
 *
 * @param {object} elements
 * @param {HTMLElement} elements.dialog outer modal container
 * @param {HTMLElement} elements.list `<ul>` that receives one button per device
 * @param {HTMLElement} elements.cancel Cancel button
 * @param {() => HTMLElement | null} [elements.returnFocus]
 * @param {Document} [elements.document]
 */
export function createDevicePicker({
  dialog,
  list,
  cancel,
  returnFocus = () => null,
  document: doc = globalThis.document,
}) {
  let pending = null;
  let devicesById = new Map();

  function finish(device) {
    const resolve = pending;
    pending = null;
    if (!resolve) {
      return;
    }
    dialog.hidden = true;
    list.replaceChildren();
    devicesById = new Map();
    const target = returnFocus();
    if (target && typeof target.focus === "function") {
      target.focus();
    }
    resolve(device);
  }

  function focusFirst() {
    const first = list.querySelector("button[data-device-id]") || cancel;
    if (first && typeof first.focus === "function") {
      first.focus();
    }
  }

  function onKeydown(event) {
    if (dialog.hidden) {
      return;
    }
    if (event.key === "Escape") {
      event.preventDefault();
      finish(null);
      return;
    }
    if (event.key !== "Tab") {
      return;
    }
    const items = [...dialog.querySelectorAll(FOCUSABLE)]
      .filter((element) => !element.hidden);
    if (items.length === 0) {
      return;
    }
    const first = items[0];
    const last = items[items.length - 1];
    const active = doc.activeElement;
    const inside = dialog.contains(active);
    if (event.shiftKey && (!inside || active === first)) {
      event.preventDefault();
      last.focus();
    } else if (!event.shiftKey && (!inside || active === last)) {
      event.preventDefault();
      first.focus();
    }
  }

  function onListClick(event) {
    const button = event.target.closest &&
      event.target.closest("button[data-device-id]");
    if (!button) {
      return;
    }
    finish(devicesById.get(button.dataset.deviceId) || null);
  }

  list.addEventListener("click", onListClick);
  cancel.addEventListener("click", () => finish(null));
  dialog.addEventListener("keydown", onKeydown);
  dialog.addEventListener("click", (event) => {
    if (event.target === dialog) {
      finish(null);
    }
  });

  /**
   * Show the list and resolve with the chosen DeviceInfo, or null when the
   * user cancels with Cancel, Escape or a click on the backdrop.
   *
   * @param {Array<{ id: string, name: string, rssi?: number }>} devices
   * @returns {Promise<{ id: string, name: string, rssi?: number } | null>}
   */
  function choose(devices) {
    if (pending) {
      finish(null);
    }
    devicesById = new Map(devices.map((device) => [device.id, device]));
    list.replaceChildren();
    for (const device of devices) {
      const item = doc.createElement("li");
      const button = doc.createElement("button");
      button.type = "button";
      button.dataset.deviceId = device.id;
      button.setAttribute(
        "aria-label",
        `${device.name}. Signal strength ${signalText(device)}.`,
      );
      const name = doc.createElement("span");
      name.className = "device-name";
      name.textContent = device.name;
      const signal = doc.createElement("span");
      signal.className = "device-rssi";
      signal.textContent = signalText(device);
      button.append(name, signal);
      item.append(button);
      list.append(item);
    }
    return new Promise((resolve) => {
      pending = resolve;
      dialog.hidden = false;
      focusFirst();
    });
  }

  return {
    choose,
    get open() {
      return !dialog.hidden;
    },
  };
}
