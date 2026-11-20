// Remembered instrument storage.
//
// Only the Bluetooth device id and its readable name are persisted. The
// storage object is injectable so the helper can be tested without a DOM and
// so a browser without usable localStorage degrades to "no remembered
// instrument" instead of throwing.

/** Key used for the last successfully connected instrument. */
export const REMEMBERED_DEVICE_KEY = "drift.controller.lastDevice";

const FALLBACK_NAME = "DRIFT instrument";

function normalise(value) {
  if (!value || typeof value !== "object") {
    return null;
  }
  const id = typeof value.id === "string" ? value.id.trim() : "";
  if (!id) {
    return null;
  }
  const name = typeof value.name === "string" && value.name.trim()
    ? value.name.trim()
    : FALLBACK_NAME;
  return Object.freeze({ id, name });
}

/**
 * Return a usable localStorage-like object, or null when the environment does
 * not expose one or access throws (private mode, disabled storage, SSR).
 *
 * @param {object} [scope]
 * @returns {Storage | null}
 */
export function safeStorage(scope = globalThis) {
  try {
    const storage = scope && scope.localStorage;
    return storage && typeof storage.getItem === "function" ? storage : null;
  } catch (error) {
    return null;
  }
}

/**
 * Read the last connected instrument. Resolves null for absent, unreadable or
 * malformed entries; a remembered device is never inferred from partial data.
 *
 * @param {Storage | null | undefined} storage
 * @returns {{ id: string, name: string } | null}
 */
export function readRememberedDevice(storage) {
  if (!storage || typeof storage.getItem !== "function") {
    return null;
  }
  let raw;
  try {
    raw = storage.getItem(REMEMBERED_DEVICE_KEY);
  } catch (error) {
    return null;
  }
  if (!raw) {
    return null;
  }
  let parsed;
  try {
    parsed = JSON.parse(raw);
  } catch (error) {
    return null;
  }
  return normalise(parsed);
}

/**
 * Persist the last connected instrument. Only `id` and `name` are stored, so a
 * signal strength from the scan never sticks to a remembered entry.
 *
 * @param {Storage | null | undefined} storage
 * @param {{ id: string, name?: string }} device
 * @returns {{ id: string, name: string } | null} the stored value, if valid
 */
export function rememberDevice(storage, device) {
  const entry = normalise(device);
  if (!entry) {
    return null;
  }
  if (storage && typeof storage.setItem === "function") {
    try {
      storage.setItem(REMEMBERED_DEVICE_KEY, JSON.stringify(entry));
    } catch (error) {
      // A full or disabled store must not fail the connection flow.
    }
  }
  return entry;
}
