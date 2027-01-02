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
`defaultAllowedOrientations` (portrait and landscape). Sailfish's Qt 5.6 sensorfw backend
does not implement sensor axes-orientation rotation and forwards the native compass
azimuth unchanged, so orientation compensation cannot rely on
`axesOrientationMode: Sensor.AutomaticOrientation`. The targeted Sailfish 5.1 device has
not yet been verified to expose usable `Compass`/`Accelerometer` sensors or to work under
Sailjail.

## Goals / Non-Goals

**Goals:**

- Keep the solar dial a fixed True North planning view while adding a live magnetic
  needle and a declination-positioned fixed `MN` tick.
- Make sensor trust visible and fail closed: never present an unavailable, poorly
  calibrated, tilted, inverted, stale, declination-less, blackout, or weak-field heading
  as a live needle.
- Keep the sensor heading smooth around 0°/360°, compensate explicitly for screen
  orientation, and keep rendering cheap (QML transform, not full dial Canvas repaint per
  sample).
- Keep all declination math offline and inside platform-neutral `core/` with pinned
  WMM2025 reference tests and safe edge handling.
- Preserve `Permissions=Location` only, offline behavior, and host-testable state.

**Non-Goals:**

- Background, cover, widget, or Quick-launch compass.
- Manual calibration UI or magnetometer interference diagnostics.
- Camera/AR overlay, map integration, or numeric heading readout.
- Device-local declination policy for remote planning locations (the alignment guarantee
  is scoped to when the active location represents the phone's physical location).
- Declination model updates after the embedded WMM2025 validity window.
- Package version/changelog bump in this change; that follows the repo's release-upkeep
  process as a separate update with matching About-page spec changes.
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
   horizon) drawn above the needle; repaints only on sun/time/geometry/theme changes, not
   every sensor sample.
4. **Top labels and readout** — static `N/E/S/W` and 30° numeric labels, the `MN` tag,
   and the upright center readout `Column`, always above moving art.

The needle is a segmented North pointer extending from just outside the center readout
radius (do not draw through the readout) to the outer ring with an arrowhead; a short
opposite tail is optional only if it stays clear of the readout and sun glyph. The fixed
`MN` tick is drawn at the declination azimuth from True North. The moving needle
represents magnetic north relative to the phone/dial top; overlapping them makes dial top
True North. The azimuth-to-screen-rotation mapping is isolated in one helper so the
sign/convention and orientation conversion can be verified and corrected on device.

*Alternative considered:* rotating the whole dial with True heading (rejected because the
user chose the static-map/baseplate mental model and it complicates readability).

### 2. Offline WMM2025 declination in `core/`

Add a platform-neutral declination module in `core/` embedding the WMM2025 spherical
harmonic coefficients (degree/order 12) with source/provenance and validity notes. The
calculation uses `h = 0 m` above the WGS84 ellipsoid, takes latitude, longitude, and an
instant (epoch ms, consistent with existing boundaries), converts to decimal year UTC,
does geodetic→geocentric conversion and spherical harmonic evaluation, and returns
east-positive declination in degrees (`+` = magnetic north east of True North).

Validity and edge policy:

- Validity is the UTC interval `[2025-01-01T00:00:00Z, 2030-01-01T00:00:00Z)` (NOAA's
  WMM2025 expires at the end of 2029). Instants outside it return explicit unavailable,
  not extrapolated values.
- Invalid/non-finite/out-of-range coordinates return typed core errors.
- Guard ±90° latitude (`1/cos(lat')` singularity).
- Use NOAA's horizontal field `H`: `H < 2,000 nT` is the blackout zone and returns
  unavailable; `2,000 <= H < 6,000 nT` is the caution zone and returns declination with a
  weak-field caution flag. Caution keeps the declination readout/`MN` tick shown with a
  localized caution state but hides the needle because a compass is unreliable there.
  Blackout hides `MN` tick/readout/needle with the declination-unavailable state. Neither
  returns NaN, panic, or a fabricated `0.0°`.
- Pinned reference fixtures use NOAA WMM2025 published test rows at 2025.0 and 2027.5
  with `h = 0 km` (height above the WGS84 ellipsoid), across multiple hemispheres,
  asserting agreement within 0.05°. If late-window coverage is needed, generate and pin
  separate NOAA reference outputs rather than loosening the tolerance.
- Declination depends only on location and real instant, not time zone or scrubbed
  planning time. The controller recomputes it on active-location change, app resume/page
  activation, foreground date rollover/clock correction, and Reset to Now. While the
  foreground compass is running, the single foreground watchdog rechecks the UTC instant
  against the validity window even in scrubbed mode, so crossing expiry or a clock
  correction invalidates the magnetic target immediately without a live/background timer.
