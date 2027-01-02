# Design

## Context

See `proposal.md` for motivation and the two new capability specs for required behavior.
The existing `CompassDial.qml` is a static north-up Canvas showing True North cardinals,
ticks, colored light-window wedges, a radial sun indicator, and an upright center
readout. All solar azimuths come from `core/` as True North bearings; `solar-core` is
platform-neutral and currently depends only on `chrono`, `chrono-tz`, `serde`, and
`serde_json`. The Sailfish SDK target ships `QtSensors 5.2` (`Compass`,
`Accelerometer`, `CalibrationLevel`), Harbour allows `QtSensors 5.0–5.2`, and the
Sailfish `Location` Sailjail permission already grants sensor access. The targeted
Sailfish 5.1 device has not yet been verified to expose a usable compass.

## Goals / Non-Goals

**Goals:**

- Keep the solar dial a fixed True North planning view while adding a live magnetic
  needle and a declination-positioned fixed `MN` tick.
- Make sensor trust visible and fail closed: never present an unavailable, poorly
  calibrated, tilted, or stale heading as a live needle.
- Keep the sensor heading smooth around 0°/360° and cheap to render (QML transform, not
  Canvas repaint per sample).
- Keep all declination math offline and inside platform-neutral `core/` with
  deterministic reference tests.
- Preserve `Permissions=Location` only, offline behavior, and host-testable state.

**Non-Goals:**

- Background, cover, widget, or Quick-launch compass.
- Manual calibration UI or magnetometer interference diagnostics.
- Camera/AR overlay, map integration, or numeric heading readout.
- Declination model updates after the embedded WMM2025 validity window.
- Changing existing solar calculations, wedges, live/scrub semantics, or the cover.

## Decisions

### 1. Static True North dial + moving magnetic needle

Keep the existing Canvas drawing north-up and static. Layer order inside
`CompassDial.qml`:

1. static dial art (ticks, degree labels, cardinals, wedges, fixed `MN` tick)
2. rotating needle layer
3. sun glyph (yellow, contrast outline, dashed/hollow below horizon)
4. static labels and upright center readout

The needle is drawn once pointing up in its own small `Item`/`Canvas` and rotated with
the QML `rotation` property around the dial center, extending from outside the readout
radius to the outer ring. This avoids repainting the static Canvas for every sensor
sample. The fixed `MN` tick is drawn on the static Canvas at the declination azimuth from
True North; the moving needle represents the magnetic north direction relative to the
phone top. Overlapping them makes the dial top True North.

The needle layer is hidden (`visible: false`) unless all trust states are good. Its
mapping from QtSensors azimuth to screen rotation is isolated in one helper/property so
the sign convention can be verified/corrected on the real device without touching other
logic.

*Alternative considered:* rotating the whole dial with True heading (rejected because the
user chose the static-map/baseplate mental model and it complicates readability).

### 2. Offline WMM2025 declination in `core/`

Add a platform-neutral declination module in `core/` embedding the WMM2025 spherical
harmonic coefficients (degree/order 12) with provenance/source notes. Public API takes
latitude, longitude, and an instant (consistent with existing epoch-ms boundaries) and
returns east-positive declination in degrees (`+` = magnetic north east of True North).
It converts the instant to decimal year UTC, performs geodetic→geocentric conversion and
spherical harmonic evaluation, and validates finite/in-range coordinates. Declination
has no dependency on time zone; only the current real instant is used (not the scrubbed
planning date/time).

The Sailfish FFI bridge exposes the calculation to the controller. The controller
recomputes it for the active location when the location changes and when the real date
changes/resumes, exposes a numeric property, and QML formats the localized compact
readout (`MN +4.3° E` / `MN −2.1° W` style; German uses `O`/`W`).

Tests use fixed published WMM2025 reference locations/instants (within 0.5°) plus
invalids and boundary/longitude wrap checks. No new Rust dependencies are added. WMM2025
is a US government public-domain model; include its source/validity note in core docs and
notices if required.

*Alternative considered:* a dipole approximation or skipping declination and aligning to
magnetic north directly (rejected: several degrees or 10°+ error would break True North
alignment with the sun/wedges).

### 3. Sensor integration and testable trust state

Acquire `Compass` and `Accelerometer` via QtSensors QML on `CompassPage.qml`, active only
when the page is visible and the application is active. QML forwards sensor readings and
availability/error information into the controller. Put the pure trust/filter logic in a
new Qt-free helper in `src/solarstate.*`, unit-tested by the existing host smoke tests:

- **Sensor availability:** require fresh finite readings; a no-reading timeout marks the
  sensor unavailable. Missing sensor never produces a fabricated heading.
- **Calibration trust:** map QtSensors calibration level to trusted/untrusted with a
  documented threshold (initial default: level ≥ 2 trusted); status reasons are
  structured enums, not display text.
- **Heading smoothing:** shortest-angle low-pass filtering around 0°/360°, resetting on
  stop/resume so returning to the app never shows a frozen stale heading.
