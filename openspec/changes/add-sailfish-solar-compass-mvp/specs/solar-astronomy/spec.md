# Spec Delta

## Purpose

Define the offline astronomy behaviour that turns a location, local date, and local time into sun position, solar event times and bearings, and photographic light windows.

## ADDED Requirements

### Requirement: Offline sun position calculation
The system SHALL compute the sun's azimuth and geometric (unrefracted) elevation for a coordinate and instant without network access. Azimuth MUST be strictly within `[0, 360)` clockwise from True North; elevation MUST be signed geometric degrees. Invalid coordinates MUST return a typed error.

#### Scenario: Sun position at a known instant
- **WHEN** the core is asked for the sun position at a valid coordinate and instant
- **THEN** it returns an azimuth in `[0, 360)` measured clockwise from True North and geometric elevation in degrees, using no network access

#### Scenario: Invalid coordinates are rejected
- **WHEN** a calculation is requested with latitude outside `[-90, 90]` or longitude outside `[-180, 180]`
- **THEN** the core returns a typed invalid-input error instead of a numeric result

#### Scenario: True North convention
- **WHEN** the sun is due north, east, south, or west of the observer
- **THEN** the reported azimuth is approximately `0`, `90`, `180`, or `270` degrees respectively, with no magnetic declination applied

#### Scenario: Azimuth normalization boundary
- **WHEN** a raw azimuth is a tiny negative value such as `-1e-16°`
- **THEN** normalization returns `0°`, never `360°`, so the result is strictly inside `[0, 360)`

#### Scenario: Exact pole or zenith
- **WHEN** the observer is at an exact pole or the sun is at exact zenith
- **THEN** clamping/epsilon guards return finite numbers without panic or `NaN`, using `0°` azimuth by convention while preserving valid elevation

### Requirement: Solar calculation accuracy and reference fixtures
The system SHALL validate astronomy results against committed offline reference fixtures with recorded sources, versions, and tolerances. Azimuth and geometric elevation MUST match within `0.5°` using circular angular difference; event/window times MUST match independent references within `2 minutes`.

#### Scenario: Fixture comparison within tolerances
- **WHEN** the offline astronomy test suite runs against committed reference fixtures
- **THEN** every fixture passes within the documented angular and time tolerances, using circular distance for bearings near `0°`/`360°`

#### Scenario: Geometric elevation is explicit in fixtures
- **WHEN** fixtures compare elevation values
- **THEN** the fixtures and docs state that they use geometric (unrefracted) elevation, not NOAA apparent/refracted elevation, and the tolerance is applied consistently

#### Scenario: Accuracy metadata is documented
- **WHEN** a fixture or tolerance is added or changed
- **THEN** the fixture file and `core/README.md` record the reference source/version, date, coordinate, elevation convention, and tolerance used

#### Scenario: Independent elevation and window fixtures
- **WHEN** the accuracy suite runs
- **THEN** it checks independent geometric-elevation expectations at solar noon and expected photographic-window times (for example Berlin 2026-06-21 morning/evening windows) in addition to sunrise/sunset fixtures

### Requirement: Solar event times for a local date
The system SHALL compute sunrise, sunset, and solar noon for a selected local calendar date and location, returned as instants plus local times in that location's IANA time zone. Sunrise and sunset MUST include the sun's azimuth at that instant. Missing events MUST be reported as unavailable with a reason, never a fabricated time.

#### Scenario: Normal mid-latitude day
- **WHEN** sunrise, sunset, and solar noon are requested for a location and local date with a normal day/night cycle
- **THEN** the core returns all three times and sunrise/sunset azimuths in the location's local time zone, ordered by instant: sunrise before solar noon before sunset

#### Scenario: Polar day or polar night
- **WHEN** the selected location and date have no sunrise or no sunset
- **THEN** the missing event is reported unavailable with `always_above` or `always_below`, and the other calculations remain available

#### Scenario: Solar noon at exact poles
- **WHEN** the selected location is at an exact pole and elevation has no interior daily maximum
- **THEN** solar noon is reported unavailable with reason `no_daily_extremum` instead of using a boundary value

#### Scenario: Daylight-saving transition date
- **WHEN** the selected local date is a daylight-saving transition day
- **THEN** local day bounds and event instants use the correct offsets for that date and remain consistent with the sun's actual position, including 23-hour and 25-hour days

### Requirement: Local-day boundaries and skipped dates
The system SHALL define a local day as the interval from the first valid instant of the selected civil date to the first valid instant whose local date is strictly greater than the selected date, searched across a UTC bracket covering UTC−12 through UTC+14 and transitions. A wholly skipped civil date MUST return `ErrorKind::SkippedDate`.