- The declination model uses the **active location**, which may be a remote saved planning
  location. Only the fixed `MN` tick and declination readout use that model; the moving
  needle remains phone-relative magnetic north from the local sensor and is never rotated
  by the active/remote location's declination. The physical True North alignment guarantee
  therefore applies only when the active location represents the phone's actual location;
  About, README, and the declination readout accessibility description disclose this
  limitation. A device-local GPS declination policy is out of scope.
- FFI exposes the structured result/error/caution flag to the controller; QML formats the
  localized readout (`MN +4.3° E`, German `O`/`W`), and values rounding to zero show
  `MN 0.0°` with no direction letter or negative-zero sign.

Keep WMM2025 attribution in both `core/THIRD_PARTY_NOTICES.md` and packaged
`apps/sailfish/THIRD_PARTY_NOTICES.md`; the model is a US government public-domain product
and needs a source/validity note.

*Alternative considered:* a dipole approximation or skipping declination and aligning to
magnetic north directly (rejected: several degrees or 10°+ error would break True North
alignment with the sun/wedges).

### 3. Sensor integration, orientation, and testable trust state

Acquire `Compass` and `Accelerometer` via QtSensors QML on `CompassPage.qml`. Their
`active` bindings follow Silica `page.status === PageStatus.Active` and the controller's
application-active state (matching the existing startup page lifecycle pattern, not just
`page.visible`). QML handlers guard `if (!reading) return`, use a bounded `dataRate` and
a light throttle so 50–100 Hz `sensorfw` streams do not burn CPU/battery, and forward raw
readings/availability/error information into controller slots. QML does not own timeouts
or watchdogs; the controller/state owns one foreground watchdog for freshness, validity,
and clock checks.

Because Sailfish's Qt 5.6 sensorfw backend does not support sensor axes-orientation
rotation, compute heading-to-page rotation explicitly: read the current page/window
orientation angle and convert native compass azimuth into dial-top coordinates in one
isolated helper. Reset or rebase heading smoothing across orientation transitions so a
rotation cannot replay stale filtered values. Verify known bearings in portrait, both
supported landscape directions, and the transition on device.

Put pure trust/filter logic in a new Qt-free helper in `src/solarstate.*`, tested by host
smoke tests:

- **Freshness/warm-up:** require a fresh finite compass sample and a fresh finite
  accelerometer sample from the current activation, tracked independently with monotonic
  timestamps. One bounded freshness contract applies to every trust decision: a sample is
  fresh while age `< 2,000 ms` and stale/unavailable at age `>= 2,000 ms`; the initial
  warm-up timeout also expires at `2,000 ms`. The single foreground watchdog marks either
  stream stale on timeout. Before the first valid sample from each required stream or
  timeout, report a neutral pending state so launch/resume does not flash red. Tilt-only
  stream dropout hides the needle with tilt-unavailable and recovers only after a fresh
  accelerometer sample. Boundary tests cover 1,999 ms (fresh) versus 2,000 ms (stale) and
  warm-up timeout.
- **Calibration trust:** `calibrationLevel` is a `qreal` in `[0.0, 1.0]`; reject
  NaN/out-of-range and map to trusted/untrusted using one documented threshold (initial
  default `>= 0.6`, tunable after device logging).
- **Heading smoothing:** shortest-angle low-pass filtering around 0°/360°; reset/rebase
  on stop/resume and orientation changes so returning never shows a frozen stale heading.
- **Tilt:** signed face-up gravity orientation:
  `tilt = acos(clamp(z / norm, -1, 1))` (verify on device that face-up flat gives `z > 0`;
  if not, adjust the sign convention). Reject non-finite samples and near-zero magnitude
  (`norm <= epsilon`). Face-down/inverted/>90° tilts remain untrusted. Hide above an upper
  threshold (initial 30°) and re-enable only below a lower threshold (initial 25°) for
  hysteresis. Missing/unusable/stale accelerometer is its own tilt-unavailable state.
- **Declination/caution gate:** `hasDeclination` and `fieldCaution` are part of the
  unified gate; unsupported/blackout declination hides `MN` tick, numeric readout, and
  needle with a localized declination-unavailable state; caution keeps the readout/tick
  shown with localized weak-field caution but hides the needle. Sensor/calibration
  indicators stay accurate.
- **Unified gate and precedence:** `freshCompass && freshAccel && sensorAvailable &&
  calibrationTrusted && tiltAccepted && hasDeclination && !fieldCaution`. Only one
  primary warning/state is shown with priority: sensor/calibration status > declination
  unavailable > weak-field caution > tilt warning. Tilt and declination/caution warnings
  never coexist. Sensor/calibration failures suppress tilt warnings.
- **Lifecycle:** page inactive, app backgrounded, navigation away, dialog deactivation,
  startup unresolved, and cover activation stop subscriptions and the watchdog and clear
  stale heading state. No background timer or KeepAlive job exists; the single foreground
  watchdog runs only while the main page is Silica-active and the app is active, stops
  immediately on deactivate, and also rechecks real-instant validity/date changes even
  while scrubbed. Extend the existing opt-in coordinate-free trace with
  `compass_sensor_start`/`compass_sensor_stop` events and no headings/coordinates/
  declination values. Logging of calibration values during device probing is temporary
  probe output, never persisted/logged by the app.

