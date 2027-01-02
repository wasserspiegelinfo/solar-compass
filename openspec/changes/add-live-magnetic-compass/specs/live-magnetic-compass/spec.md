# Spec Delta

## Purpose

Provide a live, sensor-driven magnetic compass on the Sailfish main dial that helps users
orient the True North solar dial in any weather while making sensor accuracy and trust
status explicit.

## ADDED Requirements

### Requirement: Live magnetic needle and True North alignment
The main screen SHALL keep the solar dial fixed north-up with True North azimuths and
static wedges, add a fixed `MN` tick at the active location's declination offset, and
render a moving magnetic needle around the upright center readout. Aligning the moving
needle with the fixed `MN` tick SHALL make the top of the dial True North. The needle
SHALL remain live while the main page is visible and the app is active, including while
time or date is scrubbed.

#### Scenario: Needle tracks device while scrubbed
- **WHEN** the main page is visible and active with a healthy compass while the user has scrubbed time or date
- **THEN** the needle continues updating from device heading, while the sun glyph and schedule reflect the scrubbed time

#### Scenario: Align needle with MN tick
- **WHEN** the moving needle overlaps the fixed `MN` tick
- **THEN** the top of the static dial represents True North and its sun marker and light-window wedges match the real-world direction

#### Scenario: Compass pauses outside the main page
- **WHEN** the app is backgrounded or the user navigates to another page
- **THEN** compass sensor updates stop and the needle is not shown; returning to the active main page resumes live heading updates

### Requirement: Offline declination and MN readout
The app SHALL compute magnetic declination offline for the active location and the
current real date, position the fixed `MN` tick from it, and show a compact declination
readout under the dial (for example `MN +4.3° E`). Declination SHALL NOT use the
scrubbed planning date, and updates SHALL occur when the active location or current date
changes.

#### Scenario: Declination follows active location and real date
- **WHEN** the active location changes or the real local date advances across midnight
- **THEN** the `MN` tick and declination readout update for the new location and current date

#### Scenario: Scrubbing does not move magnetic north
- **WHEN** the user scrubs the time or selects another planning date
- **THEN** the `MN` tick and declination readout remain based on the active location and current real date

#### Scenario: Reference accuracy
- **WHEN** host tests evaluate fixed location and current-date fixtures against published WMM2025 reference declinations
- **THEN** computed declination matches within 0.5 degrees

#### Scenario: Localized declination direction
- **WHEN** the declination readout is displayed with east or west declination
- **THEN** its direction label is localized (for example `E`/`W` in English, `O`/`W` in German)

### Requirement: Sensor and calibration trust indicators
A compact status row directly under the dial SHALL show separate `Sensor` and
`Calibration` indicators with green/red states plus text or accessible descriptions so
status is not conveyed by color alone. The moving needle MUST be shown only when the
sensor is available and calibration is adequate; otherwise it MUST be hidden while the
static solar dial remains usable.

#### Scenario: Sensor unavailable
- **WHEN** no compass sensor exists or no readings are available
- **THEN** the `Sensor` indicator is red with accessible no-sensor wording, calibration is not presented as good, and the needle is hidden

#### Scenario: Calibration inadequate
- **WHEN** a compass sensor is present but calibration is below the trusted threshold
- **THEN** the `Calibration` indicator is red with accessible calibrate wording and the needle is hidden

#### Scenario: Trusted compass
- **WHEN** the sensor is available and calibration is trusted and tilt is acceptable
- **THEN** both indicators are green and the needle is visible and updating

### Requirement: Tilt warning with hysteresis
The app SHALL use device tilt relative to horizontal to decide whether the compass
reading is usable. Above the high tilt threshold the needle MUST be hidden and a
localized `Hold phone flat` warning SHALL appear near the dial; the needle SHALL return
only after tilt drops below a lower hysteresis threshold and the other trust states are
good.

#### Scenario: Phone tilted too far
- **WHEN** tilt exceeds the high threshold while the needle is visible
- **THEN** the needle is hidden and the `Hold phone flat` warning appears

#### Scenario: Tilt hysteresis avoids flicker
- **WHEN** tilt moves between the lower and upper thresholds
- **THEN** the current warning/needle visibility state does not change; clearing and showing the needle require tilt below the lower threshold

### Requirement: Sensor lifecycle and safe fallback
Compass and tilt sensor subscriptions SHALL run only while the main page is visible and
the app is active, MUST not start background timers or KeepAlive jobs, and SHALL stop
cleanly on backgrounding, navigation away, or startup being unresolved. Any unavailable,
stale, or untrusted state SHALL degrade to the static north-up dial without showing a
stale needle as live.

#### Scenario: Backgrounding while live
- **WHEN** the user backgrounds the app with the main page open
- **THEN** sensor subscriptions pause, no background timer starts, and the needle is not presented as live

#### Scenario: Startup unresolved or cover active
- **WHEN** no active location is resolved or the cover becomes active
- **THEN** compass subscriptions are not started and no compass needle or declination values are shown

#### Scenario: Stale or invalid reading
- **WHEN** compass readings stop updating or become invalid while the main page is visible
- **THEN** the needle is hidden and the trust status reports the unavailable sensor state rather than freezing the last heading

### Requirement: Compass localization, packaging, and offline permissions
All new compass strings, including status text, warnings, declination direction labels,
and accessibility descriptions, SHALL have real German translations with zero
`unfinished` entries in the German catalog using formal *Sie*. The app MUST keep
`Permissions=Location` only, add no network access, ship the QtSensors QML import runtime
dependency, and perform compass and declination work fully offline.

#### Scenario: German compass states
- **WHEN** the app runs with German locale and shows compass status, tilt warning, and declination readout
- **THEN** all strings are translated German with no unfinished placeholders

#### Scenario: Packaged permissions and dependency
- **WHEN** the built RPM and packaged desktop file are inspected
- **THEN** the desktop keeps `Permissions=Location` only and the package depends on the QtSensors QML import runtime
