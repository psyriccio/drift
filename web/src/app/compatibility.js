// Protocol compatibility: compares the protocol version compiled into the
// core with the range the instrument reports in its hello reply.
//
// A disagreement is explanatory only. It never disables controls, never
// disconnects and never sends Stop, a config frame or any other command.
import * as Core from "../core/index.js";
import { ui } from "./session.js";

/**
 * Describe the instrument range against the compiled protocol version.
 *
 * Returns null when the hello reply is absent or does not carry a usable
 * range, so a missing reply stays undecided rather than pretending to be
 * compatible.
 *
 * @param {{ protocolMin: number, protocolMax: number } | null} hello
 * @returns {{ version: number, min: number, max: number, compatible: boolean } | null}
 */
export function protocolCompatibility(hello) {
  if (!hello) {
    return null;
  }
  const min = Number(hello.protocolMin);
  const max = Number(hello.protocolMax);
  if (!Number.isInteger(min) || !Number.isInteger(max) ||
      min < 0 || max < 0 || min > max) {
    return null;
  }
  const version = Core.VERSION;
  return {
    version,
    min,
    max,
    compatible: version >= min && version <= max,
  };
}

/**
 * Text for the persistent warning banner. It names both the application
 * protocol version and the instrument range.
 *
 * @param {{ version: number, min: number, max: number }} status
 * @returns {string}
 */
export function protocolMismatchText(status) {
  return `DRIFT Controller uses application protocol version ` +
    `${status.version}, but the instrument reports protocol range ` +
    `${status.min}\u2013${status.max}. The surface stays available; ` +
    `undecodable frames are reported in Diagnostics.`;
}

/**
 * Show or clear the banner for the latest hello reply.
 *
 * @param {{ protocolMin: number, protocolMax: number } | null} hello
 */
export function applyProtocolCompatibility(hello) {
  const status = protocolCompatibility(hello);
  if (!status || status.compatible) {
    ui.protocolBanner.hidden = true;
    ui.protocolBannerText.textContent = "";
    return;
  }
  ui.protocolBannerText.textContent = protocolMismatchText(status);
  ui.protocolBanner.hidden = false;
}

export function clearProtocolCompatibility() {
  ui.protocolBanner.hidden = true;
  ui.protocolBannerText.textContent = "";
}
