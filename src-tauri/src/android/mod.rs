//! Android shell integration: Bluetooth permission state and request.
//!
//! The Kotlin plugin in the generated Android project (`BlePermissionsPlugin`)
//! declares the platform permission groups. Tauri's plugin base implements
//! `checkPermissions` and `requestPermissions`, including the difference
//! between a denial that can ask again and a permanent denial.
//!
//! These three app commands are the stable JavaScript surface. They are
//! registered only on Android so desktop builds keep their original command
//! list:
//!
//! - `android_ble_permission_status`
//! - `android_ble_request_permissions`
//! - `android_ble_open_settings`
//!
//! Platform rule: API 31 and newer request `BLUETOOTH_SCAN` plus
//! `BLUETOOTH_CONNECT`; API 30 and older request fine location solely because
//! scanning needs it. The command reports which rule applied so the surface can
//! show the matching rationale.

use std::collections::HashMap;

use serde::{Deserialize, Serialize};
use tauri::plugin::{Builder, PluginHandle, TauriPlugin};
use tauri::{Manager, Runtime, State};

/// Permission group aliases declared by the Kotlin plugin annotation.
const BLUETOOTH_ALIAS: &str = "bluetooth";
const LOCATION_ALIAS: &str = "location";

/// Android 12 (API 31) introduced the Bluetooth scan/connect runtime group.
const BLUETOOTH_RUNTIME_API: i32 = 31;

pub struct AndroidPermissions<R: Runtime>(PluginHandle<R>);

/// Registers the Kotlin plugin and keeps its handle in managed state.
pub fn permission_plugin<R: Runtime>() -> TauriPlugin<R> {
    Builder::new("drift-ble-permissions")
        .setup(|app, api| {
            let handle =
                api.register_android_plugin("dev.drift.controller", "BlePermissionsPlugin")?;
            app.manage(AndroidPermissions(handle));
            Ok(())
        })
        .build()
}

/// Permission state as the surface sees it. Values use Tauri's permission
/// vocabulary: `granted`, `prompt`, `prompt-with-rationale` and `denied`
/// (permanently denied).
#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct BlePermissionStatus {
    pub supported: bool,
    pub sdk_int: i32,
    /// Permission groups relevant on this platform version.
    pub required: Vec<String>,
    /// Human-readable name of the runtime permission the user will see.
    pub permission_label: String,
    /// Combined state of the relevant group.
    pub state: String,
    /// Raw state of the API 31+ scan/connect group.
    pub bluetooth: String,
    /// Raw state of the fine-location group used on API 30 and older.
    pub location: String,
    /// Whether the app can still show the system dialog.
    pub can_request: bool,
    /// Whether only system settings can restore the permission.
    pub permanently_denied: bool,
}

#[derive(Debug, Deserialize)]
struct SdkInfo {
    #[serde(rename = "sdkInt")]
    sdk_int: i32,
}

#[tauri::command]
pub async fn android_ble_permission_status(
    permissions: State<'_, AndroidPermissions<tauri::Wry>>,
) -> Result<BlePermissionStatus, String> {
    let sdk_int = sdk_int(&permissions.0).await?;
    let states = check_permissions(&permissions.0).await?;
    Ok(summarize(sdk_int, &states))
}

#[tauri::command]
pub async fn android_ble_request_permissions(
    permissions: State<'_, AndroidPermissions<tauri::Wry>>,
) -> Result<BlePermissionStatus, String> {
    let sdk_int = sdk_int(&permissions.0).await?;
    let alias = relevant_alias(sdk_int);
    let payload = serde_json::json!({ "permissions": [alias] });
    let states: HashMap<String, String> = permissions
        .0
        .run_mobile_plugin_async("requestPermissions", payload)
        .await
        .map_err(|error| format!("Could not request Android Bluetooth permission: {error}"))?;
    Ok(summarize(sdk_int, &states))
}

#[tauri::command]
pub async fn android_ble_open_settings(
    permissions: State<'_, AndroidPermissions<tauri::Wry>>,
) -> Result<(), String> {
    permissions
        .0
        .run_mobile_plugin_async("openAppSettings", ())
        .await
        .map_err(|error| format!("Could not open Android application settings: {error}"))
}

async fn sdk_int<R: Runtime>(handle: &PluginHandle<R>) -> Result<i32, String> {
    let info: SdkInfo = handle
        .run_mobile_plugin_async("sdkInt", ())
        .await
        .map_err(|error| format!("Could not read the Android API level: {error}"))?;
    Ok(info.sdk_int)
}

async fn check_permissions<R: Runtime>(
    handle: &PluginHandle<R>,
) -> Result<HashMap<String, String>, String> {
    handle
        .run_mobile_plugin_async("checkPermissions", ())
        .await
        .map_err(|error| format!("Could not read the Android Bluetooth permission state: {error}"))
}

fn relevant_alias(sdk_int: i32) -> &'static str {
    if sdk_int >= BLUETOOTH_RUNTIME_API {
        BLUETOOTH_ALIAS
    } else {
        LOCATION_ALIAS
    }
}

fn summarize(sdk_int: i32, states: &HashMap<String, String>) -> BlePermissionStatus {
    let bluetooth = states
        .get(BLUETOOTH_ALIAS)
        .cloned()
        .unwrap_or_else(|| "prompt".to_string());
    let location = states
        .get(LOCATION_ALIAS)
        .cloned()
        .unwrap_or_else(|| "prompt".to_string());
    let modern = sdk_int >= BLUETOOTH_RUNTIME_API;
    let state = if modern {
        bluetooth.clone()
    } else {
        location.clone()
    };
    let required = if modern {
        vec![BLUETOOTH_ALIAS.to_string()]
    } else {
        vec![LOCATION_ALIAS.to_string()]
    };
    let permission_label = if modern {
        "Nearby devices".to_string()
    } else {
        "Location (used only to scan for Bluetooth instruments)".to_string()
    };

    BlePermissionStatus {
        supported: true,
        sdk_int,
        required,
        permission_label,
        can_request: state == "prompt" || state == "prompt-with-rationale",
        permanently_denied: state == "denied",
        state,
        bluetooth,
        location,
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn states(bluetooth: &str, location: &str) -> HashMap<String, String> {
        HashMap::from([
            (BLUETOOTH_ALIAS.to_string(), bluetooth.to_string()),
            (LOCATION_ALIAS.to_string(), location.to_string()),
        ])
    }

    #[test]
    fn api_31_uses_scan_and_connect_state_only() {
        let status = summarize(36, &states("prompt", "denied"));

        assert_eq!(status.required, vec!["bluetooth"]);
        assert_eq!(status.state, "prompt");
        assert!(status.can_request);
        assert!(!status.permanently_denied);
    }

    #[test]
    fn api_30_uses_location_solely_for_scanning() {
        let status = summarize(30, &states("denied", "granted"));

        assert_eq!(status.required, vec!["location"]);
        assert_eq!(status.state, "granted");
        assert!(status.permission_label.contains("scan"));
        assert!(!status.can_request);
    }

    #[test]
    fn a_permanent_denial_points_at_settings() {
        let status = summarize(36, &states("denied", "granted"));

        assert!(status.permanently_denied);
        assert!(!status.can_request);
    }

    #[test]
    fn a_denial_with_rationale_can_ask_again() {
        let status = summarize(36, &states("prompt-with-rationale", "prompt"));

        assert!(status.can_request);
        assert!(!status.permanently_denied);
    }
}
