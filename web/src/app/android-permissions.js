// Android Bluetooth permission rationale and runtime request.
//
// The panel is part of the built artifact but is shown only when the webview
// reports an Android user agent. The application asks the small in-repo Tauri
// plugin for the current state, shows a short rationale before the system
// dialog, and keeps a persistent recovery message when permission is denied.
//
// Command names are the documented Android surface:
//   android_ble_permission_status
//   android_ble_request_permissions
//   android_ble_open_settings
//
// The controller takes its command caller by injection so the DOM harness can
// exercise granted, denied and permanently-denied states without a device.

export const ANDROID_PERMISSION_COMMANDS = Object.freeze({
  status: "android_ble_permission_status",
  request: "android_ble_request_permissions",
  settings: "android_ble_open_settings",
});

export const ANDROID_TRANSPORT_NOTE =
  "The instrument connects over native Bluetooth and keeps playing if this " +
  "link drops.";

/**
 * True for the Android WebView and Android browsers.
 *
 * @param {string} userAgent
 * @returns {boolean}
 */
export function isAndroidUserAgent(userAgent) {
  return /Android/i.test(String(userAgent ?? ""));
}

/**
 * Turn a permission snapshot from the Rust shell into the text and controls
 * the panel shows. The function is pure so tests can cover every state.
 *
 * @param {{
 *   supported?: boolean,
 *   state?: string,
 *   permissionLabel?: string,
 * }} status
 * @returns {{
 *   granted: boolean,
 *   tone: "good" | "warn" | "bad",
 *   message: string,
 *   canRequest: boolean,
 *   canOpenSettings: boolean,
 * }}
 */
export function describeAndroidPermission(status) {
  if (!status || !status.supported) {
    return {
      granted: false,
      tone: "warn",
      canRequest: false,
      canOpenSettings: false,
      message: "Android Bluetooth permission is only available in the " +
        `installed DRIFT Controller application. ${ANDROID_TRANSPORT_NOTE}`,
    };
  }
  const label = status.permissionLabel || "Bluetooth";
  if (status.state === "granted") {
    return {
      granted: true,
      tone: "good",
      canRequest: false,
      canOpenSettings: false,
      message: `Bluetooth permission granted: ${label}. ${ANDROID_TRANSPORT_NOTE}`,
    };
  }
  if (status.state === "denied") {
    return {
      granted: false,
      tone: "bad",
      canRequest: false,
      canOpenSettings: true,
      message: "Bluetooth permission is blocked. Open Android Settings > " +
        `Apps > DRIFT Controller > Permissions, allow ${label}, then return ` +
        `to DRIFT Controller. ${ANDROID_TRANSPORT_NOTE}`,
    };
  }
  if (status.state === "prompt-with-rationale") {
    return {
      granted: false,
      tone: "warn",
      canRequest: true,
      canOpenSettings: false,
      message: `Bluetooth permission is required. Allow ${label} so DRIFT ` +
        "Controller can find and connect to your instrument.",
    };
  }
  return {
    granted: false,
    tone: "warn",
    canRequest: true,
    canOpenSettings: false,
    message: `Bluetooth permission is required. Android will ask for ` +
      `${label} so DRIFT Controller can find and connect to your instrument.`,
  };
}

function bridgeInvoke(scope) {
  const internals = scope && scope.__TAURI_INTERNALS__;
  if (internals && typeof internals.invoke === "function") {
    return (command, args) => Promise.resolve(internals.invoke(command, args));
  }
  return null;
}

function setHidden(element, hidden) {
  if (element) {
    element.hidden = hidden;
  }
}

/**
 * Mount the Android permission panel when the page runs on Android.
 *
 * @param {{
 *   scope?: object,
 *   ui: object,
 *   invoke?: (command: string, args?: object) => Promise<unknown>,
 *   log?: (message: string, kind?: string) => void,
 * }} options
 * @returns {null | {
 *   refresh: () => Promise<unknown>,
 *   request: () => Promise<unknown>,
 *   openSettings: () => Promise<void>,
 *   current: () => object | null,
 *   view: () => object | null,
 * }}
 */
