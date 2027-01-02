#!/bin/bash
# Sign an already-built RPM inside the Sailfish SDK platform container.
# The source tree is not mounted or built here, so the signing key is not
# exposed to the RPM build environment.
set -euo pipefail

ARCH="${SFOS_ARCH:-aarch64}"
OUT_DIR="${OUT_DIR:-/out}"

if [[ -z "${SIGNING_KEY:-}" ]]; then
    echo "HARBOUR_SIGNING_KEY not configured; keeping unsigned RPM"
    exit 0
fi

shopt -s nullglob
rpm_files=("$OUT_DIR"/harbour-solarcompass-*.${ARCH}.rpm)
shopt -u nullglob
if [[ "${#rpm_files[@]}" -ne 1 ]]; then
    echo "error: expected exactly one harbour-solarcompass-*.${ARCH}.rpm in $OUT_DIR" >&2
    exit 1
fi
rpm_file="${rpm_files[0]}"

GNUPGHOME="$(mktemp -d)"
export GNUPGHOME
trap 'rm -rf "$GNUPGHOME"' EXIT
chmod 700 "$GNUPGHOME"
printf '%s\n' "$SIGNING_KEY" | gpg2 --batch --import >/dev/null 2>&1
unset SIGNING_KEY

key_id="$(gpg2 --batch --with-colons --list-secret-keys \
    | awk -F: '/^sec:/ {print $5; exit}')"
if [[ -z "$key_id" ]]; then
    echo "error: signing key import failed" >&2
    exit 1
fi
rpmsign --addsign --define "_gpg_name ${key_id}" "$rpm_file" >/dev/null
signature_info="$(rpm -Kv "$rpm_file" 2>&1 || true)"
if ! grep -q 'Header V3 RSA' <<<"$signature_info"; then
    echo "error: signing failed for $rpm_file" >&2
    exit 1
fi
echo "signed: $rpm_file"
