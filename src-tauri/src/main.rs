// Desktop entry point. The shell itself lives in `lib.rs` so the same builder
// can be started by Tauri's Android `mobile_entry_point`.
#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]

fn main() {
    drift_controller_lib::run();
}
