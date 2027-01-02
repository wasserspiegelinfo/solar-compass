# Design

## Context

See `proposal.md` for motivation and the capability specs for required behavior. The
existing `CompassDial.qml` is a static north-up Canvas showing True North cardinals,
ticks, colored light-window wedges, a radial sun indicator, and an upright center
readout. All solar azimuths come from `core/` as True North bearings; `solar-core` is
platform-neutral and currently depends only on `chrono`, `chrono-tz`, `serde`, and
`serde_json`.

The Sailfish SDK target ships `QtSensors 5.2` (`Compass`, `Accelerometer`) and exposes
`CompassReading.calibrationLevel` as a `qreal` from 0.0 to 1.0 (there is no separate
`CalibrationLevel` QML type). Harbour allows `QtSensors 5.0–5.2`, and the Sailfish
`Location` Sailjail permission already grants sensor access. The app currently enables
`defaultAllowedOrientations` (portrait and landscape), so sensor axis orientation must
not be assumed portrait-only. The targeted Sailfish 5.1 device has not yet been verified
to expose usable `Compass`/`Accelerometer` sensors or to work under Sailjail.

## Goals / Non-Goals

**Goals:**

- Keep the solar dial a fixed True North planning view while adding a live magnetic
  needle and a declination-positioned fixed `MN` tick.
- Make sensor trust visible and fail closed: never present an unavailable, poorly
  calibrated, tilted, inverted, stale, or declination-less heading as a live needle.
- Keep the sensor heading smooth around 0°/360°, compensate for screen orientation, and
  keep rendering cheap (QML transform, not full dial Canvas repaint per sample).
- Keep all declination math offline and inside platform-neutral `core/` with tight,
  deterministic WMM2025 reference tests and safe edge handling.
- Preserve `Permissions=Location` only, offline behavior, and host-testable state.

**Non-Goals:**

- Background, cover, widget, or Quick-launch compass.
- Manual calibration UI or magnetometer interference diagnostics.
- Camera/AR overlay, map integration, or numeric heading readout.
- Declination model updates after the embedded WMM2025 validity window.
- Changing existing solar calculations, wedges, live/scrub semantics, or the cover.

## Decisions

### 1. Static True North dial with four distinct QML layers

A single Canvas cannot put the rotating needle between the wedges and the sun
glyph/labels, so split the dial into four explicit layers inside `CompassDial.qml`:

1. **Static background Canvas** — rings, ticks, light-window wedges, and the fixed `MN`
   tick. Repaints only on resize, theme/ambience, windows, or declination changes.
2. **Rotating needle item/Canvas** — drawn pointing up with a contrast halo, inside a
   QML `Item` rotated around the dial center with the `rotation` transform. It has no
   per-sample Canvas repaint.
3. **Sun glyph overlay Canvas/Item** — yellow outlined sun glyph (dashed/hollow below
   horizon) drawn above the needle; repaints only on sun/time/geometry/theme changes,
   not every sensor sample.
4. **Top labels and readout** — static `N/E/S/W` and 30° numeric labels, the `MN` tag,
   and the upright center readout `Column`, always above moving art.

The needle is a segmented North pointer extending from just outside the center readout
radius (do not draw through the readout) to the outer ring with an arrowhead; a short
opposite tail is optional only if it stays clear of the readout and sun glyph. The fixed
`MN` tick is drawn at the declination azimuth from True North. The moving needle
represents magnetic north relative to the phone/dial top; overlapping them makes dial
top True North. The azimuth-to-screen-rotation mapping is isolated in one helper so the
sign/convention can be verified and corrected on device.

Sensor axes must follow screen rotation: configure `axesOrientationMode:
Sensor.AutomaticOrientation` (or an explicit equivalent orientation policy) and verify
portrait and landscape headings on device.

*Alternative considered:* rotating the whole dial with True heading (rejected because the
user chose the static-map/baseplate mental model and it complicates readability).

### 2. Offline WMM2025 declination in `core/`

Add a platform-neutral declination module in `core/` embedding the WMM2025 spherical
harmonic coefficients (degree/order 12) with source/provenance and validity notes. The
calculation assumes sea level (`h = 0 m`), takes latitude, longitude, and an instant
(epoch ms, consistent with existing boundaries), converts to decimal year UTC, does
geodetic→geocentric conversion and spherical harmonic evaluation, and returns
east-positive declination in degrees (`+` = magnetic north east of True North).

Validity and edge policy:

- Model window is 2025.0–2030.0; instants outside it return an explicit unavailable
  result, not extrapolated values.
- Invalid/non-finite/out-of-range coordinates return typed core errors.
- Guard ±90° latitude (`1/cos(lat')` singularity) and magnetic-pole blackout where the
  horizontal field approaches zero; return typed unavailable/error rather than NaN,
  panic, or a fabricated `0.0°`.
