# Proposal

## Why

Issue #35's follow-up asks for a GitHub Actions release workflow like the one in
`wasserspiegel-sailfish`. Today release RPMs are built and signed only through
the local `task build`/`task sign` flow, with no tag-triggered validation,
signing, artifact upload, or GitHub release publishing.

## What Changes

- Add `.github/workflows/release.yml` triggered by `v*` tag pushes and manual
  dispatch, resolving the release tag and checking out both the tagged source
  and the workflow tooling.
- Add `scripts/ci/release_notes.py` to validate that the tag matches the RPM
  spec `Version`, generate release notes from the spec `%changelog`, and include
  the RPM asset name and SHA-256.
- Reuse the Sailfish CI container scripts from #43 (`scripts/ci/build-rust.sh`
  and `scripts/ci/build-rpm.sh`), add a separate `scripts/ci/sign-rpm.sh`
  container step for optional `HARBOUR_SIGNING_KEY` signing without mounting the
  source tree, and publish/update a GitHub release titled `Solar Compass X.Y.Z`
  with the `harbour-solarcompass-*.aarch64.rpm` asset attached.
- Upload the RPM as a workflow artifact and support manual runs with
  `publish=false` for artifact-only builds.
- Document release preparation, tagging, manual dispatch, and the signing
  secret in `README.md` and the Sailfish packaging notes.

## Capabilities

### New Capabilities

- `release-automation`: tag validation, container RPM build/Harbour validation
  with optional signing, release-notes generation, workflow artifact upload,
  and GitHub release creation/update.

### Modified Capabilities

None.

## Impact

- New `.github/workflows/release.yml`, `scripts/ci/release_notes.py`, and
  `scripts/ci/sign-rpm.sh`; documentation updates in `README.md` and
  `apps/sailfish/notes/harbour-packaging.md`.
- Depends on the container build scripts added in #43; no app runtime,
  permissions, or persisted data changes.