Thresholds and the calibration cutoff live in one place with host tests for boundary,
warm-up, timeout, independent stream staleness/recovery, face-down/upside-down,
missing-accelerometer, caution/blackout, validity endpoints, clock corrections, and
hysteresis behavior; tune constants after device verification.

*Alternative considered:* reading sensors directly in C++ (`QCompass`/`QAccelerometer`);
rejected for now because QML QtSensors avoids adding a C++ QtSensors build dependency and
keeps sensor lifecycle tied to page status. The controller still owns the testable state
logic and watchdog.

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
the localized declination-unavailable state instead of a numeric value; in caution the
readout remains numeric with localized weak-field caution. The declination/readout
accessibility wording notes it uses the active location and that physical True North
alignment requires standing at that location. On narrow widths the row may wrap/elide
without colliding with the dial or time controls.

Only one primary warning is shown. `Hold phone flat` (excessive tilt) or the
tilt-unavailable warning appears near the dial in reserved space or an overlay so the
time/slider do not jump vertically; it is suppressed by higher-priority sensor/
calibration, declination-unavailable, or weak-field caution states and hides when its
condition clears.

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
permission. Add all new QML imports/files to `DISTFILES` (it lists new or moved files; the
QtSensors import is covered by the RPM runtime dependency). Add real German translations
(formal *Sie*) for status/warning/accessible strings, caution/declination directions, and
the remote-location disclaimer; refresh both catalogs and verify a clean build leaves
them unchanged.

Update README and About page offline/True North/sensor-privacy/remote-location/WMM2025
wording (including the `[2025-01-01, 2030-01-01)` UTC validity window and caution/blackout
scope) and apply the `about-page` capability delta. Keep
`core/THIRD_PARTY_NOTICES.md` and `apps/sailfish/THIRD_PARTY_NOTICES.md` in sync for
WMM2025 attribution; keep existing True North footer semantics. This change does not bump
package `Version`/`Release`; About identity remains `harbour-solarcompass 0.1-1` matching
the RPM and base `about-page` spec. If a release bump is wanted with this change, add
`MODIFIED` identity/changelog requirements to the `about-page` delta and update
spec/RPM/About together as separate release upkeep.

## Risks / Trade-offs

- **Target device has no magnetometer/accelerometer or headings are poor** → trust-gated
  fallback hides the needle and reports explicit status; verify under Sailjail with
  `Permissions=Location` only before finalizing UI.
- **Sensorfw ignores sensor axes-orientation mode** → explicit native-azimuth-to-page
  rotation conversion, smoothing reset/rebase on rotation, and device verification in
  portrait, both landscape directions, and transitions.
- **`calibrationLevel` values from Sailfish `sensorfw` vary** → temporarily log actual
  0..1 values in the device probe (no app persistence/logging), keep one tunable
  threshold, and never show a heading when untrusted.
- **Remote planning location differs from phone position** → alignment guarantee is scoped
  in docs/accessibility; remote locations use that location's declination only as an
  estimate.
- **Tilt compensation/sign and independent stream freshness** → signed face-up formula
  verified on device, hysteresis, independent monotonic freshness for both streams,
  tilt-only dropout/recovery tests, and a distinct tilt-unavailable state.
- **WMM2025 expiry, blackout/caution zones, and date/clock jumps** → explicit UTC window,
  NOAA `H` cutoffs, foreground validity rechecks even while scrubbed, fail-closed/public
  caution UI, no network update; schedule a future coefficient refresh.
- **Yellow sun glyph contrast on light ambience/golden wedges** → fixed outline and
  visual checks in both ambiences; distinguish by shape as well as color.
- **Dense labels near `N`/`MN` or long German status/disclaimer strings** → numeric labels
  subordinate, MN tag offset, wrap/elide status row, verify across dial sizes and
  locales.
- **Sensor battery/CPU cost** → sensors run only foreground on active main page, bounded
  data rate/throttle, needle rotation uses a QML transform rather than Canvas repaint,
  and single watchdog/lifecycle stops cleanly.

## Migration Plan

No persisted settings or data migration. Existing locations and solar calculations remain
unchanged; `settings.ini` keys are untouched. Add the new runtime dependency, QML imports,
and modified `about-page` delta; build/deploy and verify on device. Rollback by removing
the sensor imports/needle, core declination API, RPM Requires, and About/notices updates.
Release/About package identity and changelog stay at `harbour-solarcompass 0.1-1` unless a
separate release-upkeep update adds MODIFIED identity/changelog requirements and updates
spec/RPM/About together.

## Open Questions

None blocking. Sensor/calibration/tilt thresholds, exact QtSensors azimuth sign/page
orientation conversion, and face-up acceleration sign are verification details covered by
implementation tasks and do not alter the specs or approach.
