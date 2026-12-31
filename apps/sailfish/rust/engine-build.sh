#!/usr/bin/env bash
# Cross-compile solar-sailfish-ffi (workspace: core + apps/sailfish/rust)
# for aarch64 inside the Sailfish SDK build engine, then copy the staticlib
# and generated headers back to the host.
#
# Requires engine-setup.sh / `task engine:setup` once.
# First run may fetch crates inside the engine (network required); use
# FETCH_ONLY=1 (or `task engine:deps`) to warm the engine cache separately.
set -euo pipefail

SFDK="${SFDK:-sfdk}"
RUST_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO_ROOT="$(cd "$RUST_DIR/../../.." && pwd)"

command -v "$SFDK" >/dev/null || { echo "sfdk not found (set SFDK=... or export PATH)" >&2; exit 1; }

CONTAINER="${CONTAINER:-$(docker ps --format '{{.Names}}' 2>/dev/null | grep '^sailfish-sdk-build-engine' | head -1 || true)}"
: "${CONTAINER:?could not find the SDK build engine container - is Docker running and the SDK built once?}"

sfdk_exec() { "$SFDK" engine exec sh -c "$1"; }

TARGET="$(sfdk_exec 'ls /srv/mer/targets 2>/dev/null | grep -- "-aarch64$" | sort -V | tail -1')"
: "${TARGET:?no aarch64 SDK target found in engine}"

TOOLING="${TARGET%-aarch64}"
CROSS="/srv/mer/toolings/$TOOLING/opt/cross/bin"
TRIPLE="aarch64-unknown-linux-gnu"
WS="/home/mersdk/ws-rust"
MANIFEST="$WS/apps/sailfish/rust/Cargo.toml"

echo "== staging workspace sources (preserving target/ and include/) =="
docker exec "$CONTAINER" sh -c "rm -rf $WS/Cargo.toml $WS/Cargo.lock $WS/core $WS/apps/sailfish/rust/src $WS/apps/sailfish/rust/Cargo.toml $WS/apps/sailfish/rust/build.rs && mkdir -p $WS"
tar -C "$REPO_ROOT" \
    --exclude='apps/sailfish/rust/target' \
    --exclude='apps/sailfish/rust/include' \
    -cf - Cargo.toml Cargo.lock core apps/sailfish/rust \
    | docker cp - "$CONTAINER:$WS"
docker exec "$CONTAINER" sh -c "chown mersdk:mersdk $WS $WS/apps $WS/apps/sailfish && chown -R mersdk:mersdk $WS/Cargo.toml $WS/Cargo.lock $WS/core $WS/apps/sailfish/rust && touch $WS/apps/sailfish/rust/build.rs"

if [ "${FETCH_ONLY:-0}" = "1" ]; then
    echo "== fetching crates into engine cache =="
    sfdk_exec "cd $WS && \$HOME/.cargo/bin/cargo fetch --locked --manifest-path $MANIFEST"
    echo "== done: engine dependency cache warmed =="
    exit 0
fi

echo "== building aarch64 staticlib =="
sfdk_exec "
  export CARGO_TARGET_AARCH64_UNKNOWN_LINUX_GNU_LINKER=/home/mersdk/cross-tools/bin/aarch64-meego-linux-gnu-g++
  export CC_aarch64_unknown_linux_gnu=/home/mersdk/cross-tools/bin/aarch64-meego-linux-gnu-gcc
  export CXX_aarch64_unknown_linux_gnu=/home/mersdk/cross-tools/bin/aarch64-meego-linux-gnu-g++
  export AR_aarch64_unknown_linux_gnu=$CROSS/aarch64-meego-linux-gnu-ar
  export CARGO_TARGET_DIR=$WS/target
  cd $WS && \$HOME/.cargo/bin/cargo build --release --locked --target $TRIPLE --manifest-path $MANIFEST
"

echo "== copying artifacts back =="
mkdir -p "$RUST_DIR/target/$TRIPLE/release"
docker cp "$CONTAINER:$WS/target/$TRIPLE/release/libsolar_sailfish_ffi.a" \
    "$RUST_DIR/target/$TRIPLE/release/"
rm -rf "$RUST_DIR/include"
docker cp "$CONTAINER:$WS/apps/sailfish/rust/include" "$RUST_DIR/include"

echo "== done =="
ls -la "$RUST_DIR/target/$TRIPLE/release/libsolar_sailfish_ffi.a"
ls "$RUST_DIR/include"
