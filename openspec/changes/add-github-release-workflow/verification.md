# Verification

## Local checks

- `python3 scripts/ci/release_notes.py --self-test` passed.
- `python3 scripts/ci/release_notes.py --tag v0.1.0 --spec
  apps/sailfish/rpm/harbour-solarcompass.spec` generated notes; `v0.2.0`
  correctly failed tag/spec validation.
- `.github/workflows/release.yml` parsed as YAML and `bash -n
  scripts/ci/sign-rpm.sh` passed.
- The separate signing container was tested with a temporary RSA test key:
  `scripts/ci/sign-rpm.sh` signed the RPM and `rpm -Kv` reported a V3 RSA
  signature with valid header/payload digests. Existing unsigned and signed
  container builds pass Harbour `rpmvalidation`.

## OpenCodeReview triage

Addressed:

- Added explicit bash shell safety, strict `vX.Y.Z` tag validation, tag
  existence verification after checkout, and passed the tag via env instead of
  direct shell interpolation.
- Added per-tag release concurrency and least-privilege job permissions with
  `persist-credentials: false` on checkouts.
- Added a preflight check for required #43 scripts before container builds.
- Moved signing to a separate unprivileged container (`scripts/ci/sign-rpm.sh`)
  with no source mount; the build container never receives the signing key.
- Enforced exactly one `harbour-solarcompass-*.aarch64.rpm` artifact, improved
  `gh release view` error handling, used `$RUNNER_TEMP` for release notes, and
  hardened `release_notes.py` changelog anchoring/header parsing/version
  validation.
- Verified pinned action SHAs against upstream tags (`actions/checkout`
  v7.0.1, `actions/upload-artifact` v7.0.2).

Not run on GitHub Actions:

- A full tag release still requires pushing a real `v*` tag or dispatching the
  workflow; no release/tag was created during local verification.
