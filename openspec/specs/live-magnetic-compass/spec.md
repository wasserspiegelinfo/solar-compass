# live-magnetic-compass Specification

## Purpose
Provide a live, sensor-driven magnetic compass on the Sailfish main dial that helps users
orient the True North solar dial in any weather while making sensor accuracy and trust
status explicit.

## Requirements

### Requirement: Live magnetic needle and True North alignment
The main screen SHALL keep the solar dial fixed north-up with True North azimuths and
static wedges, add a fixed `MN` tick at the active location's declination offset, and
render a moving magnetic needle around the upright center readout. Aligning the moving
needle with the fixed `MN` tick SHALL make the top of the dial True North when the active
location represents the phone's physical location.

#### Scenario: Needle tracks device while scrubbed
- **WHEN** the main page is visible and active with a healthy compass while the user has scrubbed time or date
- **THEN** the needle continues updating from device heading, while the sun glyph and schedule reflect the scrubbed time

#### Scenario: Align needle with MN tick
- **WHEN** the active location is the phone's physical location, the moving needle overlaps the fixed `MN` tick
- **THEN** the top of the static dial represents True North and its sun marker and light-window wedges match the real-world direction

#### Scenario: Compass pauses outside the main page
- **WHEN** the app is backgrounded or the user navigates to another page
- **THEN** compass sensor updates stop and the needle is not shown; returning to the active main page resumes live heading updates

### Requirement: Remote-location alignment limitation
The True North alignment guarantee between the moving needle and fixed `MN` tick SHALL
apply only when the active location is the phone's physical location. The moving needle
SHALL remain phone-relative magnetic north and MUST NOT be rotated by the active
location's model declination; only the fixed `MN` tick and declination readout use that
model. For a remote or saved planning location, About and accessibility wording SHALL
state that no physical True North alignment guarantee applies.

#### Scenario: Remote planning disclosure
- **WHEN** the user reads the About page or the declination readout accessibility description
- **THEN** the app states that physical True North alignment requires the active location to be the phone's actual location

#### Scenario: Remote location not guaranteed
- **WHEN** the active location is a remote saved destination and the phone is physically elsewhere
- **THEN** the moving needle still reflects the phone's local magnetic field, while only the fixed `MN` tick and declination readout use the remote location's model, and no physical True North alignment is claimed

### Requirement: Offline declination and MN readout
The app SHALL compute magnetic declination offline for the active location and current
real instant, position the fixed `MN` tick from it, and show a compact localized
declination readout under the dial (for example `MN +4.3° E` or `MN 0.0°`). Declination
SHALL NOT use the scrubbed planning date/time; it SHALL refresh on active-location change,
resume/page activation, foreground date rollover/clock correction, and Reset to Now, even
while scrubbed.

#### Scenario: Declination follows active location and real time
- **WHEN** the active location changes, the app resumes or the main page activates, the foreground real date/clock changes, or Reset to Now runs
- **THEN** the `MN` tick and declination readout update for the active location and current real instant

#### Scenario: Scrubbing does not move magnetic north
- **WHEN** the user scrubs the time or selects another planning date within the model validity window
- **THEN** the `MN` tick and declination readout remain based on the active location and current real instant

#### Scenario: Localized declination direction
- **WHEN** the declination readout is displayed with east, west, or rounded-zero declination
- **THEN** east/west is localized (for example `E`/`W` in English, `O`/`W` in German), and a value rounding to zero shows `0.0°` with no direction letter or negative-zero sign

### Requirement: WMM2025 accuracy, validity, and edge guards
Declination MUST use `h = 0 m` above the WGS84 ellipsoid, be east-positive, match pinned
published WMM2025 reference values within 0.05 degrees, and use the UTC validity interval
`[2025-01-01, 2030-01-01)`. It MUST guard ±90 degrees latitude, non-finite input, NOAA
blackout `H < 2,000 nT` (unavailable) and caution zone `2,000 <= H < 6,000 nT`
(declination computed with caution, needle untrusted).

#### Scenario: Reference accuracy
- **WHEN** host tests evaluate the pinned WMM2025 reference rows at 2025.0 and 2027.5 with `h = 0 km`
- **THEN** computed declination matches within 0.05 degrees

#### Scenario: Exact validity window endpoints
- **WHEN** the current real instant is before `2025-01-01T00:00:00Z` or at/after `2030-01-01T00:00:00Z`
- **THEN** declination is unavailable, the `MN` tick and numeric readout are hidden, the needle is hidden, and a localized declination-unavailable state is shown

