//! Retry-safe, one-time platform initialisation.
//!
//! btleplug's Android backend (`droidplug`) registers its JNI native methods
//! and constructs the global adapter only when `btleplug::platform::init` is
//! called with an attached `jni::Env`. Tauri can start the Rust shell before
//! the Android runtime has published its JNI context, so the call belongs on
//! the manager's Android code path, immediately before the first scan or
//! connect, rather than in Tauri setup.
//!
//! The guard below is deliberately *retry-safe*: a failed attempt does not
//! latch, so the next scan or connect tries again once the context is ready.
//! A successful attempt latches, so the JNI methods are registered exactly once.

use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::Mutex;

use super::backend::BleError;

/// Runs an initialisation closure at most once after it first succeeds.
pub(crate) struct InitOnce {
    ready: AtomicBool,
    lock: Mutex<()>,
}

impl InitOnce {
    pub(crate) const fn new() -> Self {
        Self {
            ready: AtomicBool::new(false),
            lock: Mutex::new(()),
        }
    }

    /// Runs `init` unless an earlier call already succeeded.
    ///
    /// Concurrent callers serialise on the mutex, so only one attempt can be in
    /// flight. A failed attempt leaves the guard unset for a later retry.
    pub(crate) fn run(&self, init: impl FnOnce() -> Result<(), BleError>) -> Result<(), BleError> {
        if self.ready.load(Ordering::Acquire) {
            return Ok(());
        }

        let _guard = self
            .lock
            .lock()
            .unwrap_or_else(|poisoned| poisoned.into_inner());
        if self.ready.load(Ordering::Acquire) {
            return Ok(());
        }

        init()?;
        self.ready.store(true, Ordering::Release);
        Ok(())
    }

    #[cfg(test)]
    fn is_ready(&self) -> bool {
        self.ready.load(Ordering::Acquire)
    }
}

/// Initialises btleplug's Android backend exactly once.
///
/// Call this before the first scan or connect on Android. The function is only
/// compiled for Android, so the desktop WinRT and BlueZ paths are unchanged.
#[cfg(target_os = "android")]
pub(crate) fn ensure_android_ready() -> Result<(), BleError> {
    static INIT: InitOnce = InitOnce::new();

    INIT.run(initialise_btleplug_android)
}

#[cfg(target_os = "android")]
const JNI_NOT_READY: &str = "Android Bluetooth is not ready yet. Try again in a moment.";

#[cfg(target_os = "android")]
fn initialise_btleplug_android() -> Result<(), BleError> {
    use jni::objects::{JObject, JThread};

    // `ndk_context::android_context()` panics when the runtime has not
    // published its context. Convert that into a normal retryable error so a
    // scan started very early cannot take the application down.
    let context = std::panic::catch_unwind(ndk_context::android_context)
        .map_err(|_| BleError::new(JNI_NOT_READY))?;

    // SAFETY: ndk-context owns the JavaVM pointer supplied by the Android
    // runtime. The pointer remains valid for the lifetime of the process.
    let vm = unsafe { jni::JavaVM::from_raw(context.vm().cast()) };

    // The scoped attachment detaches the current thread when the closure
    // returns; btleplug keeps its own JavaVM singleton afterwards.
    vm.attach_current_thread_for_scope(|env| {
        // A thread attached from native code has no context class loader, and
        // Android's FindClass then cannot see application classes. Point the
        // thread at the application context's loader before btleplug resolves
        // its Java classes by name.
        // SAFETY: ndk-context holds a global reference to the application
        // context for the lifetime of the process.
        let application = unsafe { JObject::from_raw(env, context.context().cast()) };
        let loader = env
            .call_method(
                &application,
                jni::jni_str!("getClassLoader"),
                jni::jni_sig!("()Ljava/lang/ClassLoader;"),
                &[],
            )?
            .l()?;
        let loader = env.cast_local::<jni::objects::JClassLoader>(loader)?;
        let thread = JThread::current_thread(env)?;
        thread.set_context_class_loader(env, loader)?;
        let loader = thread.get_context_class_loader(env)?;
        jni::refs::LoaderContext::Loader(&loader)
            .load_class(
                env,
                jni::jni_str!("com.nonpolynomial.btleplug.android.impl.Adapter"),
                false,
            )
            .map_err(|error| describe_gatt_class_error(env, error))?;

        btleplug::platform::init(env).map_err(|error| {
            BleError::new(format!(
                "Could not start the Android Bluetooth stack: {error}"
            ))
        })
    })
}

#[cfg(target_os = "android")]
fn describe_gatt_class_error(env: &mut jni::Env<'_>, error: jni::errors::Error) -> BleError {
    use jni::errors::Error;

    let cause = match &error {
        Error::NoClassDefFound { cause, .. } | Error::LinkageError { cause, .. } => cause.as_ref(),
        _ => None,
    };
    let detail = cause
        .and_then(|cause| cause.get_message(env).ok())
        .and_then(|message| message.mutf8_chars(env).ok().map(|chars| chars.to_string()))
        .filter(|message| !message.trim().is_empty());

    match detail {
        Some(detail) => BleError::new(format!("Could not load the Android GATT classes: {detail}")),
        None => BleError::new(format!("Could not load the Android GATT classes: {error}")),
    }
}

#[cfg(target_os = "android")]
impl From<jni::errors::Error> for BleError {
    fn from(error: jni::errors::Error) -> Self {
        BleError::new(format!("Could not attach to the Android runtime: {error}"))
    }
}

#[cfg(test)]
mod tests {
    use std::sync::atomic::{AtomicUsize, Ordering};

    use super::*;

    #[test]
    fn a_successful_initialisation_runs_exactly_once() {
        let guard = InitOnce::new();
        let calls = AtomicUsize::new(0);

        for _ in 0..5 {
            guard
                .run(|| {
                    calls.fetch_add(1, Ordering::SeqCst);
                    Ok(())
                })
                .unwrap();
        }

        assert_eq!(calls.load(Ordering::SeqCst), 1);
        assert!(guard.is_ready());
    }

    #[test]
    fn a_failed_initialisation_can_be_retried() {
        let guard = InitOnce::new();
        let calls = AtomicUsize::new(0);

        let first = guard.run(|| {
            calls.fetch_add(1, Ordering::SeqCst);
            Err(BleError::new("not ready"))
        });
        assert!(first.is_err());
        assert!(!guard.is_ready());

        guard
            .run(|| {
                calls.fetch_add(1, Ordering::SeqCst);
                Ok(())
            })
            .unwrap();

        assert_eq!(calls.load(Ordering::SeqCst), 2);
        assert!(guard.is_ready());
    }

    #[test]
    fn a_latched_guard_does_not_call_the_failing_closure_again() {
        let guard = InitOnce::new();
        guard.run(|| Ok(())).unwrap();

        let result = guard.run(|| Err(BleError::new("must not run")));

        assert!(result.is_ok());
    }
}
