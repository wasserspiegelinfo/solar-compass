# Verification

## Local checks

- `task deps` followed by `task lint`, `task test`, `task smoke`, and `task i18n`
  passed offline; `task deps`/`task lint`/`task test` also passed with a clean
  `CARGO_HOME`.
- `bash -n scripts/ci/build-rust.sh scripts/ci/build-rpm.sh` passed, and
  `.github/workflows/ci.yml` parsed as YAML.
- Local pinned-container runs of `scripts/ci/build-rust.sh` and
  `scripts/ci/build-rpm.sh` produced
  `harbour-solarcompass-0.1-1.aarch64.rpm`, passed `rpmvalidation` (all Harbour
  checks), and left tracked translation catalogs unchanged.

## GitHub Actions

- Pull request: https://github.com/wasserspiegelinfo/solar-compass/pull/43
- CI run: https://github.com/wasserspiegelinfo/solar-compass/actions/runs/53338570652
  - Rust lint and tests: pass
  - Host smoke tests: pass
  - Offline i18n checks: pass
  - Sailfish SDK build and Harbour validation: pass

Each job runs its checks as direct shell steps without `continue-on-error`, so
non-zero exits from the Task commands or container scripts fail the job and the
workflow.

## OpenCodeReview triage

Addressed before the PR run:

- Pinned all third-party actions to full commit SHAs (verified tags/branches).
- Filtered debug RPMs from artifact verification and Harbour validation.
- Hardened script ownership/copy behavior, `.ts` catalog globbing, and wrapper
  quoting; validated `aarch64` for `build-rust.sh`.
- Added explicit comments for container temp-dir permissions and privileged
  `mb2` execution; validated libatomic source presence.
- Corrected the design to match `go-task/setup-task` and the actual container
  rpmlint behavior.

Triage of remaining low-severity suggestions:

- Cargo/SDK caching: not added in this change; the pinned container build
  completes in under four minutes on GitHub-hosted runners.
- Rust version pinning inside the SDK container matches the sibling workflow;
  can be pinned separately if toolchain drift appears.
- `graphify-out/` is an untracked local analysis output and is not included in
  the PR.
