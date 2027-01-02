# Spec Delta

## ADDED Requirements

### Requirement: Core-owned canonical enum token source
Canonical token strings for every core-owned enum—error kinds/details, availability reasons, time resolution and occurrence kinds, window IDs, relative status/boundary/unavailable kinds, and any moved formatting enums—SHALL be defined once in Rust and exposed across FFI, C++, and QML. C++ token helpers SHALL delegate to or be verified against the Rust values; hand-written duplicate token tables MUST fail an offline check when they drift.

#### Scenario: Rust token changes without C++ or QML update
- **WHEN** a core enum token value changes and a C++ helper or QML constant still holds the old value
- **THEN** the offline identifier check fails and reports the mismatched token and layer

#### Scenario: QML still uses shared constants
- **WHEN** QML compares or renders a status, boundary, reason, window, resolution, or error identifier
- **THEN** it references the shared constants populated from the canonical core tokens rather than inline literals

#### Scenario: Sailfish-only tokens remain valid
- **WHEN** compass sensor/trust, GPS, settings, trace, or schema identifiers are used
- **THEN** their existing stable values and centralized C++ mappings remain unchanged and locale-independent
