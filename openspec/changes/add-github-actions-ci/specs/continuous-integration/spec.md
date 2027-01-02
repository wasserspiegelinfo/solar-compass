# Spec Delta

## Purpose

Automated pull-request and main-branch CI verifies the shared Rust workspace,
host C++ smoke tests, offline localization checks, and the Sailfish OS package
before changes merge.

## ADDED Requirements

### Requirement: CI triggers and execution policy
The repository SHALL run a GitHub Actions CI workflow on pull requests, pushes
to `main`, and manual dispatch. The workflow MUST use read-only repository
permissions and cancel superseded runs for the same ref.

#### Scenario: Pull request runs checks
- **WHEN** a pull request targets the repository
- **THEN** the CI workflow runs for the pull request with read-only permissions

#### Scenario: Superseded run is cancelled
- **WHEN** a new workflow run starts for the same ref while an earlier run is in progress
- **THEN** the earlier run is cancelled

#### Scenario: Manual run is available
- **WHEN** a maintainer dispatches the CI workflow manually
- **THEN** the workflow runs without requiring a new commit

### Requirement: Rust lint and workspace tests
CI SHALL fetch workspace Rust dependencies and run formatting checks, clippy
with warnings denied, and locked workspace tests. The job MUST fail when any
of these checks fail.

#### Scenario: Rust regression fails CI
- **WHEN** formatting, clippy, or workspace tests fail in a pull request
- **THEN** the Rust CI job fails and the workflow fails

#### Scenario: Offline tasks after dependency fetch
- **WHEN** the Rust CI job runs on a clean runner
- **THEN** it fetches Cargo dependencies before executing the offline locked checks

### Requirement: Host smoke tests
CI SHALL run the host C++ FFI bridge, Qt-free state, and shared-identifier smoke
tests using the repository's smoke task. The job MUST fail when any smoke test
fails.

#### Scenario: Host smoke failure fails CI
- **WHEN** the host bridge, state, or identifier smoke test fails
- **THEN** the smoke CI job fails and the workflow fails

### Requirement: Offline localization checks
CI SHALL run the i18n checker self-test and the repository translation, UI
literal, and shared-identifier checks. The job MUST fail on any checker failure.

#### Scenario: Translation drift fails CI
- **WHEN** a QML/C++ user-facing literal, translation catalog, or shared
  identifier check reports an error
- **THEN** the i18n CI job fails and the workflow fails

#### Scenario: Checker self-test runs in CI
- **WHEN** the i18n CI job executes
- **THEN** the checker self-test runs before the repository i18n check

### Requirement: Sailfish SDK cross-build and package
CI SHALL cross-compile the shared Rust core and Sailfish FFI staticlib for
aarch64, build the Sailfish RPM from the nested Sailfish app, and verify that a
`harbour-solarcompass-*.rpm` artifact is produced. The job MUST fail when the
cross-build, package build, or artifact verification fails.

#### Scenario: Sailfish build failure fails CI
- **WHEN** the Rust cross-build or Sailfish RPM build fails
- **THEN** the Sailfish CI job fails and the workflow fails

#### Scenario: Missing RPM artifact fails CI
- **WHEN** the Sailfish build completes without producing a matching RPM
- **THEN** artifact verification fails and the workflow fails

### Requirement: Harbour validation in Sailfish CI
The Sailfish CI build SHALL run the pinned Sailfish OS platform SDK image's
Harbour RPM validator against the built package. The job MUST fail when Harbour
validation fails.

#### Scenario: Harbour violation fails CI
- **WHEN** the built RPM violates an essential Harbour validation rule
- **THEN** the Sailfish CI job fails and the workflow fails

#### Scenario: Valid package passes validation
- **WHEN** the built RPM satisfies all essential Harbour validation rules
- **THEN** the validator completes successfully and the job continues to artifact verification

### Requirement: Translation catalog stability after build
The Sailfish CI build SHALL verify that building the RPM does not modify the
tracked `.ts` translation catalogs. The job MUST fail when the build changes
either catalog.

#### Scenario: Build dirties translation catalogs
- **WHEN** the Sailfish package build modifies a tracked `.ts` catalog
- **THEN** the catalog-stability check fails and the workflow fails

### Requirement: Documented local CI equivalents
The repository SHALL document the CI jobs and locally runnable equivalent
commands, including the distinction between container Harbour validation and
local full-SDK `task check` validation.

#### Scenario: Contributor runs checks locally
- **WHEN** a contributor reads the build documentation
- **THEN** they can find local commands matching the Rust, smoke, i18n, and CI
  package checks without opening the workflow file
