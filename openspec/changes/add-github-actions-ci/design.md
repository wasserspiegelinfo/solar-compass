# Design

## Context

See `proposal.md` / issue #35. The repository has no `.github/workflows`.
Local checks already exist as root Taskfile tasks, and the Sailfish app is
nested under `apps/sailfish/` with a workspace containing `core/` and
`apps/sailfish/rust/`. The sibling `../sailfish-app` CI uses a pinned Sailfish
OS 5.1.0.11 platform SDK container and two scripts (`build-rust.sh`,
`build-rpm.sh`), but assumes the app is the repository root.

The pinned container provides `mb2` and the Harbour RPM validator
(`rpmvalidation`), but `sfdk` is only an engine shim and the tooling `rpmlint`
binary is broken when invoked directly (the `mb2 build` process reports its own
rpmlint session). A local experiment confirmed `rpmvalidation -t
SailfishOS-5.1.0.11-aarch64 <rpm>` passes on the existing RPM when the RPM path
is under `/home/mersdk/`.

## Goals / Non-Goals

**Goals:**
- Make PRs fail on Rust lint/test, host smoke, i18n, Sailfish build, Harbour
  validation, catalog drift, or missing RPM artifact failures.
- Reuse the existing Taskfile commands locally and in CI.
- Run real Harbour validation inside the pinned container without a separate
  full-SDK runner.

**Non-Goals:**
- Release/tag workflow, RPM signing, and GitHub Release publishing.
- Resurrecting broken container `rpmlint`; local `task check` remains the
  full-SDK Harbour + rpmlint + rpmspec path.
- Replacing the local `sfdk` engine workflow or changing app code/package
  behavior.

## Decisions

### Workflow layout and Task CLI
Use `.github/workflows/ci.yml` with triggers (`pull_request`, `push` to `main`,
`workflow_dispatch`), `permissions: contents: read`, and ref-based concurrency
cancellation, matching the sibling workflow.

Run four parallel jobs: `rust`, `smoke`, `i18n`, and `sailfish-build`. Install a
pinned Task CLI (`go-task/setup-task`, pinned to a commit SHA and Task 3.55.0)
in the host jobs and invoke the existing `task deps`, `task lint`, `task test`,
`task smoke`, and `task i18n` commands. Pin third-party actions to commit SHAs.
Rationale: CI exercises the same commands contributors run, and the root `i18n`
alias already exists from #34. Alternative: duplicate underlying
`cargo`/`python3` commands like the sibling, which drifts from local Taskfiles
and leaves `task` untested.

Each host job that runs offline Cargo tasks runs `task deps` first. The smoke
job installs the Rust stable toolchain and relies on `ubuntu-latest` `g++` and
Python. No Qt or Sailfish SDK is needed for host jobs.

### Monorepo Sailfish CI scripts
Add `scripts/ci/build-rust.sh` and `scripts/ci/build-rpm.sh`, adapted from the
sibling scripts:

- `build-rust.sh` stages `Cargo.toml`, `Cargo.lock`, `core/`, and
  `apps/sailfish/rust/` (excluding `target/` and `include/`) into
  `/home/mersdk/ws-rust`, installs the i686 Rust toolchain plus the aarch64
  target in the container, creates the cross-compiler wrappers, builds
  `solar-sailfish-ffi` in release mode, and exports
  `libsolar_sailfish_ffi.a` plus generated `include/` to `/artifacts`.
- `build-rpm.sh` copies the checkout into `/home/mersdk/ws-build`, removes
  `.git`, `.sfdk`, `RPMS`, generated build artifacts, and any stale Rust
  artifacts, injects the exported staticlib and headers at the paths
  `harbour-solarcompass.pro` expects, records checksums of both tracked `.ts`
  catalogs, runs `mb2 -t SailfishOS-5.1.0.11-aarch64 build` from
  `apps/sailfish/`, compares catalog checksums, runs `rpmvalidation` on the
  produced RPM, and copies it to `/out`.

Use two container invocations as the sibling does: cross-build with
`--security-opt seccomp=unconfined` (32-bit SDK userland needs network syscalls)
and package build with `--privileged`. Source is mounted read-only; artifacts
and RPM output are passed through host temp directories. Keeping the two-step
boundary preserves the sibling's proven container setup and makes artifact
handoff explicit.

### Harbour validation in the build container
Call `rpmvalidation -t "SailfishOS-${SFOS_RELEASE}-${SFOS_ARCH}"` directly on
the built RPM before copying it out. Do not add `--suites`; the image's
essential suite is `harbour`. Keep the RPM under `/home/mersdk/...` because the
validator invokes `sb2` and its sandbox cannot see `/tmp` or arbitrary mounts.
Rationale: this provides real Jolla Harbour intake checks in CI. Alternative:
mirror the sibling's build-only check, which would miss Harbour violations.

### Catalog stability check
Compare SHA-256 checksums of
`apps/sailfish/translations/harbour-solarcompass.ts` and
`harbour-solarcompass-de.ts` before and after `mb2 build` inside the copied
workspace; fail on any difference. Rationale: `lupdate` runs during qmake and
must not dirty tracked catalogs; the `.git` directory is removed in the copy, so
checksum comparison is simpler than `git diff`. Alternative: rely on `task i18n`
catalog/source checks, which do not detect formatting-only rewrites by
`lupdate`.

### Documentation
Add a concise CI section to `README.md` listing the jobs and local equivalents
(`task deps`, `task lint`, `task test`, `task smoke`, `task i18n`,
`task build`, `task check`). Update `apps/sailfish/notes/harbour-packaging.md`
to note that CI runs `mb2` + `rpmvalidation` in the pinned container while
`task check` remains the local full-SDK validation. No Taskfile changes are
needed.

## Risks / Trade-offs

- **Container image/network dependency**: rustup and Cargo downloads happen
  inside the container on each run, adding time and external network needs.
  Mitigate with the pinned image digest and sibling-style job timeout
  (30–45 minutes).
- **Harbour validator path constraint**: moving the RPM or running validation
  from `/tmp` causes `sb2` lookup failures. Mitigate by validating the RPM under
  `/home/mersdk/ws-build` before copying it to `/out`.
- **`lupdate` tool differences**: SDK container lupdate may rewrite catalogs
  differently from local Qt. That is the intended failure signal; refresh
  catalogs in the SDK environment if it occurs.
- **Task action supply chain**: pin the Task setup action and version rather than
  using a floating release.
- **No separate rpmlint step**: CI relies on the rpmlint session reported by
  `mb2 build` and the Harbour validator; the direct tooling `rpmlint` binary is
  broken. Local `task check` remains the full-SDK Harbour + rpmlint + rpmspec
  validation path.
