# Design

## Context

See `proposal.md` and the sibling `wasserspiegel-sailfish` release workflow.
This repository is a monorepo with the Sailfish RPM spec at
`apps/sailfish/rpm/harbour-solarcompass.spec`; CI build scripts are added in
#43.

## Goals / Non-Goals

**Goals:**
- Build, validate, optionally sign, attach, and publish releases from `v*` tags
  or manual dispatch.
- Validate tag/spec version consistency and generate notes from `%changelog`.

**Non-Goals:**
- Updating app version/changelog automatically (release preparation remains a
  commit before tagging).
- Building armv7/i486 packages; aarch64 remains the supported target.

## Decisions

- **Tag resolution and source/tool checkouts:** resolve the tag from `github.ref_name`
  on tag push or `inputs.tag` on dispatch; checkout the tag as `source` and the
  workflow commit as `tools`, matching the sibling workflow. This lets reruns
  of an existing tag use current release tooling while packaging tagged source.
- **Shared container scripts:** call `tools/scripts/ci/build-rust.sh` and
  `tools/scripts/ci/build-rpm.sh` from the pinned Sailfish OS 5.1.0.11 image.
  Build scripts run without the signing secret. A separate unprivileged
  container invocation runs `scripts/ci/sign-rpm.sh` with only the built RPM
  mounted, imports the key into a temporary GPG home, signs and verifies the
  package, and never exposes the key to the source build.
- **Release notes script:** adapt the sibling `release_notes.py` with the
  monorepo spec path and `Solar Compass` titles; reject tag/spec version
  mismatches and include asset/SHA-256 metadata. Add `--self-test` coverage for
  version normalization, changelog parsing, and tag validation.
- **Permissions/action pinning:** use `permissions: contents: write` only for
  release publishing, and pin checkout/upload-artifact actions to full commit
  SHAs.

## Risks / Trade-offs

- **Signing secret absent:** workflow still builds/validates and publishes an
  unsigned RPM; signing requires `HARBOUR_SIGNING_KEY`, matching sibling.
- **Depends on #43:** container build scripts and signing support land with the
  CI PR; merge #43 before enabling tag releases.
- **Tag/spec mismatch:** intentionally fails early before building.
