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
The app SHALL compute magnetic declination offline for the active location and current
real instant, position the fixed `MN` tick from it, and show a compact localized
declination readout under the dial (for example `MN +4.3° E` or `MN 0.0°`). Declination
SHALL NOT use the scrubbed planning date/time and SHALL refresh on active-location
change, app resume or page activation, live minute/date rollover, and Reset to Now.

#### Scenario: Declination follows active location and real time
- **WHEN** the active location changes, the app resumes or the main page activates, the live date advances, or Reset to Now runs
- **THEN** the `MN` tick and declination readout update for the active location and current real instant

#### Scenario: Scrubbing does not move magnetic north
- **WHEN** the user scrubs the time or selects another planning date
- **THEN** the `MN` tick and declination readout remain based on the active location and current real instant

#### Scenario: Localized declination direction
- **WHEN** the declination readout is displayed with east, west, or rounded-zero declination
- **THEN** east/west is localized (for example `E`/`W` in English, `O`/`W` in German), and a value rounding to zero shows `0.0°` with no direction letter or negative-zero sign

### Requirement: WMM2025 accuracy, validity, and edge guards
Declination MUST assume sea level (`0 m`), be east-positive, match published WMM2025
reference values within 0.05 degrees, and guard ±90 degrees latitude, magnetic-pole low
horizontal field, non-finite samples, and instants outside the 2025.0–2030.0 model
window. Invalid inputs MUST return typed core errors; unsupported instants MUST be
reported as unavailable rather than a fabricated value.

#### Scenario: Reference accuracy
- **WHEN** host tests evaluate fixed location and instant fixtures across 2025–2029 against published WMM2025 reference declinations
- **THEN** computed declination matches within 0.05 degrees

#### Scenario: Outside model window
- **WHEN** the current real instant is outside the WMM2025 validity window
- **THEN** declination is reported unavailable, the `MN` tick and numeric readout are hidden, the needle is hidden, and a localized declination-unavailable state is shown

#### Scenario: Pole, blackout, and invalid input
- **WHEN** coordinates are invalid, at ±90 degrees latitude, or near a magnetic pole blackout with near-zero horizontal field, or a sample is non-finite
- **THEN** the core returns a typed error/unavailable result without NaN, panic, or a fabricated `0.0°` declination and the UI fails closed

### Requirement: Sensor and calibration trust indicators
The app SHALL show a compact status row directly under the dial with separate `Sensor`
and `Calibration` indicators using distinct non-color state glyphs, labels, and
accessible descriptions; status MUST NOT rely on color alone. Initial sampling SHALL
show a neutral warm-up state until the first valid sample or timeout, without a false
red flash. The moving needle MUST be visible only when sensor availability, calibration
trust, tilt acceptance, and declination availability are all true.

#### Scenario: Warm-up state
- **WHEN** the main page activates and sensor sampling has started but no first valid sample or timeout has completed
- **THEN** indicators show a neutral pending state and the needle is hidden without a red unavailable flash

#### Scenario: Sensor unavailable
- **WHEN** no compass sensor exists or sampling times out with no valid reading
- **THEN** the `Sensor` indicator is red with accessible no-sensor wording, calibration is shown as not applicable/inactive, and the needle is hidden

#### Scenario: Calibration inadequate
- **WHEN** a compass sensor is present but calibration is below the trusted threshold
- **THEN** the `Calibration` indicator is red with accessible calibrate wording and the needle is hidden

#### Scenario: Trusted compass
- **WHEN** the sensor is available, calibration is trusted, tilt is acceptable, and declination is available
- **THEN** both indicators are green and the needle is visible and updating

### Requirement: Signed tilt trust calculation
The app SHALL derive tilt from accelerometer gravity using a signed face-up orientation,
rejecting non-finite or near-zero-magnitude samples and treating face-down, inverted, or
excessive tilt as untrusted. Missing or unusable accelerometer data SHALL produce a
tilt-unavailable trust state.

#### Scenario: Face-down or inverted orientation
- **WHEN** the phone is face-down or inverted beyond 90 degrees from face-up flat
- **THEN** the reading is treated as untrusted and the needle is hidden rather than treating absolute vertical acceleration as flat

#### Scenario: Missing or unusable accelerometer
- **WHEN** no accelerometer exists, its reading is non-finite, or gravity magnitude is near zero
- **THEN** the needle is hidden and a localized tilt-unavailable warning is shown

