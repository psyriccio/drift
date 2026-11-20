// Control-transport contract shared by every link to the instrument.
//
// This module is deliberately runtime-only constants and documentation: a
// transport adapter may depend on it, but it must never depend on DOM, protocol
// or application code. The application receives a transport from the host
// selector and talks to it through this shape alone.

/**
 * @typedef {Object} DeviceInfo
 * @property {string} id Stable identifier for the device in this session.
 * @property {string} name Human-readable device name.
 * @property {number} [rssi] Last observed signal strength, when available.
 */

/**
 * @typedef {Object} ControlTransport
 * @property {"bluetooth" | "serial"} kind Link family.
 * @property {number} maxSceneChunk Largest Scene payload passed to send().
 * @property {() => Promise<DeviceInfo | null>} pickDevice
 *   Ask the platform for a device. Resolves null when the user cancels.
 *   A picked device may be passed back to connect() for a manual reconnect in
 *   the same session.
 * @property {(() => Promise<Array<DeviceInfo>>) | undefined} [scanDevices]
 *   Optional enumeration for environments that can list instruments before a
 *   chooser is shown. The application uses it to build its own picker when
 *   present; the browser adapter keeps the system device chooser.
 * @property {(device?: DeviceInfo) => Promise<void>} connect
 *   Open the link. The returned promise settles after the platform connection
 *   and notification subscription are ready for traffic.
 * @property {() => Promise<void>} initialize
 *   Read the initial HELLO frame and deliver it to the registered receiver.
 * @property {(frame: Uint8Array) => Promise<void>} send
 *   Send one complete protocol frame. Calls are serialised by the adapter.
 * @property {(fn: ((bytes: Uint8Array) => void) | null) => void} setReceiver
 *   Register the callback for inbound bytes. Replaces any previous callback.
 * @property {() => Promise<void>} disconnect
 *   Close the link. Must not send Stop or change protocol state.
 * @property {(() => void) | null} [onDisconnect]
 *   Called once when the link drops without a local disconnect. The adapter
 *   never calls UI code, sends Stop or changes transport state itself.
 */

/** Link families understood by the application. */
export const TRANSPORT_KIND = Object.freeze({
  BLUETOOTH: "bluetooth",
  SERIAL: "serial",
});

/** Scene chunk sizes used by the browser adapters. */
export const MAX_SCENE_CHUNK = Object.freeze({
  bluetooth: 160,
  serial: 384,
});

/** Host environments the selector distinguishes. */
export const HOST_ENVIRONMENT = Object.freeze({
  BROWSER: "browser",
  NATIVE: "native",
});
