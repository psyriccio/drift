//! btleplug-backed implementation of the platform seam.
//!
//! btleplug 0.13.5 selects its WinRT backend on Windows, its BlueZ backend on
//! Linux and its droidplug backend on Android, so the same implementation
//! serves every target. The manager above it only sees [`BleBackend`]. Android
//! additionally requires a one-time JNI initialisation before the first scan or
//! connect; [`bluetooth_adapter`] performs that lazily and retry-safely.

use std::pin::Pin;
use std::sync::Arc;
use std::time::Duration;

use btleplug::api::{
    Central, CentralEvent, CentralState, CharPropFlags, Manager as _, Peripheral as _, ScanFilter,
    ValueNotification, WriteType,
};
use btleplug::platform::{Adapter, Manager, Peripheral, PeripheralId};
use futures::stream::{Stream, StreamExt};
use uuid::Uuid;

use super::backend::{
    with_timeout, BleBackend, BleConnection, BleError, ConnectRequest, Connected, DeviceInfo,
    NotificationStream,
};

/// A scan is a listening window, not an operation that can finish early.
const FALLBACK_SCAN_TIMEOUT: Duration = Duration::from_secs(3);
/// Enough for WinRT to connect and enumerate a small GATT tree.
const CONNECT_TIMEOUT: Duration = Duration::from_secs(15);
/// The name used when neither the advertisement nor the system cache has one.
const FALLBACK_DEVICE_NAME: &str = "DRIFT instrument";

/// The btleplug desktop backend: WinRT on Windows, BlueZ over D-Bus on Linux.
/// Replace this type, not the manager, to use a different GATT implementation.
pub struct BtleplugBackend;

impl BtleplugBackend {
    pub fn new() -> Self {
        Self
    }
}

impl Default for BtleplugBackend {
    fn default() -> Self {
        Self::new()
    }
}

impl BleBackend for BtleplugBackend {
    fn scan<'a>(
        &'a self,
        timeout: Duration,
        service: Option<Uuid>,
    ) -> super::backend::BackendFuture<'a, Vec<DeviceInfo>> {
        Box::pin(async move {
            let adapter = bluetooth_adapter().await?;
            let filter = ScanFilter {
                services: service.into_iter().collect(),
            };

            let devices = with_timeout(
                "Scanning for DRIFT instruments",
                timeout + Duration::from_secs(5),
                async {
                    adapter
                        .start_scan(filter)
                        .await
                        .map_err(|error| describe("Could not start a Bluetooth scan", error))?;
                    tokio::time::sleep(timeout).await;
                    adapter
                        .peripherals()
                        .await
                        .map_err(|error| describe("Could not list Bluetooth devices", error))
                },
            )
            .await;

            // Stop the scan even when the window or listing failed; a watcher
            // that never stops keeps the radio busy and can hide later scans.
            let stop_result = adapter
                .stop_scan()
                .await
                .map_err(|error| describe("Could not stop the Bluetooth scan", error));
            let devices = devices?;
            stop_result?;

            let mut found = Vec::new();
            for peripheral in devices {
                let properties = match peripheral.properties().await {
                    Ok(Some(properties)) => properties,
                    Ok(None) => continue,
                    Err(_) => continue,
                };
                if let Some(service) = service {
                    if !properties.services.contains(&service) {
                        continue;
                    }
                }
                found.push(DeviceInfo {
                    id: peripheral.id().to_string(),
                    name: display_name(&properties),
                    rssi: properties.rssi,
                });
            }

            found.sort_by(|left, right| {
                right
                    .rssi
                    .cmp(&left.rssi)
                    .then_with(|| left.name.cmp(&right.name))
                    .then_with(|| left.id.cmp(&right.id))
            });
            Ok(found)
        })
    }

    fn connect<'a>(
        &'a self,
        request: ConnectRequest,
    ) -> super::backend::BackendFuture<'a, Connected> {
        Box::pin(async move {
            let adapter = bluetooth_adapter().await?;
            let peripheral = choose_peripheral(&adapter, &request).await?;
            // Keep a handle so a setup failure or timeout can close the GATT
            // link instead of leaving a half-open connection behind.
            let cleanup = peripheral.clone();

            let outcome = with_timeout(
                "Connecting to the DRIFT instrument",
                CONNECT_TIMEOUT,
                setup_connection(adapter, peripheral, request),
            )
            .await;

            if outcome.is_err() {
                let _ = cleanup.disconnect().await;
            }
            outcome
        })
    }
}

