// Host seam between the application and a concrete control transport.
//
// A browser gets the Web Bluetooth and Web Serial adapters. A native shell is
// detected by its bridge globals and gets the native Bluetooth adapter; Serial
// is not shipped in the application. A native shell without usable Tauri
// internals still reports Bluetooth as unavailable rather than pretending the
// browser API is present.
import { BrowserBluetoothAdapter } from "./browser-bluetooth.js";
import { BrowserSerialAdapter } from "./browser-serial.js";
import {
  HOST_ENVIRONMENT,
  TRANSPORT_KIND,
} from "./contract.js";
import { NativeBluetoothAdapter } from "./native-bridge.js";

const BLUETOOTH_REASON =
  "Web Bluetooth is unavailable in this browser or context";
const SERIAL_REASON = "Web Serial is unavailable in this browser or context";
const NATIVE_BLUETOOTH_REASON =
  "The native Bluetooth bridge is not available in this build";
const NATIVE_SERIAL_REASON = "Serial is not available in the application";

export function detectHostEnvironment(scope = globalThis) {
  if (scope && (scope.__TAURI_INTERNALS__ || scope.__DRIFT_BRIDGE__)) {
    return HOST_ENVIRONMENT.NATIVE;
  }
  return HOST_ENVIRONMENT.BROWSER;
}

export function createTransportHost(scope = globalThis) {
  const environment = detectHostEnvironment(scope);
  if (environment === HOST_ENVIRONMENT.NATIVE) {
    const internals = scope ? scope.__TAURI_INTERNALS__ : null;
    const bridge = internals &&
      typeof internals.invoke === "function" &&
      typeof internals.transformCallback === "function"
      ? internals
      : null;
    // Android uses the same btleplug bridge as the desktop builds. The native
    // GATT link is initialised lazily by the Rust manager before the first
    // scan, so no platform branch is needed here.
    const bluetoothUsable = Boolean(bridge);
    const bluetoothReason = NATIVE_BLUETOOTH_REASON;
    return {
      environment,
      kinds: Object.freeze([TRANSPORT_KIND.BLUETOOTH]),
      has(kind) {
        return kind === TRANSPORT_KIND.BLUETOOTH;
      },
      available(kind) {
        return kind === TRANSPORT_KIND.BLUETOOTH && bluetoothUsable;
      },
      unavailableReason(kind) {
        return kind === TRANSPORT_KIND.SERIAL
          ? NATIVE_SERIAL_REASON
          : bluetoothReason;
      },
      create(kind) {
        if (kind === TRANSPORT_KIND.SERIAL) {
          throw new Error(NATIVE_SERIAL_REASON);
        }
        if (kind !== TRANSPORT_KIND.BLUETOOTH) {
          throw new Error(`Unknown control transport: ${kind}`);
        }
        if (!bluetoothUsable) {
          throw new Error(bluetoothReason);
        }
        return new NativeBluetoothAdapter(bridge);
      },
    };
  }

  const navigator = scope && scope.navigator ? scope.navigator : null;
  const bluetooth = navigator ? navigator.bluetooth : null;
  const serial = navigator ? navigator.serial : null;
  return {
    environment,
    kinds: Object.freeze([TRANSPORT_KIND.BLUETOOTH, TRANSPORT_KIND.SERIAL]),
    has(kind) {
      return kind === TRANSPORT_KIND.BLUETOOTH ||
        kind === TRANSPORT_KIND.SERIAL;
    },
    available(kind) {
      if (kind === TRANSPORT_KIND.BLUETOOTH) {
        return Boolean(bluetooth);
      }
      if (kind === TRANSPORT_KIND.SERIAL) {
        return Boolean(serial);
      }
      return false;
    },
    unavailableReason(kind) {
      return kind === TRANSPORT_KIND.SERIAL
        ? SERIAL_REASON
        : BLUETOOTH_REASON;
    },
    create(kind) {
      if (kind === TRANSPORT_KIND.BLUETOOTH) {
        return new BrowserBluetoothAdapter(bluetooth);
      }
      if (kind === TRANSPORT_KIND.SERIAL) {
        return new BrowserSerialAdapter(serial);
      }
      throw new Error(`Unknown control transport: ${kind}`);
    },
  };
}
