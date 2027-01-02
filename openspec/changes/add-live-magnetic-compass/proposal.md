# Proposal

## Why

On cloudy days or without a visible sun, the static north-up solar dial does not help the
user find True North before planning a shot. A sensor-driven magnetic compass needle,
combined with a declination-adjusted Magnetic North mark, lets the user orient the phone
and the existing True North solar dial to the real world while keeping all solar bearings
unchanged. The dial also needs clearer visual separation between its solar and magnetic
elements as more information is added.

## What Changes

- Add a live magnetic compass needle to the main dial: a segmented needle around the
  upright center readout, always driven by device sensors while the main page is visible
  and the app is active, including when time/date is scrubbed.
- Add a fixed Magnetic North (`MN`) tick on the static True North ring at the local
  declination offset, plus a compact declination readout (for example `MN +4.3° E`) under
  the dial. Turning the phone until the moving needle overlaps the fixed `MN` tick makes
  the top of the dial True North and aligns the sun marker and light windows with reality
  when the active location represents the phone's physical location. The moving needle
  remains phone-relative magnetic north, while only the `MN` tick/readout use the active
  location model; remote/saved planning locations are disclosed as estimate-only for
  physical alignment.
- Add offline geomagnetic declination to `core/` using WMM2025 coefficients for the active
  location and the current real date, with host fixtures against reference values. The
  model is valid over `[2025-01-01, 2030-01-01)` UTC (expires at the end of 2029) and its
  coefficients need later refresh.
- Add trust/status feedback under the dial: separate `Sensor` and `Calibration` indicators
  (distinct non-color state glyphs, labels, and accessibility descriptions, not color
  alone). The needle is shown only when the compass sensor, calibration, tilt, and
  declination are all trusted. Missing sensor hides the needle and marks the sensor
  indicator red; low calibration hides the needle and marks calibration red; missing
  accelerometer or declination also fail closed. A neutral warm-up state avoids a red
  flash before the first sample or timeout.
- Add accelerometer tilt detection with a signed face-up orientation check: hide the
  needle and show a transient localized `Hold phone flat` warning when the phone is tilted
  beyond a threshold, with hysteresis to avoid flicker. Missing/unusable accelerometer
  readings hide the needle with an explicit tilt-unavailable state.
- Define WMM2025 validity/edge behavior: assume `0 m` above the WGS84 ellipsoid, use the
  UTC validity interval `[2025-01-01, 2030-01-01)`, treat NOAA blackout (`H < 2,000 nT`)
  as unavailable and caution zone (`2,000 <= H < 6,000 nT`) as untrusted for the needle
  with a localized caution state, and fail closed whenever declination cannot be computed
  or validity expires while the foreground compass is running (including scrubbed mode).
- Refresh the static solar dial visuals: degree labels every 30° around the ring
  (`30, 60`, `E`, `120, 150`, `S`, `210, 240`, `W`, `300, 330`; `N/E/S/W` stay
  unnumbered), a small yellow sun glyph with contrast outline instead of the plain dot
  (dashed/hollow below the horizon), and a visually distinct non-yellow needle with a
  contrast halo. Keep static wedges, cardinals, and center readout unchanged in position;
  layer static dial art under the needle under the sun glyph under labels/readout.
- Keep `Permissions=Location` only (it already grants sensor access on Sailfish); add the
  `qt5-qtdeclarative-import-sensors` runtime dependency and real German translations for
  all new strings.
- Out of scope: background/cover compass, widget/Quick-launch compass, manual calibration
  workflow, map/AR camera overlay, compass heading readout, device-local declination
  policy for remote planning locations, package version/changelog bump in this change, and
  declination model updates after the WMM2025 validity window.

## Capabilities

### New Capabilities

- `live-magnetic-compass`: foreground sensor-driven magnetic needle, offline declination
  and `MN` alignment target, sensor/calibration/tilt trust states, lifecycle, and
  localization.
- `solar-dial-presentation`: static solar dial visual refresh with 30° bearing labels,
  distinct sun glyph/color treatment, and readable layering alongside the compass needle.

### Modified Capabilities

- `about-page`: disclose the local-only magnetic compass/tilt sensor use and WMM2025
  scope in the About offline/privacy/attribution text.

## Impact

- `core/`: new offline declination module (WMM2025 coefficient table and calculation),
  public API/docs, and deterministic host tests with tight reference declination
  fixtures, model-window and pole guards. Keep WMM2025 attribution in both
  `core/THIRD_PARTY_NOTICES.md` and packaged `apps/sailfish/THIRD_PARTY_NOTICES.md`.
- Sailfish FFI bridge, controller/state: expose declination readout for the active location
  and current date; sensor reading, smoothing, calibration/tilt trust state, and lifecycle
  handling on the Qt event loop.
- QML: `CompassDial.qml` and `CompassPage.qml` for the needle layer, fixed `MN` tick,
  degree labels, sun glyph, status indicators, declination readout, and tilt warning.
- Packaging/docs: `harbour-solarcompass.pro`, RPM `Requires`, German/English translation
  catalogs, README/About notes about magnetic north and WMM validity. No new Sailjail
  permission and no network access.
- Target-device verification remains required for sensor presence, QtSensors azimuth sign,
  calibration behavior, tilt thresholds, and upright-vs-flat accuracy.
