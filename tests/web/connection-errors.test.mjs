import assert from "node:assert/strict";
import test from "node:test";
import {
  ANDROID_PERMISSION_HINT,
  connectionFailureMessage,
  isPermissionMessage,
} from "../../web/src/app/connection-errors.js";

test("connection errors: a denied Android permission points to system settings",
  () => {
    const message = connectionFailureMessage(
      new Error("Bluetooth scan permission denied"),
      { android: true },
    );
    assert.match(message, /^Bluetooth scan permission denied/,
      "the bridge message stays the first thing the user reads");
    assert.ok(message.includes(ANDROID_PERMISSION_HINT));
    assert.match(message, /Android Settings/);
    assert.match(message, /Nearby devices/);
  });

test("connection errors: only permission failures gain the Android hint", () => {
  assert.equal(connectionFailureMessage(
    new Error("The selected DRIFT instrument is no longer visible."),
    { android: true },
  ), "The selected DRIFT instrument is no longer visible.");

  assert.equal(connectionFailureMessage(
    new Error("Bluetooth scan permission denied"),
    { android: false },
  ), "Bluetooth scan permission denied");

  assert.equal(connectionFailureMessage("", { android: true }),
    "The Bluetooth connection failed");
  assert.equal(connectionFailureMessage(
    { message: "not authorized to scan" },
    { android: true },
  ).includes(ANDROID_PERMISSION_HINT), true);
});

test("connection errors: permission detection covers the platform vocabulary",
  () => {
    assert.equal(isPermissionMessage("Permission denied"), true);
    assert.equal(isPermissionMessage("Bluetooth is not authorized"), true);
    assert.equal(isPermissionMessage("SecurityException: scan not allowed"),
      true);
    assert.equal(isPermissionMessage("The instrument is out of range"), false);
    assert.equal(isPermissionMessage(""), false);
  });
