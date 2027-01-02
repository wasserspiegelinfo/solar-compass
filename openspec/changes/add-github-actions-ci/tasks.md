# Tasks

## 1. Host CI workflow

- [x] 1.1 Add `.github/workflows/ci.yml` with `pull_request`, `push` to `main`, and `workflow_dispatch` triggers, `permissions: contents: read`, and ref-based concurrency cancellation; verify the workflow YAML parses successfully.
- [x] 1.2 Add the `rust` job that installs the pinned Rust toolchain/components and Task CLI, runs `task deps`, then runs `task lint` and `task test`; verify those three commands pass locally from a clean Cargo cache.
- [x] 1.3 Add the `smoke` job that installs the pinned Rust toolchain and Task CLI, runs `task deps`, then runs `task smoke`; verify `task smoke` passes locally and requires no Qt or Sailfish SDK.
- [x] 1.4 Add the `i18n` job that installs the Task CLI and runs `task i18n`; verify `task i18n` runs both the checker self-test and repository check and fails on a deliberately broken check (or confirm the existing self-test exercises the failure path).

## 2. Sailfish SDK CI scripts

- [x] 2.1 Add `scripts/ci/build-rust.sh` adapted for the monorepo: stage `Cargo.toml`, `Cargo.lock`, `core/`, and `apps/sailfish/rust/`, cross-compile `solar-sailfish-ffi` for aarch64 in the pinned container, and export the staticlib and generated headers; verify `bash -n scripts/ci/build-rust.sh` and a local container run produce both artifacts.
- [x] 2.2 Add `scripts/ci/build-rpm.sh`: copy the checkout under `/home/mersdk`, inject the Rust artifacts into `apps/sailfish/rust/`, record `.ts` catalog checksums, run `mb2 -t SailfishOS-5.1.0.11-aarch64 build` from `apps/sailfish/`, fail on catalog drift, run `rpmvalidation` on the built RPM, and copy it to the output directory; verify `bash -n scripts/ci/build-rpm.sh` and a local container run produce a validated `harbour-solarcompass-*.rpm`.
- [x] 2.3 Add the `sailfish-build` job to `.github/workflows/ci.yml` using the pinned platform SDK image digest, `SFOS_RELEASE`/`SFOS_ARCH`, the two container script invocations, and an artifact-verification step for `harbour-solarcompass-*.rpm`; verify the workflow YAML parses and the local container steps produce the expected RPM.

## 3. CI documentation

- [x] 3.1 Add a CI section to `README.md` listing the four jobs and locally runnable equivalents (`task deps`, `task lint`, `task test`, `task smoke`, `task i18n`, `task build`, `task check`); verify every documented command exists via `task --list`.
- [x] 3.2 Update `apps/sailfish/notes/harbour-packaging.md` to distinguish CI container `mb2` + `rpmvalidation` from local full-SDK `task check` (Harbour + rpmlint + rpmspec); verify the notes match the implemented CI scripts and commands.

## 4. Integration verification

- [x] 4.1 Run the complete host check sequence offline after dependency fetch (`task lint`, `task test`, `task smoke`, `task i18n`) and confirm all pass.
- [x] 4.2 Run the CI Sailfish container steps end-to-end against the checkout and confirm the RPM artifact exists, passes `rpmvalidation`, and the tracked `.ts` catalogs are unchanged.
- [ ] 4.3 Verify the workflow on GitHub Actions (PR or `workflow_dispatch`) runs all four jobs and that a failing Rust/smoke/i18n/Sailfish check fails the workflow; record the run link in the change verification notes.

## Workflow follow-up

- Archive the change after implementation and required review checks are complete.
