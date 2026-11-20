package dev.drift.controller

import android.Manifest
import android.app.Activity
import android.content.Intent
import android.net.Uri
import android.os.Build
import android.provider.Settings
import app.tauri.annotation.Command
import app.tauri.annotation.Permission
import app.tauri.annotation.TauriPlugin
import app.tauri.plugin.Invoke
import app.tauri.plugin.JSObject
import app.tauri.plugin.Plugin

/**
 * Minimal in-repo Android permission surface for the DRIFT shell.
 *
 * Tauri's plugin base supplies `checkPermissions` and `requestPermissions` for
 * the groups below, including the difference between a denial that can ask
 * again and a permanent denial. The Rust commands select one group:
 *
 * - API 31 and newer: BLUETOOTH_SCAN + BLUETOOTH_CONNECT ("bluetooth")
 * - API 30 and older: ACCESS_FINE_LOCATION only, for scanning ("location")
 *
 * `sdkInt` and `openAppSettings` are the two extra commands the Rust shell
 * needs; the settings action is the recovery path after a permanent denial.
 */
@TauriPlugin(
  permissions = [
    Permission(
      strings = [Manifest.permission.BLUETOOTH_SCAN, Manifest.permission.BLUETOOTH_CONNECT],
      alias = "bluetooth"
    ),
    Permission(
      strings = [Manifest.permission.ACCESS_FINE_LOCATION],
      alias = "location"
    )
  ]
)
class BlePermissionsPlugin(private val host: Activity) : Plugin(host) {
  @Command
  fun sdkInt(invoke: Invoke) {
    val result = JSObject()
    result.put("sdkInt", Build.VERSION.SDK_INT)
    invoke.resolve(result)
  }

  @Command
  fun openAppSettings(invoke: Invoke) {
    val intent = Intent(
      Settings.ACTION_APPLICATION_DETAILS_SETTINGS,
      Uri.fromParts("package", host.packageName, null)
    ).apply {
      addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
    }
    host.startActivity(intent)
    invoke.resolve()
  }
}
