//! Connection lifecycle for the native Bluetooth bridge.
//!
//! The manager owns at most one link. A connect replaces the previous link, a
//! user disconnect removes it without raising the disconnected event, and the
//! notification pump raises that event exactly once when the platform reports
//! that the link dropped.

use std::sync::Arc;
use std::time::Duration;

use tauri::ipc::{Channel, InvokeResponseBody};
use tauri::{AppHandle, Emitter};
use tokio::sync::{watch, Mutex};
use uuid::Uuid;

use super::backend::{BleBackend, BleConnection, ConnectRequest, DeviceInfo};
use super::btleplug::BtleplugBackend;

/// Event emitted once when an established link drops without the surface
/// asking for a disconnect. The payload is `null` (unit).
pub const DISCONNECTED_EVENT: &str = "ble-disconnected";

/// Upper bound for a scan window, so a bad argument cannot occupy the radio
/// indefinitely; lower bound keeps a zero value from returning before any
/// advertisement can arrive.
const MIN_SCAN_WINDOW: Duration = Duration::from_millis(250);
const MAX_SCAN_WINDOW: Duration = Duration::from_secs(30);

/// Tauri-managed bridge state.
pub struct BleManager {
    backend: Arc<dyn BleBackend>,
    shared: Arc<Shared>,
}

impl BleManager {
    /// Selects the shipped platform backend. btleplug provides the Windows
    /// (WinRT), Linux (BlueZ) and Android (droidplug) implementations behind
    /// the same trait, so the bridge operations are identical on every target.
    pub fn platform() -> Self {
        Self::new(Arc::new(BtleplugBackend::new()))
    }

    pub fn new(backend: Arc<dyn BleBackend>) -> Self {
        Self {
            backend,
            shared: Arc::new(Shared::new()),
        }
    }

    pub async fn scan(&self, service: Uuid, timeout: Duration) -> Result<Vec<DeviceInfo>, String> {
        let window = timeout.clamp(MIN_SCAN_WINDOW, MAX_SCAN_WINDOW);
        self.backend
            .scan(window, Some(service))
            .await
            .map_err(|error| error.to_string())
    }

    /// Opens a new link, delivers its HELLO frame on `on_bytes`, installs the
    /// notification pump and returns the chosen instrument. Any previous link
    /// is closed first, so concurrent or repeated connects cannot leak it.
    pub async fn connect(
        &self,
        request: ConnectRequest,
        app: AppHandle,
        on_bytes: Channel<InvokeResponseBody>,
    ) -> Result<DeviceInfo, String> {
        let _connect_guard = self.shared.connect_lock.lock().await;
        let (generation, previous) = self.shared.begin_connection().await;
        close_link(previous).await;

        let connected = self
            .backend
            .connect(request)
            .await
            .map_err(|error| error.to_string())?;

        // HELLO goes out before the notification pump starts, so the byte order
        // the surface sees is HELLO followed by State values.
        if let Err(error) = on_bytes.send(InvokeResponseBody::Raw(connected.hello)) {
            let _ = connected.link.disconnect().await;
            return Err(format!(
                "Could not deliver the DRIFT hello frame to the surface: {error}"
            ));
        }

        let (cancel, cancel_rx) = watch::channel(false);
        self.shared
            .install(
                generation,
                Link {
                    generation,
                    connection: connected.link.clone(),
                    cancel,
                },
            )
            .await;

        drop(tokio::spawn(notification_pump(
            app,
            on_bytes,
            connected.notifications,
            generation,
            self.shared.clone(),
            cancel_rx,
        )));

        Ok(connected.device)
    }

    pub async fn send(&self, bytes: &[u8]) -> Result<(), String> {
        let connection = {
            let slot = self.shared.slot.lock().await;
            slot.link.as_ref().map(|link| link.connection.clone())
        };
        let connection = connection.ok_or_else(|| {
            "Not connected to a DRIFT instrument. Connect before sending a frame.".to_string()
        })?;
        connection
            .write_command(bytes)
            .await
            .map_err(|error| error.to_string())
    }

    /// Idempotent, user-initiated disconnect. It invalidates the generation
    /// before closing, so the notification pump cannot raise a disconnected
    /// event for this link.
    pub async fn disconnect(&self) -> Result<(), String> {
        let _connect_guard = self.shared.connect_lock.lock().await;
        let (_, link) = self.shared.invalidate().await;
        close_link(link).await;
        Ok(())
    }
}

async fn close_link(link: Option<Link>) {
    if let Some(link) = link {
        let _ = link.cancel.send(true);
        let _ = link.connection.disconnect().await;
    }
}

