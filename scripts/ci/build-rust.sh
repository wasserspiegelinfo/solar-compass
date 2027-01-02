#!/bin/bash
# Cross-compile solar-core + solar-sailfish-ffi inside the Sailfish SDK platform container.
# Mounts: /src (read-only checkout), /artifacts (writable output directory).
set -euo pipefail

RELEASE="${SFOS_RELEASE:-5.1.0.11}"
ARCH="${SFOS_ARCH:-aarch64}"
SRC_DIR="${SRC_DIR:-/src}"
ARTIFACTS_DIR="${ARTIFACTS_DIR:-/artifacts}"
if [ "$ARCH" != "aarch64" ]; then
    echo "error: only SFOS_ARCH=aarch64 is supported" >&2
    exit 1
fi
TRIPLE="aarch64-unknown-linux-gnu"
TARGET="SailfishOS-${RELEASE}-${ARCH}"
TOOLING="SailfishOS-${RELEASE}"
TOOLING_BIN="/srv/mer/toolings/${TOOLING}/usr/bin"
CROSS="/srv/mer/toolings/${TOOLING}/opt/cross/bin"
SYSROOT="/srv/mer/targets/${TARGET}"

# The SDK container userspace is 32-bit and ships libatomic in the tooling tree;
# its host g++ lives in the same tree. Avoid network package installs.
LIBATOMIC_SRC="/srv/mer/toolings/${TOOLING}/opt/cross/lib/libatomic.so.1"
[ -e "$LIBATOMIC_SRC" ] || LIBATOMIC_SRC="/opt/cross/lib/libatomic.so.1"
if [ ! -e /usr/lib/libatomic.so.1 ]; then
    if [ ! -e "$LIBATOMIC_SRC" ]; then
        echo "error: libatomic.so.1 not found in SDK image" >&2
        exit 1
    fi
    sudo cp -L "$LIBATOMIC_SRC" /usr/lib/libatomic.so.1
    sudo ldconfig
fi
export PATH="$HOME/.cargo/bin:$PATH"
if ! command -v rustup >/dev/null; then
    curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs \
        | sh -s -- -y --profile minimal --no-modify-path >/dev/null
fi
rustup toolchain install stable-i686-unknown-linux-gnu --profile minimal --force-non-host >/dev/null
export RUSTUP_TOOLCHAIN=stable-i686-unknown-linux-gnu
rustup target add "$TRIPLE" >/dev/null
export PATH="$HOME/.cargo/bin:${TOOLING_BIN}:$PATH"

mkdir -p "$HOME/cross-tools/bin"
ln -sf "$CROSS/aarch64-meego-linux-gnu-as" "$HOME/cross-tools/as"
ln -sf "$CROSS/aarch64-meego-linux-gnu-ld" "$HOME/cross-tools/ld"
cat > "$HOME/cross-tools/bin/aarch64-meego-linux-gnu-gcc" <<WRAP
#!/bin/sh
exec "$CROSS/aarch64-meego-linux-gnu-gcc" --sysroot="$SYSROOT" -B"$HOME/cross-tools" "\$@"
WRAP
cat > "$HOME/cross-tools/bin/aarch64-meego-linux-gnu-g++" <<WRAP
#!/bin/sh
exec "$CROSS/aarch64-meego-linux-gnu-g++" --sysroot="$SYSROOT" -B"$HOME/cross-tools" "\$@"
WRAP
chmod +x "$HOME/cross-tools/bin/"*

export CARGO_TARGET_AARCH64_UNKNOWN_LINUX_GNU_LINKER="$HOME/cross-tools/bin/aarch64-meego-linux-gnu-g++"
export CC_aarch64_unknown_linux_gnu="$HOME/cross-tools/bin/aarch64-meego-linux-gnu-gcc"
export CXX_aarch64_unknown_linux_gnu="$HOME/cross-tools/bin/aarch64-meego-linux-gnu-g++"
export AR_aarch64_unknown_linux_gnu="$CROSS/aarch64-meego-linux-gnu-ar"

WORK="${WORK_DIR:-$HOME/ws-rust}"
rm -rf "$WORK"
mkdir -p "$WORK/apps/sailfish"
cp -R "$SRC_DIR/Cargo.toml" "$SRC_DIR/Cargo.lock" "$WORK/"
cp -R "$SRC_DIR/core" "$WORK/"
cp -R "$SRC_DIR/apps/sailfish/rust" "$WORK/apps/sailfish/"
rm -rf "$WORK/apps/sailfish/rust/target" "$WORK/apps/sailfish/rust/include"
chmod -R u+rwX "$WORK"

cd "$WORK"
cargo build --release --locked --target "$TRIPLE" \
    --manifest-path apps/sailfish/rust/Cargo.toml

mkdir -p "$ARTIFACTS_DIR"
cp "target/$TRIPLE/release/libsolar_sailfish_ffi.a" "$ARTIFACTS_DIR/"
rm -rf "$ARTIFACTS_DIR/include"
cp -R "$WORK/apps/sailfish/rust/include" "$ARTIFACTS_DIR/include"
ls -la "$ARTIFACTS_DIR" "$ARTIFACTS_DIR/include"