### Requirement: Tilt warning with hysteresis
Above the high tilt threshold the needle MUST be hidden and a localized `Hold phone flat`
warning SHALL appear near the dial without shifting layout; the needle SHALL return only
after tilt drops below a lower hysteresis threshold with other trust states good.

#### Scenario: Phone tilted too far
- **WHEN** tilt exceeds the high threshold while the needle is visible
- **THEN** the needle is hidden and the `Hold phone flat` warning appears

#### Scenario: Tilt hysteresis avoids flicker
- **WHEN** tilt moves between the lower and upper thresholds
- **THEN** the current warning/needle visibility state does not change; clearing and showing the needle require tilt below the lower threshold

### Requirement: Unified needle trust gate
One unified needle gate SHALL require sensor availability, trusted calibration,
accepted tilt, and available declination. All unavailable or stale states SHALL degrade
to the static north-up dial without showing a stale needle.

#### Scenario: Stale or invalid reading
- **WHEN** compass readings stop updating or become invalid while the main page is visible
- **THEN** the needle is hidden and the trust status reports the unavailable sensor state rather than freezing the last heading

#### Scenario: Incomplete trust gate
- **WHEN** any of sensor availability, calibration trust, tilt acceptance, or declination availability is false
- **THEN** the needle is hidden even if the remaining conditions are good

### Requirement: Trust precedence and declination-unavailable state
When the sensor or calibration is bad or unavailable, tilt-specific warnings MUST be
suppressed and only the applicable status reason shown. When declination is unavailable,
the `MN` tick and numeric readout MUST be hidden and a localized declination-unavailable
state shown while sensor/calibration indicators remain accurate.

#### Scenario: Bad sensor takes precedence over tilt
- **WHEN** the compass sensor is missing and tilt is also excessive
- **THEN** the sensor status reason is shown, tilt warning is suppressed, and the needle is hidden

#### Scenario: Declination unavailable hides magnetic target
- **WHEN** declination cannot be computed or the model window is unsupported
- **THEN** the `MN` tick and numeric readout are hidden, the declination-unavailable state is shown, the needle is hidden, and sensor/calibration indicators remain accurate

### Requirement: Sensor lifecycle and safe fallback
Compass and tilt sensor subscriptions SHALL run only while the main page is
Silica-active and the app is active, MUST not start background timers or KeepAlive jobs,
and SHALL stop cleanly on backgrounding, page navigation, page/dialog deactivation,
startup unresolved, or cover activation. Any foreground staleness watchdog timer MUST
stop immediately on deactivation; returning SHALL clear stale heading state before
resuming.

#### Scenario: Backgrounding while live
- **WHEN** the user backgrounds the app with the main page active
- **THEN** sensor subscriptions and any watchdog pause, no background timer starts, and the needle is not presented as live

#### Scenario: Page not active
- **WHEN** another page or dialog is active above the main page
- **THEN** compass and tilt subscriptions stop and the needle is not presented as live

#### Scenario: Startup unresolved or cover active
- **WHEN** no active location is resolved or the cover becomes active
- **THEN** compass subscriptions are not started and no compass needle or declination values are shown

### Requirement: Screen orientation compensation
The compass needle SHALL remain relative to the dial's top in all supported screen
orientations, compensating for device rotation in portrait and landscape either through
sensor axes orientation mode or an explicit equivalent orientation policy.

#### Scenario: Landscape rotation
- **WHEN** the device rotates between portrait and landscape while the main page is active and trusted
- **THEN** the needle continues to point to magnetic north relative to the dial's top rather than drifting or rotating with the screen

### Requirement: Compass localization, packaging, and offline permissions
All new compass strings, including status text, tilt/declination-unavailable warnings,
declination direction labels, and accessibility descriptions, SHALL have real German
translations with zero `unfinished` entries in the German catalog using formal *Sie*.
The app MUST keep `Permissions=Location` only, add no network access, ship the QtSensors
QML import runtime dependency, and perform compass and declination work fully offline.

#### Scenario: German compass states
- **WHEN** the app runs with German locale and shows compass status, tilt/declination warnings, and declination readout
- **THEN** all strings are translated German with no unfinished placeholders

#### Scenario: Packaged permissions and dependency
- **WHEN** the built RPM and packaged desktop file are inspected
- **THEN** the desktop keeps `Permissions=Location` only and the package depends on the QtSensors QML import runtime