#### Scenario: Scrubbed mode crosses expiry or clock correction
- **WHEN** the main page is foregrounded in scrubbed mode (no live timer) and the real instant crosses the validity boundary or the device clock is corrected outside the window
- **THEN** the foreground checks invalidate declination, hide the magnetic target/needle, and show the unavailable state without requiring live mode

#### Scenario: NOAA blackout zone
- **WHEN** the model's horizontal field is below 2,000 nT
- **THEN** declination is unavailable, the `MN` tick/readout/needle are hidden, and the localized declination-unavailable state is shown

#### Scenario: NOAA caution zone
- **WHEN** the model's horizontal field is between 2,000 nT and 6,000 nT
- **THEN** declination is computed and shown with a localized weak-field caution state, the needle is hidden, and physical alignment is not claimed

#### Scenario: Pole and invalid input
- **WHEN** coordinates are invalid, at ±90 degrees latitude, or a sample is non-finite
- **THEN** the core returns a typed error/unavailable result without NaN, panic, or a fabricated `0.0°` declination and the UI fails closed

### Requirement: Sensor and calibration trust indicators
The app SHALL show a compact status row under the dial with separate `Sensor` and
`Calibration` indicators using distinct non-color glyphs, labels, and accessible reasons.
Initial sampling SHALL show a neutral warm-up state until the first valid sample from each
required stream or timeout. The needle MUST be visible only when fresh compass and
accelerometer samples exist in the current activation and all trust checks pass.

#### Scenario: Warm-up state
- **WHEN** the main page activates and sampling has started but the first valid sample from each stream or timeout has not completed
- **THEN** indicators show a neutral pending state and the needle is hidden without a red unavailable flash

#### Scenario: Sensor unavailable
- **WHEN** no compass sensor exists or the compass stream times out with no valid reading
- **THEN** the `Sensor` indicator is red with accessible no-sensor wording, calibration is shown as not applicable/inactive, and the needle is hidden

#### Scenario: Calibration inadequate
- **WHEN** a compass sensor is present but calibration is below the trusted threshold
- **THEN** the `Calibration` indicator is red with accessible calibrate wording and the needle is hidden

#### Scenario: Trusted compass
- **WHEN** fresh samples exist, the sensor is available, calibration is trusted, tilt is acceptable, declination is available, and no caution zone applies
- **THEN** both indicators are green and the needle is visible and updating

### Requirement: Bounded sample freshness
Every compass and accelerometer freshness decision SHALL use a bounded maximum sample age
of 2,000 ms measured on a monotonic clock. A stream with no valid sample for 2,000 ms or
more SHALL be stale/unavailable, and the initial warm-up timeout SHALL expire at 2,000 ms
as well.

#### Scenario: Freshness boundary
- **WHEN** a stream's latest valid sample is 1,999 ms old, then reaches 2,000 ms old
- **THEN** the stream is fresh at 1,999 ms and stale/unavailable at 2,000 ms, hiding the needle if required by the unified gate

#### Scenario: Warm-up timeout
- **WHEN** no valid sample arrives from a required stream within 2,000 ms of activation
- **THEN** the warm-up pending state transitions to the applicable unavailable/stale state and the needle stays hidden

### Requirement: Signed tilt trust and independent freshness
The app SHALL derive tilt from accelerometer gravity using a signed face-up orientation,
rejecting non-finite or near-zero-magnitude samples and treating face-down, inverted, or
excessive tilt as untrusted. Accelerometer freshness SHALL be checked independently from
the compass stream; a stale or missing accelerometer SHALL produce tilt-unavailable and
recover only after a fresh sample.

#### Scenario: Face-down or inverted orientation
- **WHEN** the phone is face-down or inverted beyond 90 degrees from face-up flat
- **THEN** the reading is treated as untrusted and the needle is hidden rather than treating absolute vertical acceleration as flat

#### Scenario: Missing or unusable accelerometer
- **WHEN** no accelerometer exists, its reading is non-finite, or gravity magnitude is near zero
- **THEN** the needle is hidden and a localized tilt-unavailable warning is shown

#### Scenario: Tilt-only stream dropout and recovery
- **WHEN** compass headings keep arriving but accelerometer updates stop in the current activation, then resume later
- **THEN** the needle hides with tilt-unavailable until a fresh accelerometer sample arrives and the remaining trust checks pass

### Requirement: Tilt warning with hysteresis
When the compass sensor and calibration are healthy and no higher-priority warning is
active, tilt above the high threshold MUST hide the needle and show a localized
`Hold phone flat` warning near the dial without shifting layout; the needle SHALL return
only after tilt drops below a lower hysteresis threshold.

#### Scenario: Phone tilted too far
- **WHEN** the compass sensor is healthy and tilt exceeds the high threshold while the needle is visible
- **THEN** the needle is hidden and the `Hold phone flat` warning appears

