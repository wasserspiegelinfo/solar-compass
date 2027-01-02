# Spec Delta

## ADDED Requirements

### Requirement: Core-owned canonical enum token source
Canonical token strings for every core-owned enum—error kinds/details, availability reasons, time resolution and occurrence kinds, window IDs, relative status/boundary/unavailable kinds, and any moved formatting enums—SHALL be defined once in Rust and exposed across FFI, C++, and QML. C++ token helpers SHALL be a checked mirror of the Rust values; hand-written duplicate token tables and QML constant maps MUST fail an offline check when they drift.

#### Scenario: Rust token changes without C++ or QML update
- **WHEN** a core enum token value changes and a C++ helper or QML constant still holds the old value
- **THEN** the offline identifier check fails and reports the mismatched token and layer

#### Scenario: QML constant map key points at wrong token
- **WHEN** a QML `appConstants` key such as `boundaryKind.sunrise` is bound to another canonical token such as the sunset token
- **THEN** the offline identifier check fails instead of passing because both tokens exist in C++

#### Scenario: QML still uses shared constants
- **WHEN** QML compares or renders a status, boundary, reason, window, resolution, or error identifier
- **THEN** it references the shared constants populated from the canonical core tokens rather than inline literals

#### Scenario: Sailfish-only tokens remain valid
- **WHEN** compass sensor/trust, GPS, settings, trace, or schema identifiers are used
- **THEN** their existing stable values and centralized C++ mappings remain unchanged and locale-independent
