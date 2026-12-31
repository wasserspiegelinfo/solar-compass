use std::fs;
use std::path::PathBuf;

fn main() {
    let mut bridge = cxx_build::bridge("src/lib.rs");
    bridge
        .flag_if_supported("-std=c++17")
        .compile("solarcompass-bridge");

    let test_bridge = std::env::var_os("CARGO_FEATURE_FFI_TEST").is_some();
    if test_bridge {
        let mut test = cxx_build::bridge("src/ffi_test.rs");
        test.flag_if_supported("-std=c++17")
            .compile("solarcompass-test-bridge");
    }

    let out_dir = PathBuf::from(std::env::var("OUT_DIR").unwrap());
    let manifest_dir = PathBuf::from(std::env::var("CARGO_MANIFEST_DIR").unwrap());
    let inc_dir = manifest_dir.join("include");
    let rust_inc = inc_dir.join("rust");
    fs::create_dir_all(&rust_inc).expect("create include/rust");

    let header_src = out_dir.join("cxxbridge/include/solar-sailfish-ffi/src/lib.rs.h");
    fs::copy(&header_src, inc_dir.join("solarcompass_bridge.h")).expect("copy main bridge header");
    if test_bridge {
        let test_src = out_dir.join("cxxbridge/include/solar-sailfish-ffi/src/ffi_test.rs.h");
        fs::copy(&test_src, inc_dir.join("solarcompass_test_bridge.h"))
            .expect("copy test bridge header");
    }
    let cxx_h_src = out_dir.join("cxxbridge/include/rust/cxx.h");
    fs::copy(&cxx_h_src, rust_inc.join("cxx.h")).expect("copy cxx.h");

    fs::write(
        inc_dir.join("solarcompass_core.h"),
        "#pragma once\n#include \"rust/cxx.h\"\n#include \"solarcompass_bridge.h\"\n",
    )
    .expect("write umbrella header");

    println!("cargo:rerun-if-changed=build.rs");
    println!("cargo:rerun-if-env-changed=CARGO_FEATURE_FFI_TEST");
    println!("cargo:rerun-if-changed=src/lib.rs");
    println!("cargo:rerun-if-changed=src/ffi_test.rs");
}
