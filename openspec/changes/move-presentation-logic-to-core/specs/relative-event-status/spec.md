# Spec Delta

## ADDED Requirements

### Requirement: Shared core status selection and schedule order
Relative status selection and schedule event ordering SHALL be owned by platform-neutral core and exposed through typed FFI results. The Sailfish controller SHALL consume those results without reimplementing boundary selection, duration decomposition, or ordering; QML SHALL remain responsible only for localized wording, plurals, and accessibility binding.

#### Scenario: Selection behavior preserved across platforms
- **WHEN** a platform evaluates a selected UTC instant against events and windows
- **THEN** the shared core result supplies status kind, boundary kind, window ID, hours/minutes, less-than-minute/just-now flags, and unavailable reason equivalent to the current relative-event-status contract

#### Scenario: Controller delegates instead of duplicating
- **WHEN** the day schedule, selected instant, location, date, or live minute changes
- **THEN** the Sailfish controller refreshes its status map from the shared core/FFI result and emits the same property notifications without a local C++ selection algorithm

#### Scenario: Localized rendering unchanged
- **WHEN** QML renders current, upcoming, past, polar, skipped-date, or loading states in English or German
- **THEN** wording, plural forms, and accessible text match the existing behavior using only the typed result and translation helpers
