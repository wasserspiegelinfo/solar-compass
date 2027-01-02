# Spec Delta

## ADDED Requirements

### Requirement: Shared core status selection and schedule order
Relative status selection and schedule ordering SHALL be owned by platform-neutral core behind typed FFI results. Selection SHALL classify polar day/night first, then prefer active window, exact boundary, nearest future boundary, and most recent past boundary. The Sailfish controller SHALL consume core results without reimplementing selection, durations, or ordering; QML SHALL keep localized wording, plurals, and accessibility binding.

#### Scenario: Selection behavior preserved across platforms
- **WHEN** a platform evaluates a selected UTC instant against events and windows, including a current window, an exact noon boundary with a later sunset, polar day/night, or DST overlap/gap instants
- **THEN** the shared core result supplies status kind, boundary kind, window ID, hours/minutes, less-than-minute/just-now flags, and unavailable reason equivalent to the current relative-event-status contract and precedence

#### Scenario: Controller delegates instead of duplicating
- **WHEN** the day schedule, selected instant, location, date, or live minute changes
- **THEN** the Sailfish controller refreshes its status map from the shared core/FFI result and emits the same property notifications without a local C++ selection algorithm

#### Scenario: Cleared, skipped, and empty schedules stay distinct
- **WHEN** a location/date rollover clears or leaves the day request pending, a skipped date returns its typed error, or a successful schedule has no usable boundaries
- **THEN** the controller shows loading, skipped-date error, or unavailable respectively without leaking status from the previous location/date

#### Scenario: Localized rendering unchanged
- **WHEN** QML renders current, upcoming, past, polar, skipped-date, or loading states in English or German
- **THEN** wording, plural forms, and accessible text match the existing behavior using only the typed result and translation helpers
