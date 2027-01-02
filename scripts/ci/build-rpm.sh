#!/bin/bash
# Build and validate the Sailfish RPM inside the SDK platform container.
# Mounts: /src (read-only checkout), /artifacts (Rust staticlib + cxx headers),
# /out (writable RPM output directory).
set -euo pipefail

RELEASE="${SFOS_RELEASE:-5.1.0.11}"
ARCH="${SFOS_ARCH:-aarch64}"
SRC_DIR="${SRC_DIR:-/src}"
ARTIFACTS_DIR="${ARTIFACTS_DIR:-/artifacts}"
OUT_DIR="${OUT_DIR:-/out}"
TARGET="SailfishOS-${RELEASE}-${ARCH}"
WORK="${WORK_DIR:-$HOME/ws-build}"

if [ ! -f "$ARTIFACTS_DIR/libsolar_sailfish_ffi.a" ] || [ ! -d "$ARTIFACTS_DIR/include" ]; then
    echo "error: Rust build artifacts missing in $ARTIFACTS_DIR" >&2
    exit 1
fi

rm -rf "$WORK"
mkdir -p "$WORK/apps/sailfish"
cp -R "$SRC_DIR/apps/sailfish/." "$WORK/apps/sailfish/"
rm -rf "$WORK/apps/sailfish/.sfdk" "$WORK/apps/sailfish/RPMS" \
    "$WORK/apps/sailfish/rust/target" "$WORK/apps/sailfish/rust/include"
find "$WORK/apps/sailfish" -maxdepth 1 -type f \( \
    -name 'Makefile' -o -name 'documentation.list' -o -name 'harbour-solarcompass' \
    -o -name '*.o' -o -name 'moc_*.cpp' -o -name '*.trs' \
    \) -delete
find "$WORK/apps/sailfish/translations" -maxdepth 1 -name '*.qm' -delete
chmod -R u+rwX "$WORK"

mkdir -p "$WORK/apps/sailfish/rust/target/${ARCH}-unknown-linux-gnu/release"
cp "$ARTIFACTS_DIR/libsolar_sailfish_ffi.a" \
   "$WORK/apps/sailfish/rust/target/${ARCH}-unknown-linux-gnu/release/"
cp -R "$ARTIFACTS_DIR/include" "$WORK/apps/sailfish/rust/include"

cd "$WORK/apps/sailfish"
shopt -s nullglob
ts_files=(translations/*.ts)
shopt -u nullglob
if [ "${#ts_files[@]}" -eq 0 ]; then
    echo "error: no translation catalogs found" >&2
    exit 1
fi
before="$(sha256sum "${ts_files[@]}")"
mb2 -t "$TARGET" build
after="$(sha256sum "${ts_files[@]}")"
if [ "$before" != "$after" ]; then
    echo "error: Sailfish build modified tracked translation catalogs" >&2
    diff <(printf '%s\n' "$before") <(printf '%s\n' "$after") >&2 || true
    exit 1
fi

mapfile -t rpm_files < <(find "$WORK/apps/sailfish/RPMS" -maxdepth 1 \
    -type f -name 'harbour-solarcompass-*.rpm' ! -name '*debug*' | sort)
if [ "${#rpm_files[@]}" -eq 0 ]; then
    echo "error: no harbour-solarcompass RPM produced" >&2
    exit 1
fi

if [[ -n "${SIGNING_KEY:-}" ]]; then
    export GNUPGHOME
    GNUPGHOME="$(mktemp -d)"
    chmod 700 "$GNUPGHOME"
    printf '%s\n' "$SIGNING_KEY" | gpg2 --batch --import >/dev/null 2>&1
    key_id="$(gpg2 --batch --with-colons --list-secret-keys \
        | awk -F: '/^sec:/ {print $5; exit}')"
    if [[ -z "$key_id" ]]; then
        echo "error: signing key import failed" >&2
        exit 1
    fi
    for rpm_file in "${rpm_files[@]}"; do
        rpmsign --addsign --define "_gpg_name ${key_id}" "$rpm_file" >/dev/null
        signature_info="$(rpm -Kv "$rpm_file" 2>&1 || true)"
        if ! grep -q 'Header V3 RSA' <<<"$signature_info"; then
            echo "error: signing failed for $rpm_file" >&2
            exit 1
        fi
    done
fi

for rpm_file in "${rpm_files[@]}"; do
    # The validator invokes sb2 and needs paths visible under /home/mersdk.
    rpmvalidation -t "$TARGET" "$rpm_file"
done

mkdir -p "$OUT_DIR"
cp "${rpm_files[@]}" "$OUT_DIR/"
ls -la "$OUT_DIR"
