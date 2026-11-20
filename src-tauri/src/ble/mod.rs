//! Native Bluetooth bridge.
//!
//! The command surface and shared Tauri state live here; the connection
//! lifecycle is in `manager`, the btleplug implementation in `btleplug`, and
//! the platform seam in `backend`. Protocol framing, sequence numbers, CRC and
//! chunking stay in the shared JavaScript core.

pub(crate) mod backend;
pub(crate) mod btleplug;
pub(crate) mod commands;
#[cfg(any(target_os = "android", test))]
pub(crate) mod init;
pub(crate) mod manager;

pub use manager::BleManager;
