# Proposal

## Why

The repository currently has no `.github/workflows`, so pull requests including
the localization work in #34 run no automated checks. Issue #35 asks for CI
adapted to this monorepo so regressions in Rust, host smoke tests, offline
localization checks, or the Sailfish package are caught before merge.

## What Changes

- Add a `.github/workflows/ci.yml` workflow triggered on pull requests, pushes
  to `main`, and manual dispatch, with read-only permissions and concurrency
  cancellation.
- Run separate jobs for Rust formatting/clippy/offline tests, host C++/state
  smoke tests, and offline i18n self-test/repository checks using the existing
  root Taskfile commands after fetching Cargo dependencies.
- Add Sailfish SDK CI scripts adapted for this monorepo: cross-compile
  `solar-core` + the Sailfish FFI staticlib for aarch64, build the nested
  `apps/sailfish` RPM in the pinned Sailfish OS 5.1.0.11 platform SDK container,
  run the container's Harbour RPM validator, check that `lupdate` leaves tracked
  `.ts` catalogs unchanged, and verify the resulting
  `harbour-solarcompass-*.rpm` artifact.
- Document the CI jobs and their locally runnable equivalents while keeping
  local `task check` (`sfdk check`) as the full-SDK Harbour/rpmlint path.
- Out of scope: the separate tagged-release workflow requested in the issue
  comment, signing, and publishing artifacts to GitHub Releases.

## Capabilities

### New Capabilities

- `continuous-integration`: pull-request and main-branch CI coverage for Rust
  lint/tests, host smoke tests, offline i18n checks, Sailfish SDK cross-builds,
  RPM artifact verification, Harbour validation, and catalog stability.

### Modified Capabilities

None.

## Impact

- New `.github/workflows/ci.yml`, `scripts/ci/build-rust.sh`, and
  `scripts/ci/build-rpm.sh`.
- Existing root and Sailfish Taskfile commands are reused; no app runtime,
  permissions, persisted data, or release packaging behavior changes.
- Documentation updates in repository/Sailfish notes for CI commands and
  validation scope.
