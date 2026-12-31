# Spec Delta

## Purpose

Define the reusable Rust core boundary and thin FFI separation that lets future Android and iOS apps share solar and location logic without Sailfish-specific code.

## ADDED Requirements

### Requirement: Platform-neutral core crate
The shared Rust core MUST contain astronomy, solar-window, time-zone, city-search, and location data rules without depending on Sailfish OS, QML, Qt, C++, or mobile-platform APIs. It MUST build and run its tests on a normal host toolchain with no Sailfish SDK installed.

#### Scenario: Host build and tests
- **WHEN** the core test suite is run on a host machine
- **THEN** all deterministic solar, time-zone, and city-search tests pass without any Sailfish SDK or network access

#### Scenario: No platform coupling in core
- **WHEN** the core crate's dependencies and public API are inspected
- **THEN** they contain no Sailfish, QML, Qt, JNI, Swift, or platform-specific UI types

### Requirement: Minimal dependency footprint
The core dependency tree MUST contain no networking, TLS, OpenSSL, terminal-UI, CLI-parser, or async-runtime crates. Astronomy and city data imported from third-party code MUST be a minimal vendored subset with license attribution, not a dependency on a crate that pulls unrelated runtime modules.

#### Scenario: Dependency tree inspection
- **WHEN** `cargo tree -p solar-core` is inspected
- **THEN** dependencies are limited to the declared lightweight pure-Rust libraries and contain no `reqwest`, `native-tls`, `openssl-sys`, `ratatui`, `crossterm`, or `clap`

#### Scenario: Attribution and offline behaviour
- **WHEN** vendored astronomy or city data is present in the core
- **THEN** its license/attribution file is included and shipped with the app, and core calculations and city search run with no network access

### Requirement: Thin per-platform FFI boundary
Each platform app MUST access the shared core through its own thin bridge layer rather than embedding core logic in UI code. The bridge MUST use non-throwing value DTOs and shared enum kinds for errors, availability reasons, and time-resolution metadata, and MUST NOT expose Rust panics to the platform layer.

#### Scenario: Typed errors across FFI
- **WHEN** the core rejects invalid input or a calculation is unavailable through the platform bridge
- **THEN** the platform layer receives a stable enum/kind value and does not classify errors by matching human-readable message text or parsing exception strings

#### Scenario: DST-resolved data crosses FFI
- **WHEN** a calculation involves an ambiguous or skipped local time or "Jump to Now" instant
- **THEN** the bridge returns the resolved instant/offset, resolution kind, availability reasons, and local display time in the value DTO

#### Scenario: No panic crosses the boundary
- **WHEN** a bridge entry point is exercised with a test-injected panic through the test-only FFI seam or unexpected input
- **THEN** unwind remains enabled and the bridge returns a defined internal-error DTO instead of unwinding into the platform layer

#### Scenario: Potentially blocking work stays off the UI thread
- **WHEN** a platform app calls multi-step or potentially blocking core operations such as day computation or city search
- **THEN** the UI can invoke them without blocking the main thread and receives results through its platform event mechanism; trivial per-minute sun-position math may run synchronously

### Requirement: Extensible multi-platform repository layout
The repository MUST keep the shared core separate from the first Sailfish app so later Android and iOS apps can add their own build and bridge directories while depending on the same core. Core crates MUST NOT depend on any app or platform bridge crate.

#### Scenario: Sailfish app uses shared core
- **WHEN** the Sailfish app is built
- **THEN** it links the shared core through its thin Sailfish bridge and contains only Sailfish-specific UI, platform glue, packaging, and FFI code

#### Scenario: Future platform added without core changes
- **WHEN** a future Android or iOS app is introduced in the repository
- **THEN** it can depend on the shared core crate and add its own bridge/build files without adding platform-specific code to the core or to the Sailfish app
