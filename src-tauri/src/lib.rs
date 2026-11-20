// DRIFT Controller application entry point.
//
// The crate is both the desktop binary and the Android shared library. Keeping
// the builder here means the desktop `main` and the Android `mobile_entry_point`
// start exactly the same shell, command surface and managed state.

mod ble;

#[cfg(target_os = "android")]
mod android;

/// Starts the DRIFT control surface.
///
/// Desktop uses this from `src/main.rs`; Android calls it through the
/// `mobile_entry_point` generated JNI entry.
#[cfg_attr(mobile, tauri::mobile_entry_point)]
pub fn run() {
    let builder = tauri::Builder::default()
        .manage(ble::BleManager::platform())
        .invoke_handler(tauri::generate_handler![
            ble::commands::ble_scan,
            ble::commands::ble_connect,
            ble::commands::ble_send,
            ble::commands::ble_disconnect,
            #[cfg(target_os = "android")]
            android::android_ble_permission_status,
            #[cfg(target_os = "android")]
            android::android_ble_request_permissions,
            #[cfg(target_os = "android")]
            android::android_ble_open_settings,
        ]);

    #[cfg(target_os = "android")]
    let builder = builder.plugin(android::permission_plugin());

    builder
        .run(tauri::generate_context!())
        .expect("failed to run DRIFT Controller");
}