export function initAndroidPermissions({
  scope = globalThis, ui, invoke, log = () => {},
} = {}) {
  const panel = ui && ui.androidPermissions;
  if (!panel) {
    return null;
  }
  const call = invoke || bridgeInvoke(scope);
  if (!call) {
    setHidden(panel, true);
    return null;
  }

  const grantButton = ui.androidPermissionGrant;
  const settingsButton = ui.androidPermissionSettings;
  const message = ui.androidPermissionMessage;
  const transportNote = ui.androidTransportNote;
  if (transportNote) {
    transportNote.textContent = ANDROID_TRANSPORT_NOTE;
  }

  let latest = null;
  let busy = false;

  function render(status) {
    latest = status || null;
    setHidden(panel, false);
    const view = describeAndroidPermission(status);
    if (message) {
      message.textContent = view.message;
      message.className = `android-permission-message ${view.tone}`;
    }
    setHidden(grantButton, !view.canRequest || !call);
    if (grantButton) {
      grantButton.disabled = !call || busy;
    }
    setHidden(settingsButton, !view.canOpenSettings || !call);
    if (settingsButton) {
      settingsButton.disabled = !call || busy;
    }
  }

  function failure(error) {
    setHidden(panel, false);
    const reason = error && error.message ? error.message : String(error);
    render({
      supported: true,
      state: "prompt",
      permissionLabel: "Bluetooth",
      error: reason,
    });
    if (message) {
      message.textContent = `Could not read the Android Bluetooth permission ` +
        `state: ${reason}. Open Android Settings > Apps > DRIFT Controller > ` +
        `Permissions and check that Bluetooth access is allowed.`;
      message.className = "android-permission-message bad";
    }
    setHidden(settingsButton, !call);
    if (settingsButton) {
      settingsButton.disabled = !call;
    }
  }

  function unsupported(error) {
    const reason = error && error.message ? error.message : String(error);
    return /not found|unknown command|not registered|not supported/i.test(reason);
  }

  async function refresh() {
    if (!call) {
      render({ supported: false });
      return null;
    }
    try {
      const status = await call(ANDROID_PERMISSION_COMMANDS.status);
      render(status);
      return status;
    } catch (error) {
      if (unsupported(error)) {
        // Desktop shells do not register the Android command; keep the panel
        // out of the surface there. The command itself is the platform probe,
        // so no fragile user-agent sniffing is needed.
        setHidden(panel, true);
        return null;
      }
      failure(error);
      return null;
    }
  }

  async function request() {
    if (!call || busy) {
      return latest;
    }
    busy = true;
    if (grantButton) {
      grantButton.disabled = true;
    }
    try {
      const status = await call(ANDROID_PERMISSION_COMMANDS.request);
      log("Android Bluetooth permission request completed", "warn");
      render(status);
      return status;
    } catch (error) {
      failure(error);
      return null;
    } finally {
      busy = false;
      if (grantButton) {
        grantButton.disabled = !call;
      }
      if (settingsButton) {
        settingsButton.disabled = !call;
      }
    }
  }

  async function openSettings() {
    if (!call) {
      return;
    }
    try {
      await call(ANDROID_PERMISSION_COMMANDS.settings);
    } catch (error) {
      failure(error);
    }
  }

  if (grantButton && typeof grantButton.addEventListener === "function") {
    grantButton.addEventListener("click", () => {
      request();
    });
  }
  if (settingsButton && typeof settingsButton.addEventListener === "function") {
    settingsButton.addEventListener("click", () => {
      openSettings();
    });
  }
  if (scope.document && typeof scope.document.addEventListener === "function") {
    scope.document.addEventListener("visibilitychange", () => {
      if (!scope.document.hidden) {
        refresh();
      }
    });
  }

  refresh();
  return {
    refresh,
    request,
    openSettings,
    current: () => latest,
    view: () => describeAndroidPermission(latest),
  };
}