async fn setup_connection(
    adapter: Adapter,
    peripheral: Peripheral,
    request: ConnectRequest,
) -> Result<Connected, BleError> {
    // Subscribe to adapter events before connecting so a drop that happens
    // during setup is still observed by the notification pump.
    let events = adapter
        .events()
        .await
        .map_err(|error| describe("Could not watch the Bluetooth link", error))?;

    peripheral
        .connect()
        .await
        .map_err(|error| describe("Could not connect to the DRIFT instrument", error))?;
    peripheral
        .discover_services()
        .await
        .map_err(|error| describe("Could not discover the DRIFT services", error))?;

    let service = peripheral
        .services()
        .into_iter()
        .find(|service| service.uuid == request.service)
        .ok_or_else(|| {
            BleError::new("The selected instrument does not expose the DRIFT service.")
        })?;

    let command = service
        .characteristics
        .iter()
        .find(|characteristic| characteristic.uuid == request.command)
        .cloned()
        .ok_or_else(|| {
            BleError::new(
                "The selected instrument does not expose the DRIFT command characteristic.",
            )
        })?;
    if !command.properties.contains(CharPropFlags::WRITE) {
        return Err(BleError::new(
            "The DRIFT command characteristic does not accept write-with-response.",
        ));
    }

    let state = service
        .characteristics
        .iter()
        .find(|characteristic| characteristic.uuid == request.state)
        .cloned()
        .ok_or_else(|| {
            BleError::new("The selected instrument does not expose the DRIFT state characteristic.")
        })?;
    if !state
        .properties
        .intersects(CharPropFlags::NOTIFY | CharPropFlags::INDICATE)
    {
        return Err(BleError::new(
            "The DRIFT state characteristic does not support notifications.",
        ));
    }

    let hello = peripheral
        .read(&command)
        .await
        .map_err(|error| describe("Could not read the DRIFT hello frame", error))?;

    // Subscribe after obtaining the stream: a value that arrives between the
    // two calls would otherwise be lost.
    let notifications = peripheral
        .notifications()
        .await
        .map_err(|error| describe("Could not read DRIFT notifications", error))?;
    peripheral
        .subscribe(&state)
        .await
        .map_err(|error| describe("Could not subscribe to DRIFT notifications", error))?;

    let device_id = peripheral.id();
    let properties = peripheral.properties().await.ok().flatten();
    let device = DeviceInfo {
        id: device_id.to_string(),
        name: properties
            .as_ref()
            .map(display_name)
            .unwrap_or_else(|| FALLBACK_DEVICE_NAME.to_string()),
        rssi: properties.and_then(|properties| properties.rssi),
    };

    Ok(Connected {
        device,
        hello,
        link: Arc::new(BtleConnection {
            peripheral,
            command,
            // WinRT peripherals only hold a weak reference to the adapter
            // manager, which owns the event sender. Keeping the adapter alive
            // for the life of the link is what lets the pump observe a drop.
            _adapter: adapter,
        }),
        notifications: Box::new(BtleNotifications {
            notifications,
            events,
            device_id,
            state: state.uuid,
        }),
    })
}

/// Finds the selected instrument, or the first one advertising the service.
/// If the OS cache is cold (for example a manual reconnect after a restart),
/// a short fallback scan repopulates it.
async fn choose_peripheral(
    adapter: &Adapter,
    request: &ConnectRequest,
) -> Result<Peripheral, BleError> {
    let cached = adapter
        .peripherals()
        .await
        .map_err(|error| describe("Could not list Bluetooth devices", error))?;
    if let Some(peripheral) = select_peripheral(cached, request).await {
        return Ok(peripheral);
    }

    let filter = ScanFilter {
        services: vec![request.service],
    };
    adapter
        .start_scan(filter)
        .await
        .map_err(|error| describe("Could not start a Bluetooth scan", error))?;
    tokio::time::sleep(FALLBACK_SCAN_TIMEOUT).await;
    let listed = adapter
        .peripherals()
        .await
        .map_err(|error| describe("Could not list Bluetooth devices", error));
    let _ = adapter.stop_scan().await;
    let listed = listed?;

    select_peripheral(listed, request)
        .await
        .ok_or_else(|| missing_device_error(request.device_id.as_deref()))
}

