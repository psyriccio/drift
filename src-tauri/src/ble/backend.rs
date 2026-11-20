//! Platform-neutral shape of a Bluetooth Low Energy control link.
//!
//! The manager never sees a platform type: a backend only has to discover
//! devices, open a link to one instrument and hand back a byte in/byte out
//! connection plus a notification stream. Replacing btleplug's Windows WinRT
//! backend with BlueZ or Android GATT therefore touches this module and its
//! implementation only.

use std::fmt;
use std::future::Future;
use std::pin::Pin;
use std::sync::Arc;
use std::time::Duration;

use serde::Serialize;
use uuid::Uuid;

/// A boxed, sendable future used by the backend traits.
pub type BackendFuture<'a, T> = Pin<Box<dyn Future<Output = Result<T, BleError>> + Send + 'a>>;

/// One instrument the platform can see during a scan.
///
/// The IPC shape is `{ id, name, rssi? }`: `rssi` is omitted when the platform
/// does not report a signal strength.
#[derive(Debug, Clone, PartialEq, Eq, Serialize)]
pub struct DeviceInfo {
    /// Stable identifier for the peripheral in this session.
    pub id: String,
    /// Advertised name, or a generic label when the platform has none.
    pub name: String,
    /// Last observed signal strength in dBm, when available.
    #[serde(skip_serializing_if = "Option::is_none")]
    pub rssi: Option<i16>,
}

/// A bridge failure with a message that is safe to show in the surface log.
#[derive(Debug, Clone)]
pub struct BleError {
    message: String,
}

impl BleError {
    pub fn new(message: impl Into<String>) -> Self {
        Self {
            message: message.into(),
        }
    }
}

impl fmt::Display for BleError {
    fn fmt(&self, formatter: &mut fmt::Formatter<'_>) -> fmt::Result {
        formatter.write_str(&self.message)
    }
}

impl std::error::Error for BleError {}

/// What the manager asks a backend for when opening a link.
#[derive(Debug, Clone)]
pub struct ConnectRequest {
    /// Peripheral id from an earlier scan, or `None` for the first match.
    pub device_id: Option<String>,
    /// DRIFT GATT service.
    pub service: Uuid,
    /// Command characteristic, readable for HELLO and writable with response.
    pub command: Uuid,
    /// State characteristic, subscribed for notifications.
    pub state: Uuid,
}

/// An open link plus everything the manager needs to run it.
pub struct Connected {
    /// Metadata for the peripheral that was actually chosen.
    pub device: DeviceInfo,
    /// The HELLO frame read from the command characteristic.
    pub hello: Vec<u8>,
    /// Byte in/byte out control link.
    pub link: Arc<dyn BleConnection>,
    /// Notification stream for the State characteristic.
    pub notifications: Box<dyn NotificationStream>,
}

/// A connected GATT link. All writes must be write-with-response.
pub trait BleConnection: Send + Sync {
    fn write_command<'a>(&'a self, bytes: &'a [u8]) -> BackendFuture<'a, ()>;
    fn disconnect<'a>(&'a self) -> BackendFuture<'a, ()>;
}

/// A stream of State characteristic values. `next` resolves `None` when the
/// underlying notification stream ends or the platform reports that the
/// peripheral dropped, which the manager treats as link loss.
pub trait NotificationStream: Send {
    fn next<'a>(&'a mut self) -> BackendFuture<'a, Option<Vec<u8>>>;
}

/// Platform seam. The only implementation shipped today is `btleplug`.
pub trait BleBackend: Send + Sync + 'static {
    fn scan<'a>(
        &'a self,
        timeout: Duration,
        service: Option<Uuid>,
    ) -> BackendFuture<'a, Vec<DeviceInfo>>;

    fn connect<'a>(&'a self, request: ConnectRequest) -> BackendFuture<'a, Connected>;
}

/// Runs a backend operation with a deadline and maps expiry to an English
/// message suitable for the surface log.
pub async fn with_timeout<T>(
    action: &str,
    timeout: Duration,
    future: impl Future<Output = Result<T, BleError>>,
) -> Result<T, BleError> {
    tokio::time::timeout(timeout, future).await.map_err(|_| {
        BleError::new(format!(
            "{action} timed out after {} seconds.",
            timeout.as_secs_f64()
        ))
    })?
}

#[cfg(test)]
mod tests {
    use std::time::Duration;

    use super::*;

    #[test]
    fn device_info_omits_unknown_signal_strength() {
        let info = DeviceInfo {
            id: "instrument-1".into(),
            name: "DRIFT".into(),
            rssi: None,
        };

        assert_eq!(
            serde_json::to_value(&info).unwrap(),
            serde_json::json!({ "id": "instrument-1", "name": "DRIFT" })
        );
    }

    #[test]
    fn device_info_serializes_signal_strength_when_known() {
        let info = DeviceInfo {
            id: "instrument-1".into(),
            name: "DRIFT".into(),
            rssi: Some(-64),
        };

        assert_eq!(
            serde_json::to_value(&info).unwrap(),
            serde_json::json!({ "id": "instrument-1", "name": "DRIFT", "rssi": -64 })
        );
    }

    #[tokio::test]
    async fn timed_out_operation_names_the_action() {
        let pending = std::future::pending::<Result<(), BleError>>();

        let error = with_timeout(
            "Connecting to the DRIFT instrument",
            Duration::from_millis(5),
            pending,
        )
        .await
        .unwrap_err();

        assert_eq!(
            error.to_string(),
            "Connecting to the DRIFT instrument timed out after 0.005 seconds."
        );
    }
}
