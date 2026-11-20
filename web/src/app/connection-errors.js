// English connection failure messages.
//
// The native bridge already returns actionable text. This module only appends
// the Android recovery path when the failure is a denied Bluetooth permission,
// so the existing message vocabulary is kept rather than replaced.

const PERMISSION_PATTERN =
  /permission|denied|not allowed|not authorized|unauthori[sz]ed|security/i;

/** Android path shown after a denied scan or connect permission. */
export const ANDROID_PERMISSION_HINT =
  "Open Android Settings > Apps > DRIFT Controller > Permissions and allow " +
  "Nearby devices and Bluetooth, then try again.";

/**
 * True when the bridge message looks like a denied platform permission.
 *
 * @param {string} message
 * @returns {boolean}
 */
export function isPermissionMessage(message) {
  return PERMISSION_PATTERN.test(String(message || ""));
}

/**
 * Turn a bridge failure into the message shown in the surface log.
 *
 * @param {unknown} error
 * @param {{ android?: boolean }} [options]
 * @returns {string}
 */
export function connectionFailureMessage(error, { android = false } = {}) {
  const raw = error && typeof error === "object" && "message" in error
    ? error.message
    : error;
  const message = String(raw ?? "").trim() || "The Bluetooth connection failed";
  if (android && isPermissionMessage(message)) {
    return `${message} ${ANDROID_PERMISSION_HINT}`;
  }
  return message;
}