- Declination depends only on location and real instant, not time zone or scrubbed
  planning time. The controller recomputes it on active-location change, app resume/page
  activation, live minute/date rollover, and Reset to Now; scrubbed mode needs no
  midnight timer for negligible WMM drift. Put the small refresh-policy helper in a
  testable unit where practical; host `state_smoke` only compiles `solarstate.cpp`, so
  controller-only wiring is verified by bridge/device checks.
- FFI exposes the structured result/error to the controller; QML formats the localized
  readout (`MN +4.3° E`, German `O`/`W`), and values rounding to zero show `MN 0.0°`
  with no direction letter or negative-zero sign.

Reference fixtures use published WMM2025 test values at `h = 0 km` across 2025–2029 and
multiple hemispheres, asserting agreement within 0.05°. Keep WMM2025 attribution in both
`core/THIRD_PARTY_NOTICES.md` and packaged `apps/sailfish/THIRD_PARTY_NOTICES.md`; the
model is a US government public-domain product and needs a source/validity note.

*Alternative considered:* a dipole approximation or skipping declination and aligning to
magnetic north directly (rejected: several degrees or 10°+ error would break True North
alignment with the sun/wedges).

### 3. Sensor integration, orientation, and testable trust state

Acquire `Compass` and `Accelerometer` via QtSensors QML on `CompassPage.qml`. Their
`active` bindings follow Silica `page.status === PageStatus.Active` and the controller's
application-active state (matching the existing startup page lifecycle pattern, not just
`page.visible`). QML handlers guard `if (!reading) return`, use a bounded `dataRate` and
a light throttle so 50–100 Hz `sensorfw` streams do not burn CPU/battery, and forward
readings/availability into controller slots. Put pure trust/filter logic in a new Qt-free
helper in `src/solarstate.*`, tested by host smoke tests:

- **Availability/warm-up:** require fresh finite readings; a no-reading timeout marks the
  sensor unavailable. Before the first valid sample or timeout, report a neutral pending
  state so launch/resume does not flash red. Missing sensor never fabricates a heading.
- **Calibration trust:** `calibrationLevel` is a `qreal` in `[0.0, 1.0]`; reject
  NaN/out-of-range and map to trusted/untrusted using one documented threshold (initial
  default `>= 0.6`, tunable after device logging).
- **Heading smoothing:** shortest-angle low-pass filtering around 0°/360°; reset on
  stop/resume so returning never shows a frozen stale heading.
- **Tilt:** signed face-up gravity orientation:
  `tilt = acos(clamp(z / norm, -1, 1))` (verify on device that face-up flat gives `z > 0`;
  if not, adjust the sign convention). Reject non-finite samples and near-zero magnitude
  (`norm <= epsilon`). Face-down/inverted/>90° tilts remain untrusted. Hide above an
  upper threshold (initial 30°) and re-enable only below a lower threshold (initial 25°)
  for hysteresis. Missing/unusable accelerometer is its own tilt-unavailable trust state.
- **Declination gate:** `hasDeclination` is part of the unified gate and hides the `MN`
  tick, numeric readout, and needle when false, showing a localized
  declination-unavailable state while sensor/calibration indicators stay accurate.
- **Unified gate and precedence:** `sensorAvailable && calibrationTrusted && tiltAccepted
  && hasDeclination`. Sensor/calibration failures suppress tilt-specific warnings; tilt
  warnings appear only when sensor/calibration are good; declination failure hides the
  magnetic target with its own state.
- **Lifecycle:** page inactive, app backgrounded, navigation away, dialog deactivation,
  startup unresolved, and cover activation stop subscriptions and clear stale heading
  state. No background timer or KeepAlive job exists; a staleness watchdog runs only in
  the foreground on the active main page and stops immediately on deactivate. Extend the
  existing opt-in coordinate-free trace with `compass_sensor_start`/`compass_sensor_stop`
  events and no headings/coordinates/declination values.

Thresholds and the calibration cutoff live in one place with host tests for boundary,
warm-up, timeout, face-down/upside-down, missing-accelerometer, and hysteresis behavior;
tune constants after device verification.

*Alternative considered:* reading sensors directly in C++ (`QCompass`/`QAccelerometer`);
rejected for now because QML QtSensors avoids adding a C++ QtSensors build dependency and
keeps sensor lifecycle tied to page status. The controller still owns the testable state
logic.

### 4. Trust indicators, declination, and non-jumping warnings

Place a compact centered status row directly under the dial, above the time/live row:

```text
✓ Sensor   ✓ Calibration   MN +4.3° E
```

