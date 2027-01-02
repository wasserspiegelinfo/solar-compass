# Tasks

## 1. Release tooling

- [x] 1.1 Add `scripts/ci/release_notes.py` with tag/spec validation, changelog parsing, asset/SHA-256 notes, and `--self-test`; verify self-test and current spec/tag generation pass.
- [x] 1.2 Add `scripts/ci/sign-rpm.sh` as a separate unprivileged container signing step; verify signed container build succeeds and produces a signed RPM that passes `rpmvalidation`.

## 2. Release workflow

- [x] 2.1 Add `.github/workflows/release.yml` with tag push and manual dispatch triggers, source/tools checkouts, tag validation, container Rust/RPM build with optional signing, artifact collection/upload, and GitHub release create/update; verify workflow YAML parses and release_notes validation succeeds locally.
- [x] 2.2 Document release preparation, tagging, manual dispatch, signing secret, and local release fallback in `README.md` and `apps/sailfish/notes/harbour-packaging.md`; verify documented commands and paths match the workflow and spec.

## 3. Verification

- [x] 3.1 Run release notes self-test, matching tag validation, mismatched tag failure, and YAML parsing; confirm local signed/unsigned container RPM builds and Harbour validation pass.

## Workflow follow-up

- #43 is merged; tag-triggered releases can be enabled once this release workflow merges.