- **Tilt:** compute tilt from horizontal using accelerometer magnitude/normalized gravity
  (`acos(|z|/norm)` in degrees, face-up or face-down); hide the needle above an upper
  threshold (initial default 30°) and re-enable only below a lower threshold (initial
  default 25°) to provide hysteresis.
- **Lifecycle:** page hidden, app inactive, startup unresolved, navigation away, and
  cover activation all stop subscriptions and clear stale heading state; no timer or
  KeepAlive job exists.

Thresholds are constants in one place with host tests for boundary/hysteresis behavior
and are tunable after device verification.

*Alternative considered:* reading sensors directly in C++ (`QCompass`/`QAccelerometer`);
rejected for now because QML QtSensors avoids adding a C++ QtSensors build dependency and
keeps sensor lifecycle tied to page visibility. The controller still owns the testable
state logic.

### 4. Trust indicators and declination layout

Place a compact centered status row directly under the dial, above the time/live row:

```text
● Sensor   ● Calibration   MN +4.3° E
```

Use shape/state glyphs plus accessible descriptions (for example `No compass sensor`,
`Calibrate compass`) so state is not color-only. When the sensor is absent, calibration
is shown as not applicable/inactive; when calibration is bad, calibration is red and the
needle is hidden. The declination readout stays compact and localized; on narrow widths
it may wrap/elide without colliding with the dial or time controls.

When tilt is excessive and the sensor/calibration are otherwise fine, show the transient
localized `Hold phone flat` warning near the dial and hide the needle; hide the warning
when tilt returns below the lower threshold.

### 5. Dial visual refresh

- **Degree labels:** every 30° on the outer ring. Numeric labels at 30, 60, 120, 150,
  210, 240, 300, 330; N/E/S/W replace numbers at cardinals. Numeric labels use a smaller,
  secondary style; keep responsive font/radius scaling and repaint on resize/theme.
- **Sun glyph:** small circle + short rays, yellow fill with a dark/contrast outline
  drawn in Canvas so it works in dark and light ambience and over golden/blue wedges;
  below horizon uses outline/dashed treatment. Keep existing wedge geometry/colors.
- **Needle:** non-yellow distinct shape with a contrast halo/outline, visually distinct
  from the sun glyph even when bearings nearly coincide; the sun glyph is drawn above it.
- **MN tick collision:** declination can be only a few degrees from N; place a small `MN`
  tag inward of the label ring or otherwise offset so it does not collide with `N` or
  adjacent 30° labels.

Static geometry/labels and center readout stay upright; only the needle layer rotates.

### 6. Packaging, localization, and docs

Add `Requires: qt5-qtdeclarative-import-sensors` to the RPM spec (QML import dependency
only; no new C++ link library required). Keep `Permissions=Location` and no Internet
permission. Add all new QML imports/files to `DISTFILES`. Add real German translations
(formal *Sie*) for status/warning/accessible text and localized declination directions;
refresh both catalogs and verify a clean build leaves them unchanged. Update README,
About offline/True North notes as needed to mention the magnetic compass, declination
scope, and WMM validity; keep existing True North footer semantics.

## Risks / Trade-offs

- **Target device has no magnetometer or poor headings** → trust-gated fallback hides the
  needle and reports the sensor state; verify first on device before finalizing UI.
- **QtSensors azimuth sign/orientation differs on Sailfish** → isolate mapping in one
  helper and verify needle direction on device against a known heading; fix sign/offset
  there.
- **Calibration thresholds vary by device** → structured trust states and tunable
  thresholds; never show a heading when untrusted; manual calibration remains out of
  scope.
- **Tilt compensation behavior is unknown** → compute tilt from accelerometer and show
  `Hold phone flat` with hysteresis; tune thresholds on device.
- **WMM2025 expires after 2030** → coefficients embedded with validity note; schedule a
  future coefficient refresh; app remains usable with static dial if untrusted, and no
  network update is attempted.
- **Yellow sun glyph contrast on light ambience/golden wedges** → fixed outline and
  visual checks in both ambiences; distinguish by shape as well as color.
- **Dense 30° labels near MN tick** → numeric labels subordinate, MN tag offset inward,
  verify across dial sizes and German strings.
- **Sensor battery/CPU cost** → sensors run only foreground on main page; needle rotation
  uses a QML transform rather than Canvas repaint; stale/no-data paths stop cleanly.

## Migration Plan

No persisted settings or data migration. Existing locations and solar calculations remain
unchanged; `settings.ini` keys are untouched. Add the new runtime dependency and QML
imports, build/deploy, and verify on device; if needed rollback by removing the sensor
imports/needle, core declination API, and RPM Requires. Release/About wording and
catalogs are updated together with the package version/changelog during normal release
upkeep.

## Open Questions

None blocking. Sensor/calibration/tilt thresholds and exact QtSensors azimuth sign are
verification details covered by implementation tasks and do not alter the specs or
approach.
