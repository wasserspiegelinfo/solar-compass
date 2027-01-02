# Spec Delta

## Purpose

Automates tagged Sailfish OS release builds, Harbour validation, optional RPM
signing, workflow artifact upload, and GitHub release publishing for Solar
Compass.

## ADDED Requirements

### Requirement: Release triggers and tag validation
The repository SHALL run the release workflow on `v*` tag pushes and manual
dispatch with a required tag input and publish toggle. The workflow MUST reject
tags that do not match the RPM spec `Version` and require write permission only
for publishing.

#### Scenario: Tag push builds matching release
- **WHEN** a tag `vX.Y.Z` is pushed and matches the spec `Version`
- **THEN** the release workflow starts for that tag and proceeds to build

#### Scenario: Mismatched tag fails early
- **WHEN** the tag version does not match the spec `Version`
- **THEN** validation fails before building and no release is published

### Requirement: Release RPM build and Harbour validation
The release workflow SHALL cross-compile the Rust core and Sailfish FFI in the
pinned Sailfish OS platform SDK container, build the monorepo Sailfish RPM,
and run Harbour validation on the produced package.

#### Scenario: Valid release package is produced
- **WHEN** the release workflow builds a valid tag
- **THEN** the container build produces `harbour-solarcompass-*.aarch64.rpm` that passes `rpmvalidation`

### Requirement: Optional release signing
When the `HARBOUR_SIGNING_KEY` secret is configured, the release workflow SHALL
sign the RPM inside the container and verify the signature; without the secret
the unsigned package is still built and published.

#### Scenario: Signing key configured
- **WHEN** `HARBOUR_SIGNING_KEY` is available
- **THEN** the RPM is signed and signature verification succeeds before collection

#### Scenario: Signing key absent
- **WHEN** `HARBOUR_SIGNING_KEY` is not configured
- **THEN** the workflow completes with an unsigned RPM

### Requirement: Release artifacts and GitHub release
The release workflow SHALL upload the RPM as a workflow artifact and, unless
manual dispatch sets `publish=false`, create or update a GitHub release titled
`Solar Compass X.Y.Z` with the RPM attached and release notes generated from
the spec `%changelog` including the SHA-256 checksum.

#### Scenario: Tag push publishes release
- **WHEN** a tag push build completes
- **THEN** the workflow creates or updates the GitHub release with the RPM asset and notes

#### Scenario: Manual artifact-only run
- **WHEN** manual dispatch sets `publish=false`
- **THEN** the RPM workflow artifact is uploaded without creating or updating a GitHub release

### Requirement: Release documentation
The repository SHALL document release preparation, tag creation, manual
dispatch, signing secret setup, and artifact naming.

#### Scenario: Maintainer prepares a release
- **WHEN** a maintainer follows the README release instructions
- **THEN** the documented spec/about updates, tag format, and workflow behavior match the implementation