async fn select_peripheral(
    peripherals: Vec<Peripheral>,
    request: &ConnectRequest,
) -> Option<Peripheral> {
    for peripheral in peripherals {
        if let Some(device_id) = &request.device_id {
            if &peripheral.id().to_string() != device_id {
                continue;
            }
        }
        let properties = match peripheral.properties().await {
            Ok(Some(properties)) => properties,
            Ok(None) => continue,
            Err(_) => continue,
        };
        if properties.services.contains(&request.service) {
            return Some(peripheral);
        }
    }
    None
}

fn missing_device_error(device_id: Option<&str>) -> BleError {
    match device_id {
        Some(_) => BleError::new(
            "The selected DRIFT instrument is no longer visible. Scan again and choose it from the list.",
        ),
        None => BleError::new(
            "No DRIFT instrument was found. Make sure it is switched on and within range.",
        ),
    }
}

async fn bluetooth_adapter() -> Result<Adapter, BleError> {
    #[cfg(target_os = "android")]
    super::init::ensure_android_ready()?;

    let manager = Manager::new()
        .await
        .map_err(|error| describe("Could not open the Bluetooth adapter", error))?;
    let adapter = manager
        .adapters()
        .await
        .map_err(|error| describe("Could not list Bluetooth adapters", error))?
        .into_iter()
        .next()
        .ok_or_else(|| BleError::new("No Bluetooth adapter is available on this computer."))?;

    match adapter.adapter_state().await {
        Ok(CentralState::PoweredOff) => Err(BleError::new(
            "Bluetooth is turned off. Turn it on and try again.",
        )),
        // Not every adapter reports a usable radio state; a scan or connect
        // will produce the concrete error if the radio is unusable.
        Ok(_) => Ok(adapter),
        Err(error) => Err(describe(
            "Could not read the Bluetooth adapter state",
            error,
        )),
    }
}

fn display_name(properties: &btleplug::api::PeripheralProperties) -> String {
    properties
        .local_name
        .clone()
        .or_else(|| properties.advertisement_name.clone())
        .filter(|name| !name.trim().is_empty())
        .unwrap_or_else(|| FALLBACK_DEVICE_NAME.to_string())
}

fn describe(action: &str, error: btleplug::Error) -> BleError {
    BleError::new(format!("{action}: {error}"))
}

struct BtleConnection {
    peripheral: Peripheral,
    command: btleplug::api::Characteristic,
    _adapter: Adapter,
}

impl BleConnection for BtleConnection {
    fn write_command<'a>(&'a self, bytes: &'a [u8]) -> super::backend::BackendFuture<'a, ()> {
        Box::pin(async move {
            self.peripheral
                .write(&self.command, bytes, WriteType::WithResponse)
                .await
                .map_err(|error| {
                    describe("Could not send the frame to the DRIFT instrument", error)
                })
        })
    }

    fn disconnect<'a>(&'a self) -> super::backend::BackendFuture<'a, ()> {
        Box::pin(async move {
            self.peripheral
                .disconnect()
                .await
                .map_err(|error| describe("Could not close the DRIFT Bluetooth link", error))
        })
    }
}

struct BtleNotifications {
    notifications: Pin<Box<dyn Stream<Item = ValueNotification> + Send>>,
    events: Pin<Box<dyn Stream<Item = CentralEvent> + Send>>,
    device_id: PeripheralId,
    state: Uuid,
}

impl NotificationStream for BtleNotifications {
    fn next<'a>(&'a mut self) -> super::backend::BackendFuture<'a, Option<Vec<u8>>> {
        Box::pin(async move {
            loop {
                tokio::select! {
                    notification = self.notifications.next() => {
                        match notification {
                            Some(notification) if notification.uuid == self.state => {
                                return Ok(Some(notification.value));
                            }
                            Some(_) => continue,
                            // The broadcast sender is gone, so no further State
                            // values can arrive: the link is over.
                            None => return Ok(None),
                        }
                    }
                    event = self.events.next() => {
                        match event {
                            Some(CentralEvent::DeviceDisconnected(id))
                                if id == self.device_id =>
                            {
                                return Ok(None);
                            }
                            Some(_) => continue,
                            None => return Ok(None),
                        }
                    }
                }
            }
        })
    }
}
