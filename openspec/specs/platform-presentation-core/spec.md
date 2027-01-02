# platform-presentation-core Specification

## Purpose

Provide reusable, platform-neutral presentation rules in solar-core—dial geometry, formatting rules, relative-status selection/order, and canonical enum tokens—so every platform view stays thin and behaves identically offline.

## Requirements

### Requirement: Platform-neutral dial geometry
The core SHALL provide pure day dial geometry (day sky arc, light-window wedges, typed day-arc azimuth membership) and normalized sun/declination marker bearings computed independently of the day snapshot. Angles SHALL be degrees clockwise from True North; sweeps SHALL be signed (positive clockwise). Platform views MUST receive typed DTO fields through FFI and perform only drawing/layout math, never angle normalization or arc-sweep business rules.

#### Scenario: Full and partial day arcs
- **WHEN** a day snapshot has sunrise and sunset azimuths, or only one boundary plus solar noon
- **THEN** core returns no arc, a full-day arc, or a signed start azimuth and sweep through the solar-noon side, including south-hemisphere counterclockwise paths and north-wrap paths

#### Scenario: Polar day and night
- **WHEN** sunrise and sunset are unavailable as always above or always below the horizon
- **THEN** core returns a full-day arc for polar day and no arc for polar night without relying on QML reason checks

#### Scenario: Window wedges and normalization
- **WHEN** windows have available finite start/end azimuths, reversed order, or wrap across north
- **THEN** each wedge carries a valid flag, start azimuth, and shortest signed delta in `(-180, 180]`, and unavailable or non-finite inputs are skipped

#### Scenario: Star exclusion predicate
- **WHEN** a platform drawing layer asks whether a candidate star bearing lies inside a typed day arc
- **THEN** core normalizes finite candidate azimuths, returns false for non-finite bearings, and pins none/full/partial, zero-sweep, and `-360` sweep endpoint behavior instead of QML reimplementing modular angle arithmetic

#### Scenario: Marker updates stay independent of the day
- **WHEN** the selected time changes within the same day or the real-clock declination refreshes while scrubbed
- **THEN** core normalized sun/declination marker bearings update without recomputing the day snapshot, and QML repaints the affected Canvas layer(s)

### Requirement: Platform-neutral formatting rules
The core SHALL own locale-independent display rules: degree rounding and sign classification, coordinate precision, local time-of-day parts, UTC-offset text, declination near-zero/direction classification, and needle heading normalization. Locale-dependent digits, decimal separators, minus signs, 12h/24h clock rendering, and short-date formatting SHALL remain in the platform adapter, which MUST NOT re-round core values.

#### Scenario: UTC offset and time parts
- **WHEN** formatting zero, positive, negative, half-hour, and historical-second UTC offsets or present/absent event local datetimes
- **THEN** core returns stable offset text and typed time-of-day parts without applying a device locale, distinguishing absent time from valid midnight minute zero

#### Scenario: Declination and needle rules
- **WHEN** declination is near zero (including `-0.05°` tie/negative-zero cases), east, west, or unavailable, or a needle rotation is rounded
- **THEN** core classifies near-zero/direction and normalized rounded heading matching current baseline output so QML only composes localized symbols and text

#### Scenario: Locale behavior preserved
- **WHEN** Sailfish renders values in `en_US` or `de_DE`
- **THEN** the platform adapter formats already-rounded core values with `QLocale` digits/separators/signs and 12h/24h short times/dates, with short dates, slider endpoints, schedule/DST times, both saved-location pages, and cover output matching baseline behavior

### Requirement: Platform-neutral relative status and schedule order
The core SHALL select the relative solar status from the selected UTC instant and typed event/window instants, and SHALL order schedule events by resolved UTC instant with untimed events last in canonical order. Behavior SHALL remain identical to the relative-event-status contract, including half-open windows, exact boundaries, polar precedence, DST instants, and sub-minute rounding.

#### Scenario: Core selection matches existing behavior
- **WHEN** the selected instant is inside a window, before the next boundary, exactly at a boundary, after the last boundary, in polar day/night, or at a DST overlap/gap instant
- **THEN** the core result matches the existing current/upcoming/past/unavailable selection, duration split, and boundary flags

#### Scenario: Chronological schedule order
- **WHEN** schedule rows have resolved UTC instants, unavailable rows, or non-standard time-zone pairings
- **THEN** core returns chronological order with untimed rows after timed rows in canonical sunrise/solar-noon/sunset order

#### Scenario: QML keeps localization only
- **WHEN** QML renders relative status or schedule rows
- **THEN** it consumes typed results and composes translated/pluralized text without performing duration decomposition or boundary selection

### Requirement: Canonical core enum tokens
Core-owned typed enums SHALL expose one canonical Rust mapping to stable, locale-independent token strings. FFI/C++/QML mappings SHALL derive from or be checked against those canonical tokens so a hand-written duplicate table cannot silently drift.

#### Scenario: Token drift fails offline check
- **WHEN** a core enum token or C++/QML constant differs from the Rust canonical value
- **THEN** an offline host check fails and names the mismatched identifier

#### Scenario: Localized labels stay separate
- **WHEN** a token is displayed to the user in English or German
- **THEN** QML resolves its localized label from translations while the token value stays unchanged

### Requirement: Minimal-logic QML boundary
QML SHALL stay limited to Canvas drawing, polar-to-pixel math, radii, padding, colors, layout, gestures, localized text assembly, and UI input handling such as slider rounding. Offline checks SHALL catch named domain-logic regressions—azimuth normalization, signed arc/wedge sweeps, polar reason branching, duration decomposition, moved display rounding, and inline identifier literals—while explicit positive fixtures keep allowed drawing/layout/plural helpers accepted.

#### Scenario: Named regression fails check
- **WHEN** QML reintroduces a named banned helper such as angle normalization, a sweep calculation, inline identifier literal, or moved display rounding helper
- **THEN** the offline UI check fails before packaging and identifies the regression

#### Scenario: Allowed drawing and text helpers pass
- **WHEN** QML converts an azimuth or precomputed geometry angle to Canvas coordinates, rounds a slider input value or Canvas font size, or assembles pluralized localized status text
- **THEN** the offline check accepts it because no domain rule is reimplemented