Each indicator uses a distinct non-color state glyph (good/pending/bad shapes), its
label, and an accessible description containing the reason (for example
`No compass sensor`, `Calibrate compass`, `Compass warming up`), so status is not
color-only for sighted or assistive users. When the sensor is absent, calibration is
shown as not applicable/inactive; when declination is unavailable, the readout area shows
the localized declination-unavailable state instead of a numeric value. On narrow widths
the row may wrap/elide without colliding with the dial or time controls.

`Hold phone flat` (excessive tilt) or the tilt-unavailable warning appears near the dial
in reserved space or an overlay so the time/slider do not jump vertically. Warnings hide
when their condition clears and respect the precedence rule above.

### 5. Dial visual refresh

- **Degree labels:** every 30° on the ring: numbers at 30, 60, 120, 150, 210, 240, 300,
  330; `N/E/S/W` replace numbers at cardinals and stay international in all locales;
  `MN` stays `MN`. Numeric labels use a smaller, secondary style and scale with dial
  size.
- **Theme/ambience repaint:** explicitly repaint static/overlay Canvases when
  `Theme.colorScheme`, primary/secondary/highlight colors change, not only on width,
  height, or visibility changes.
- **Sun glyph:** small circle + short rays, yellow fill with a dark/contrast outline
  drawn in Canvas so it works in dark/light ambience and over golden/blue wedges. Below
  horizon uses manual dashes or a hollow stroke; Qt 5.6.3 Canvas has no `setLineDash()`.
  Keep existing wedge geometry/colors in the background layer.
- **Needle:** non-yellow distinct shape with a contrast halo/outline, visually distinct
  from the sun glyph even when bearings nearly coincide; sun glyph/labels/readout stay
  above it.
- **MN tick collision:** declination can be small or large; place the `MN` tag inward of
  the label ring or otherwise offset so it avoids `N`/`30`/`330` labels and the sun track
  at declinations across roughly ±30°. Verify zero/small/east/west cases.

Static geometry/labels and center readout stay upright; only the needle layer rotates.

### 6. Packaging, localization, and docs

Add `Requires: qt5-qtdeclarative-import-sensors` to the RPM spec (QML import dependency
only; no new C++ link library required). Keep `Permissions=Location` and no Internet
permission. Add all new QML imports/files to `DISTFILES`. Add real German translations
(formal *Sie*) for status/warning/accessible strings and localized declination
directions; refresh both catalogs and verify a clean build leaves them unchanged.

Update README and About page offline/True North/sensor-privacy/WMM2025 wording and add
the `about-page` modified-capability delta. Keep `core/THIRD_PARTY_NOTICES.md` and
`apps/sailfish/THIRD_PARTY_NOTICES.md` in sync for WMM2025 attribution; keep existing
True North footer semantics. On release preparation, bump RPM `Version`/`Release`,
`%changelog`, About identity, and the `about-page` spec requirements together.

## Risks / Trade-offs

- **Target device has no magnetometer/accelerometer or headings are poor** → trust-gated
  fallback hides the needle and reports explicit status; verify under Sailjail with
  `Permissions=Location` only before finalizing UI.
- **QtSensors azimuth sign or orientation differs on Sailfish** → isolate mapping in one
  helper; configure `axesOrientationMode` and verify portrait+landscape on device.
- **`calibrationLevel` values from Sailfish `sensorfw` vary** → log actual 0..1 values in
  the device probe, keep one tunable threshold, and never show a heading when untrusted.
- **Tilt compensation/sign behavior is unknown** → signed face-up formula verified on
  device, hysteresis, and a distinct tilt-unavailable state; manual calibration remains
  out of scope.
- **WMM2025 expires after 2030 / edge locations** → explicit model-window check, pole and
  blackout guards, fail-closed UI, no network update; schedule a future coefficient
  refresh.
- **Yellow sun glyph contrast on light ambience/golden wedges** → fixed outline and
  visual checks in both ambiences; distinguish by shape as well as color.
- **Dense labels near `N`/`MN` or German status strings** → numeric labels subordinate,
  MN tag offset, wrap/elide status row, verify across dial sizes and locales.
- **Sensor battery/CPU cost** → sensors run only foreground on active main page, bounded
  data rate/throttle, needle rotation uses a QML transform rather than Canvas repaint,
  and watchdog/lifecycle stops cleanly.

## Migration Plan

No persisted settings or data migration. Existing locations and solar calculations remain
unchanged; `settings.ini` keys are untouched. Add the new runtime dependency, QML imports,
and modified `about-page` spec; build/deploy and verify on device. Rollback by removing
the sensor imports/needle, core declination API, RPM Requires, and About/notices updates.
Release/About wording, spec identity, catalogs, and changelog are updated together during
normal release upkeep.

## Open Questions

None blocking. Sensor/calibration/tilt thresholds, exact QtSensors azimuth orientation
sign, and face-up acceleration sign are verification details covered by implementation
tasks and do not alter the specs or approach.
