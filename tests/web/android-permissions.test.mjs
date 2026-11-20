// Android permission surface tests.
//
// These run without Android hardware or the Tauri runtime. The controller is
// given a fake command caller, so granted, denied and permanently-denied states
// are covered as ordinary application behaviour.
import assert from "node:assert/strict";
import test from "node:test";
import {
  ANDROID_PERMISSION_COMMANDS,
  ANDROID_TRANSPORT_NOTE,
  describeAndroidPermission,
  initAndroidPermissions,
  isAndroidUserAgent,
} from "../../web/src/app/android-permissions.js";

const ANDROID_UA = "Mozilla/5.0 (Linux; Android 14; Pixel 8) AppleWebKit/537.36";
const DESKTOP_UA = "Mozilla/5.0 (Windows NT 10.0; Win64; x64)";

function fakeElement() {
  const handlers = new Map();
  return {
    hidden: false,
    disabled: false,
    textContent: "",
    className: "",
    handlers,
    addEventListener(type, handler) {
      if (!handlers.has(type)) {
        handlers.set(type, []);
      }
      handlers.get(type).push(handler);
    },
    click() {
      for (const handler of handlers.get("click") ?? []) {
        handler();
      }
    },
  };
}

function fakeUi() {
  return {
    androidPermissions: fakeElement(),
    androidPermissionMessage: fakeElement(),
    androidPermissionGrant: fakeElement(),
    androidPermissionSettings: fakeElement(),
    androidTransportNote: fakeElement(),
  };
}

function androidScope(userAgent = ANDROID_UA) {
  return {
    navigator: { userAgent },
    document: {
      hidden: false,
      addEventListener() {},
    },
  };
}

function status(overrides = {}) {
  return {
    supported: true,
    sdkInt: 36,
    required: ["bluetooth"],
    permissionLabel: "Nearby devices",
    state: "prompt",
    bluetooth: "prompt",
    location: "prompt",
    canRequest: true,
    permanentlyDenied: false,
    ...overrides,
  };
}

function flush() {
  return new Promise((resolve) => {
    setTimeout(resolve, 0);
  });
}

test("the Android command surface, not the user agent, activates the panel",
  async () => {
    assert.equal(isAndroidUserAgent(ANDROID_UA), true);
    assert.equal(isAndroidUserAgent(DESKTOP_UA), false);
    assert.equal(isAndroidUserAgent(undefined), false);

    const ui = fakeUi();
    const controller = initAndroidPermissions({
      scope: androidScope(DESKTOP_UA),
      ui,
      invoke: async () => {
        throw new Error("Command android_ble_permission_status not found");
      },
    });

    assert.ok(controller);
    await flush();
    assert.equal(ui.androidPermissions.hidden, true);
  });

test("the rationale is shown and the prompt state offers the system request",
  async () => {
    const calls = [];
    const ui = fakeUi();
    const controller = initAndroidPermissions({
      scope: androidScope(),
      ui,
      invoke: async (command) => {
        calls.push(command);
        return status();
      },
    });

    await flush();
    assert.equal(ui.androidPermissions.hidden, false);
    assert.equal(ui.androidPermissionGrant.hidden, false);
    assert.equal(ui.androidPermissionSettings.hidden, true);
    assert.match(ui.androidPermissionMessage.textContent, /Bluetooth permission is required/);
    assert.match(ui.androidPermissionMessage.textContent, /Nearby devices/);
    assert.equal(ui.androidTransportNote.textContent, ANDROID_TRANSPORT_NOTE);
    assert.deepEqual(calls, [ANDROID_PERMISSION_COMMANDS.status]);
  });

test("granting through the request command updates the persistent message",
  async () => {
    const calls = [];
    const ui = fakeUi();
    let granted = false;
    const controller = initAndroidPermissions({
      scope: androidScope(),
      ui,
      invoke: async (command) => {
        calls.push(command);
        if (command === ANDROID_PERMISSION_COMMANDS.request) {
          granted = true;
        }
        return status(granted
          ? { state: "granted", bluetooth: "granted", canRequest: false }
          : {});
      },
    });

    await flush();
    ui.androidPermissionGrant.click();
    await flush();

    assert.deepEqual(calls, [
      ANDROID_PERMISSION_COMMANDS.status,
      ANDROID_PERMISSION_COMMANDS.request,
    ]);
    assert.match(ui.androidPermissionMessage.textContent,
      /Bluetooth permission granted: Nearby devices/);
    assert.match(ui.androidPermissionMessage.textContent,
      /connects over native Bluetooth/);
    assert.doesNotMatch(ui.androidPermissionMessage.textContent,
      /not available in this Android build/);
    assert.equal(ui.androidPermissionMessage.className,
      "android-permission-message good");
    assert.equal(ui.androidPermissionGrant.hidden, true);
    assert.equal(ui.androidPermissionSettings.hidden, true);
  });

test("a permanent denial keeps an actionable message and opens app settings",
  async () => {
    const calls = [];
    const ui = fakeUi();
    const controller = initAndroidPermissions({
      scope: androidScope(),
      ui,
      invoke: async (command) => {
        calls.push(command);
        return status({
          state: "denied",
          bluetooth: "denied",
          canRequest: false,
          permanentlyDenied: true,
        });
      },
    });

    await flush();
    assert.match(ui.androidPermissionMessage.textContent,
      /Bluetooth permission is blocked/);
    assert.match(ui.androidPermissionMessage.textContent,
      /Settings > Apps > DRIFT Controller > Permissions/);
    assert.match(ui.androidPermissionMessage.textContent, /Nearby devices/);
    assert.equal(ui.androidPermissionMessage.className,
      "android-permission-message bad");
    assert.equal(ui.androidPermissionGrant.hidden, true);
    assert.equal(ui.androidPermissionSettings.hidden, false);

    ui.androidPermissionSettings.click();
    await flush();
    assert.deepEqual(calls, [
      ANDROID_PERMISSION_COMMANDS.status,
      ANDROID_PERMISSION_COMMANDS.settings,
    ]);
    assert.equal(ui.androidPermissionSettings.hidden, false,
      "the settings path stays available after returning to the app");
  });

test("API 30 asks for location solely because scanning needs it", () => {
  const view = describeAndroidPermission(status({
    sdkInt: 30,
    required: ["location"],
    permissionLabel: "Location (used only to scan for Bluetooth instruments)",
  }));

  assert.equal(view.canRequest, true);
  assert.match(view.message, /Location \(used only to scan/);
  assert.equal(view.granted, false);
});

test("a browser Android page keeps the panel hidden without the installed app",
  () => {
    const ui = fakeUi();
    const controller = initAndroidPermissions({
      scope: androidScope(),
      ui,
      // No invoke function is available outside the Tauri shell.
    });

    assert.equal(controller, null);
    assert.equal(ui.androidPermissions.hidden, true);
  });