#### Scenario: Tilt hysteresis avoids flicker
- **WHEN** the compass sensor is healthy and tilt moves between the lower and upper thresholds
- **THEN** the current warning/needle visibility state does not change; clearing and showing the needle require tilt below the lower threshold

### Requirement: Unified needle trust gate
One unified needle gate SHALL require fresh compass and accelerometer samples, sensor
availability, trusted calibration, accepted tilt, available declination, and no weak-field
caution. All unavailable, stale, or untrusted states SHALL degrade to the static north-up
dial without showing a stale needle.

#### Scenario: Stale or invalid reading
- **WHEN** compass or accelerometer readings stop updating or become invalid while the main page is active
- **THEN** the needle is hidden and the trust status reports the applicable unavailable state rather than freezing the last heading

#### Scenario: Incomplete trust gate
- **WHEN** any trust condition or freshness requirement is false
- **THEN** the needle is hidden even if the remaining conditions are good

### Requirement: Trust precedence and single warning
Only one primary warning/state SHALL be shown using priority: sensor/calibration status >
declination unavailable > weak-field caution > tilt warning. Tilt and
declination/caution warnings MUST NOT coexist. When declination is unavailable, `MN` tick,
numeric readout, and needle MUST be hidden while sensor/calibration indicators stay
accurate.

#### Scenario: Bad sensor takes precedence over tilt
- **WHEN** the compass sensor is missing and tilt is also excessive
- **THEN** the sensor status reason is shown, tilt warning is suppressed, and the needle is hidden

#### Scenario: Declination unavailable hides magnetic target
- **WHEN** declination cannot be computed or the model window is unsupported
- **THEN** the `MN` tick and numeric readout are hidden, the declination-unavailable state is shown, the needle is hidden, and sensor/calibration indicators remain accurate

#### Scenario: Higher-priority warning suppresses tilt
- **WHEN** declination is unavailable or weak-field caution applies while tilt is also excessive
- **THEN** the declination/caution state is shown, the tilt warning is suppressed, the needle is hidden, and the messages do not overlap

### Requirement: Sensor lifecycle and single foreground watchdog
Compass and tilt subscriptions SHALL run only while the main page is Silica-active and
the app is active, MUST not start background timers or KeepAlive jobs, and SHALL stop
cleanly on backgrounding, page navigation, dialog/page deactivation, startup unresolved,
or cover activation. One foreground watchdog owned by the controller/state SHALL check
freshness for both streams and validity/clock changes even while scrubbed, and stop
immediately on deactivate.

#### Scenario: Backgrounding while live
- **WHEN** the user backgrounds the app with the main page active
- **THEN** sensor subscriptions and the foreground watchdog stop, no background timer starts, and the needle is not presented as live

#### Scenario: Page not active
- **WHEN** another page or dialog is active above the main page
- **THEN** compass and tilt subscriptions and the watchdog stop and the needle is not presented as live

#### Scenario: Startup unresolved or cover active
- **WHEN** no active location is resolved or the cover becomes active
- **THEN** compass subscriptions are not started and no compass needle or declination values are shown

### Requirement: Screen orientation compensation
The compass needle SHALL remain relative to the dial's top in all supported screen
orientations by explicitly converting native compass azimuth to the current page
orientation, independent of backend orientation-mode support. Heading smoothing SHALL
reset or rebase across rotation transitions.

#### Scenario: Portrait to landscape transition
- **WHEN** the device rotates between portrait and either supported landscape direction while the main page is active and trusted
- **THEN** the needle continues to point to magnetic north relative to the dial top without a stale-heading jump, using explicit page-orientation conversion

#### Scenario: Known bearing in supported orientations
- **WHEN** the phone is aligned to a known bearing in portrait and each supported landscape direction
- **THEN** the needle indicates the expected magnetic-north direction relative to the dial top in every orientation

### Requirement: Compass localization, packaging, and offline permissions
All new compass strings, including status text, tilt/declination/weak-field warnings,
declination directions, remote-location disclaimer, and accessibility descriptions, SHALL
have real German translations with zero `unfinished` entries using formal *Sie*. The app
MUST keep `Permissions=Location` only, add no network access, ship the QtSensors QML import
runtime dependency, and perform compass/declination work fully offline.

#### Scenario: German compass states
- **WHEN** the app runs with German locale and shows compass status, caution/tilt/declination warnings, disclaimer, and declination readout
- **THEN** all strings are translated German with no unfinished placeholders

#### Scenario: Packaged permissions and dependency
- **WHEN** the built RPM and packaged desktop file are inspected
- **THEN** the desktop keeps `Permissions=Location` only and the package depends on the QtSensors QML import runtime