async fn notification_pump(
    app: AppHandle,
    on_bytes: Channel<InvokeResponseBody>,
    mut notifications: Box<dyn super::backend::NotificationStream>,
    generation: u64,
    shared: Arc<Shared>,
    mut cancel: watch::Receiver<bool>,
) {
    'pump: loop {
        tokio::select! {
            changed = cancel.changed() => {
                if changed.is_err() || *cancel.borrow() {
                    return;
                }
            }
            next = notifications.next() => {
                match next {
                    Ok(Some(bytes)) => {
                        if *cancel.borrow() {
                            return;
                        }
                        // A closed webview leaves nowhere to deliver frames,
                        // but it does not by itself mean the instrument is gone.
                        let _ = on_bytes.send(InvokeResponseBody::Raw(bytes));
                    }
                    Ok(None) | Err(_) => break 'pump,
                }
            }
        }
    }

    if let Some(link) = shared.take_current(generation).await {
        let _ = link.cancel.send(true);
        let _ = link.connection.disconnect().await;
        let _ = app.emit(DISCONNECTED_EVENT, ());
    }
}

struct Shared {
    slot: Mutex<Slot>,
    connect_lock: Mutex<()>,
}

impl Shared {
    fn new() -> Self {
        Self {
            slot: Mutex::new(Slot::default()),
            connect_lock: Mutex::new(()),
        }
    }

    async fn begin_connection(&self) -> (u64, Option<Link>) {
        let mut slot = self.slot.lock().await;
        slot.generation = slot.generation.wrapping_add(1);
        (slot.generation, slot.link.take())
    }

    async fn install(&self, generation: u64, link: Link) {
        let mut slot = self.slot.lock().await;
        if slot.generation == generation {
            slot.link = Some(link);
        }
    }

    async fn take_current(&self, generation: u64) -> Option<Link> {
        let mut slot = self.slot.lock().await;
        if slot
            .link
            .as_ref()
            .is_some_and(|link| link.generation == generation)
        {
            slot.link.take()
        } else {
            None
        }
    }

    async fn invalidate(&self) -> (u64, Option<Link>) {
        let mut slot = self.slot.lock().await;
        slot.generation = slot.generation.wrapping_add(1);
        (slot.generation, slot.link.take())
    }
}

#[derive(Default)]
struct Slot {
    generation: u64,
    link: Option<Link>,
}

struct Link {
    generation: u64,
    connection: Arc<dyn BleConnection>,
    cancel: watch::Sender<bool>,
}

#[cfg(test)]
mod tests {
    use std::sync::Arc;

    use tokio::sync::watch;

    use super::super::backend::BackendFuture;
    use super::{BleConnection, Link, Shared};

    struct FakeConnection;

    impl BleConnection for FakeConnection {
        fn write_command<'a>(&'a self, _bytes: &'a [u8]) -> BackendFuture<'a, ()> {
            Box::pin(async { Ok(()) })
        }

        fn disconnect<'a>(&'a self) -> BackendFuture<'a, ()> {
            Box::pin(async { Ok(()) })
        }
    }

    fn fake_link(generation: u64) -> Link {
        let (cancel, _) = watch::channel(false);
        Link {
            generation,
            connection: Arc::new(FakeConnection),
            cancel,
        }
    }

    #[tokio::test]
    async fn link_loss_claims_a_generation_only_once() {
        let shared = Shared::new();
        let (generation, previous) = shared.begin_connection().await;
        assert!(previous.is_none());
        shared.install(generation, fake_link(generation)).await;

        assert!(shared.take_current(generation).await.is_some());
        assert!(shared.take_current(generation).await.is_none());
    }

    #[tokio::test]
    async fn stale_link_loss_does_not_clear_a_newer_link() {
        let shared = Shared::new();
        let (old_generation, _) = shared.begin_connection().await;
        shared
            .install(old_generation, fake_link(old_generation))
            .await;

        let (new_generation, previous) = shared.begin_connection().await;
        assert!(previous.is_some());
        shared
            .install(new_generation, fake_link(new_generation))
            .await;

        assert!(shared.take_current(old_generation).await.is_none());
        assert!(shared.take_current(new_generation).await.is_some());
    }

    #[tokio::test]
    async fn user_disconnect_invalidates_the_pending_pump() {
        let shared = Shared::new();
        let (generation, _) = shared.begin_connection().await;
        shared.install(generation, fake_link(generation)).await;

        let (_, link) = shared.invalidate().await;
        assert!(link.is_some());
        assert!(shared.take_current(generation).await.is_none());
    }
}
