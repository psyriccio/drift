//! Tauri command surface for the native Bluetooth bridge.
//!
//! # IPC conventions
//!
//! Tauri's default argument convention is used, so JavaScript passes every
//! named argument in camelCase:
//!
//! - `ble_scan({ service, timeoutMs })`
//! - `ble_connect({ service, command, stateUuid, deviceId, onBytes })`
//! - `ble_send(frame)` where `frame` is a `Uint8Array`/`ArrayBuffer`, sent as the
//!   raw invoke body. It is deliberately not a named argument and not a JSON
//!   array.
//! - `ble_disconnect()` with no arguments.
//!
//! `onBytes` must be a `Channel<ArrayBuffer>` created on the JavaScript side:
//! each channel message is the raw bytes (`InvokeResponseBody::Raw`), not a
//! JSON array. The HELLO frame is delivered on this channel before the first
//! State notification.
//!
//! Tauri injects `AppHandle`, `State` and `Channel` arguments by type; they are
//! not part of the JavaScript argument object.

use std::time::Duration;

use tauri::ipc::{Channel, InvokeBody, InvokeResponseBody, Request};
use tauri::{AppHandle, State};
use uuid::Uuid;

use super::backend::{ConnectRequest, DeviceInfo};
use super::manager::BleManager;

/// Scans for instruments advertising `service` for `timeout_ms` milliseconds.
///
/// JavaScript: `invoke("ble_scan", { service, timeoutMs })`.
#[tauri::command]
pub async fn ble_scan(
    manager: State<'_, BleManager>,
    service: String,
    timeout_ms: u64,
) -> Result<Vec<DeviceInfo>, String> {
    let service = parse_uuid("DRIFT service", &service)?;
    manager
        .scan(service, Duration::from_millis(timeout_ms))
        .await
}

/// Connects to an instrument and starts the inbound byte channel.
///
/// JavaScript: `invoke("ble_connect", { service, command, stateUuid, deviceId, onBytes })`.
/// `deviceId` may be omitted to use the first instrument advertising `service`.
#[tauri::command]
pub async fn ble_connect(
    manager: State<'_, BleManager>,
    app: AppHandle,
    service: String,
    command: String,
    state_uuid: String,
    device_id: Option<String>,
    on_bytes: Channel<InvokeResponseBody>,
) -> Result<DeviceInfo, String> {
    let request = ConnectRequest {
        device_id: device_id.filter(|id| !id.trim().is_empty()),
        service: parse_uuid("DRIFT service", &service)?,
        command: parse_uuid("DRIFT command", &command)?,
        state: parse_uuid("DRIFT state", &state_uuid)?,
    };

    manager.connect(request, app, on_bytes).await
}

/// Writes one protocol frame with response.
///
/// Desktop uses `invoke("ble_send", new Uint8Array(frame))`, so the frame
/// arrives as the raw invoke body. Android's webview IPC cannot carry a raw
/// request body, so the adapter sends `invoke("ble_send", { frame: base64 })`
/// and the single field is decoded here. Both paths produce the same bytes and
/// neither is a JSON array of numbers.
#[tauri::command]
pub async fn ble_send(manager: State<'_, BleManager>, request: Request<'_>) -> Result<(), String> {
    let frame = frame_body(request.body())?;
    if frame.is_empty() {
        return Err("Cannot send an empty DRIFT frame.".to_string());
    }
    manager.send(&frame).await
}

/// Closes the current link. Idempotent, and never emits `ble-disconnected`.
///
/// JavaScript: `invoke("ble_disconnect")`.
#[tauri::command]
pub async fn ble_disconnect(manager: State<'_, BleManager>) -> Result<(), String> {
    manager.disconnect().await
}

fn parse_uuid(label: &str, value: &str) -> Result<Uuid, String> {
    Uuid::parse_str(value.trim())
        .map_err(|_| format!("The {label} identifier is not a valid UUID: {value:?}."))
}

/// Decodes either the desktop raw body or the Android base64 field.
fn frame_body(body: &InvokeBody) -> Result<Vec<u8>, String> {
    match body {
        InvokeBody::Raw(bytes) => Ok(bytes.clone()),
        InvokeBody::Json(value) => {
            let encoded = value
                .get("frame")
                .and_then(|value| value.as_str())
                .ok_or_else(|| {
                    "ble_send expects a raw binary frame or an object with a base64 \
                     `frame` string. Desktop passes a Uint8Array/ArrayBuffer; Android \
                     passes the base64 field."
                        .to_string()
                })?;
            use base64::Engine as _;
            base64::engine::general_purpose::STANDARD
                .decode(encoded)
                .map_err(|_| "The DRIFT frame is not valid base64.".to_string())
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    const SERVICE: &str = "0000a000-0000-1000-8000-00805f9b34fb";

    #[test]
    fn parses_a_full_uuid_and_trims_whitespace() {
        assert_eq!(
            parse_uuid("DRIFT service", &format!("  {SERVICE}  ")).unwrap(),
            Uuid::parse_str(SERVICE).unwrap()
        );
    }

    #[test]
    fn uuid_error_names_the_identifier_and_value() {
        let error = parse_uuid("DRIFT state", "not-a-uuid").unwrap_err();

        assert_eq!(
            error,
            "The DRIFT state identifier is not a valid UUID: \"not-a-uuid\"."
        );
    }

    #[test]
    fn raw_body_accepts_binary_frames() {
        let body = InvokeBody::Raw(vec![0xAA, 0x01, 0x00]);

        assert_eq!(frame_body(&body).unwrap(), vec![0xAA, 0x01, 0x00]);
    }

    #[test]
    fn json_body_accepts_the_android_base64_field() {
        use base64::Engine as _;
        let encoded = base64::engine::general_purpose::STANDARD.encode([0xAA, 0x01, 0x00]);
        let body: InvokeBody = serde_json::json!({ "frame": encoded }).into();

        assert_eq!(frame_body(&body).unwrap(), vec![0xAA, 0x01, 0x00]);
    }

    #[test]
    fn json_body_rejects_arrays_with_an_actionable_message() {
        let body: InvokeBody = serde_json::json!([0xAA, 0x01, 0x00]).into();

        let error = frame_body(&body).unwrap_err();

        assert!(error.contains("base64"));
        assert!(error.contains("Uint8Array"));
    }

    #[test]
    fn json_body_rejects_invalid_base64() {
        let body: InvokeBody = serde_json::json!({ "frame": "not base64!" }).into();

        assert!(frame_body(&body).unwrap_err().contains("valid base64"));
    }
}