#### Scenario: Midnight or sub-hour DST transition
- **WHEN** local midnight is ambiguous, nonexistent, or offset by a half-hour/45-minute transition on the selected date
- **THEN** day bounds resolve to the first valid instant of the date and the first instant with a later local date, and events are searched within those exact bounds

#### Scenario: Day before a wholly skipped date
- **WHEN** the selected date is immediately before a skipped civil date (for example `Pacific/Apia` on 2011-12-29, followed by 2011-12-31)
- **THEN** the day end bound is the first instant of 2011-12-31 and the events for 2011-12-29 remain complete rather than ending early or empty

#### Scenario: Wholly skipped civil date
- **WHEN** the selected civil date does not exist in the location's time zone (for example `Pacific/Apia` on 2011-12-30)
- **THEN** the core returns `ErrorKind::SkippedDate` and does not silently compute events for another date

#### Scenario: Extreme offset dates
- **WHEN** the selected location is near UTC+14 or UTC−11
- **THEN** events are selected by the location's local civil date rather than by the UTC date

#### Scenario: Supported date range
- **WHEN** a date outside `1900-01-01..2100-12-31` is requested
- **THEN** the core returns a typed `InvalidInput` error rather than an internal error or silently truncated day bounds

### Requirement: Photographic blue-hour and golden-hour windows
The system SHALL compute morning and evening blue-hour and golden-hour windows for the selected location and local date. Default blue hour spans geometric elevation `-6°` to `-4°`; golden hour spans `-4°` to `+6°`. Available windows MUST include local start/end times, instants, and sun azimuths at start/end.

#### Scenario: Four windows on a normal day
- **WHEN** windows are requested for a location and date with a normal day/night cycle
- **THEN** the core returns morning blue, morning golden, evening golden, and evening blue windows in chronological order, each with start/end local times and start/end azimuths

#### Scenario: Solar-noon partitioning and multiple crossings
- **WHEN** a day has a 25-hour DST duration, high-latitude night crossings, or multiple same-direction threshold crossings
- **THEN** solar noon is the highest refined elevation maximum (earliest on tie), morning windows use rising crossing chains before solar noon, evening windows use falling crossing chains after solar noon, and the earliest valid chain (duration ≥ 1 s) is selected within each half

#### Scenario: Unavailable window reasons
- **WHEN** a window is unavailable on the selected date
- **THEN** it reports a distinct reason: `always_above`, `always_below`, `not_crossed`, `tangent` (touch within `1e-4°` or duration below 1 s), or `crosses_midnight` only when the chain is verified to straddle the local-day boundary (not merely excluded by the solar-noon partition)

#### Scenario: Polar twilight and grazing crossings
- **WHEN** a photographic window occurs without sunrise, or a threshold is crossed briefly near a grazing daily maximum/minimum, including extrema inside the first/last sampling intervals near midnight
- **THEN** the solver refines extrema in every sampling interval and brackets rising/falling branches separately so the event/window is found or correctly reported unavailable rather than missed by sparse sampling

#### Scenario: Chronological and directional consistency
- **WHEN** a window is available
- **THEN** its end instant is after its start instant by at least 1 second, and its start/end azimuths match the sun position calculated at the corresponding instants

### Requirement: Local time interpretation and preserved instants
The system SHALL interpret a selected date and wall-clock time in the selected location's IANA time zone, converting it to the correct absolute instant independently of the device time zone. It MUST handle ambiguous and nonexistent local times deterministically and preserve the resolved instant/offset for calculations and display.

#### Scenario: Remote location uses its own time zone
- **WHEN** the device is in one time zone and the selected location is in another
- **THEN** the selected local date/time and all returned event times are interpreted in the selected location's time zone

#### Scenario: Ambiguous local time during DST fall-back
- **WHEN** a wall-clock time occurs twice, such as Berlin `02:30` on 2026-10-25
- **THEN** manual wall-clock selection uses the earliest occurrence, while an explicit instant such as "Jump to Now" keeps and calculates from the supplied instant/offset instead of re-resolving to the earlier occurrence

#### Scenario: Nonexistent local time during DST spring-forward
- **WHEN** the selected local wall-clock time does not exist because of a forward transition
- **THEN** the core resolves it deterministically by shifting forward across the transition gap (including long historical gaps such as Vostok 1994-11-01) and exposes both the requested and resolved local time plus resolution metadata for the UI to surface

#### Scenario: Skipped date and long clock gap consistency
- **WHEN** a wall-clock time is resolved on a wholly skipped date (e.g. `Pacific/Apia` 2011-12-30 at 23:00) or across a long clock gap on a valid date
- **THEN** `resolve_local_minute`/`sun_position_at_local` return `SkippedDate` consistently for skipped dates, and resolve valid dates to the first valid local time after the gap with `gap_shifted`
