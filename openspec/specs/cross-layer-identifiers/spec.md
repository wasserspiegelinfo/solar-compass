# cross-layer-identifiers Specification

## Purpose

Define one stable, typed set of cross-layer identifiers so Rust/FFI, C++, and QML agree on statuses, reasons, keys, and UI resources while keeping localized labels separate.

## Requirements

### Requirement: Centralized typed cross-layer identifiers
Stable identifiers crossing Rust/FFI, C++, and QML — error kinds and details, availability reasons, time resolution and occurrence kinds, window IDs, compass indicator/reason/warning states, GPS/startup error kinds, and day/sun statuses — SHALL be defined once as typed enums or named constants with centralized mapping helpers. QML MUST use shared constants or enums instead of repeated string literals for identifier comparisons and model fields.

#### Scenario: QML uses shared identifiers
- **WHEN** QML checks or renders a resolution kind, occurrence kind, availability reason, window ID, compass state, warning, or error identifier
- **THEN** it references shared constants or enums rather than inline string literals such as `gap_shifted`, `crosses_midnight`, or `morning_blue`

#### Scenario: Unknown identifier fallback
- **WHEN** an unrecognized identifier reaches a mapping helper
- **THEN** the helper maps it to an explicit safe fallback instead of treating it as a valid state

### Requirement: Stable wire and persistence identifiers separated from labels
FFI/wire serialized identifiers, settings keys (`active/name`, `active/lat`, `active/lon`, `active/tz`, `saved_locations_json`), the `settings.ini` file name, trace event names, and QML/model field keys SHALL remain stable, locale-independent, and separate from localized text. Changing display language or refactoring labels MUST NOT rename or translate them.

#### Scenario: Locale-independent persistence and wire identifiers
- **WHEN** the app runs in English or German
- **THEN** the same settings keys, trace event names, FFI enum identifiers, ISO dates/times, and numeric values are used

#### Scenario: Existing settings remain readable
- **WHEN** an existing `settings.ini` written with the current keys is loaded after this change
- **THEN** active and saved locations load unchanged without migrating or renaming keys

#### Scenario: Labels stay separate from identifiers
- **WHEN** an error, reason, or window identifier is shown to the user
- **THEN** its localized label comes from a translation mapping while the underlying identifier stays unchanged

### Requirement: Errors classified by typed identifiers not text
The Rust core and FFI SHALL expose typed classifications for conditions shown to users, and C++/QML MUST classify and translate errors by those identifiers rather than matching human-readable message text. Each distinct user-facing failure condition, such as duplicate saved name, invalid time zone, skipped date, corrupt saved data, or persistence failure, MUST have a stable typed classification sufficient to choose its localized message.

#### Scenario: Duplicate saved name localized without text parsing
- **WHEN** saving or renaming a saved location fails because the name already exists
- **THEN** the UI selects a localized duplicate-name message from the typed classification without inspecting diagnostic message text

#### Scenario: Diagnostic text change keeps UI behavior
- **WHEN** an English diagnostic message for the same failure condition changes wording
- **THEN** the UI classification and localized message remain the same

### Requirement: Centralized non-text UI resources
Theme icon sources, dial and light-window colors, and other non-text resource identifiers shared across QML SHALL be defined once in shared constants. The same logical resource, such as a window color shown on the dial, schedule, and cover or the edit, delete, and refresh icons, MUST resolve from one source of truth.

#### Scenario: Window colors have one source
- **WHEN** the same light window is rendered on the dial wedge, schedule swatch, and cover indicator
- **THEN** all three use the same shared color constant

#### Scenario: Icon sources centralized
- **WHEN** the locations edit/delete icons or the cover refresh icon are referenced
- **THEN** their theme URLs come from shared constants and no duplicated theme URL literals remain in QML

### Requirement: Identifier mapping checks
Offline host checks SHALL verify that C++ mappings cover every Rust/FFI enum variant, QML constants match the C++/FFI stable identifiers, and controller settings keys, trace event names, and schema keys use the centralized constants with existing values preserved. A mismatch SHALL fail the check.

#### Scenario: Mapping drift fails
- **WHEN** an FFI enum gains a variant or a QML constant drifts from its C++/FFI identifier
- **THEN** the offline check fails and identifies the mismatched identifier

#### Scenario: Stable keys verified
- **WHEN** the check inspects controller settings, trace, and schema identifiers
- **THEN** it confirms they use shared constants and retain the existing stable values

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
