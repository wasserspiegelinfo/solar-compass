//! Test-only FFI panic-injection seam (built only with `--features ffi-test`).

use std::panic::{catch_unwind, AssertUnwindSafe};

#[cxx::bridge(namespace = "solarcompass_test")]
mod test_ffi {
    struct FfiTestResult {
        survived: bool,
        message: String,
    }

    extern "Rust" {
        fn inject_panic_survived() -> FfiTestResult;
    }
}

use test_ffi::FfiTestResult;

fn inject_panic_survived() -> FfiTestResult {
    match catch_unwind(AssertUnwindSafe(|| -> Result<(), ()> {
        panic!("injected test panic");
    })) {
        Ok(_) => FfiTestResult {
            survived: false,
            message: "expected a panic".into(),
        },
        Err(_) => FfiTestResult {
            survived: true,
            message: "rust panic caught at FFI boundary".into(),
        },
    }
}
