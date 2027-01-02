# Tasks

## 1. Device and dependency verification

- [ ] 1.1 Run a minimal sensor probe under Sailjail with `Permissions=Location` only; confirm `Compass` and `Accelerometer` availability and record actual `calibrationLevel` values (qreal 0.0–1.0) flat, upright, portrait, and landscape, plus the face-up accelerometer `z` sign.
- [ ] 1.2 Verify the QtSensors azimuth sign/orientation in portrait and landscape against a known heading, test `axesOrientationMode: Sensor.AutomaticOrientation`, and record the mapping/results in `apps/sailfish/notes/harbour-packaging.md`.
- [ ] 1.3 Confirm the SDK target has `QtSensors 5.2` QML and that adding `qt5-qtdeclarative-import-sensors` to the RPM `Requires` is accepted by Harbour validation without a new Sailjail permission.

## 2. Core offline WMM2025 declination

- [ ] 2.1 Add WMM2025 spherical harmonic coefficients (degree/order 12, assumed `h = 0 m`) to `core/` with source/provenance and 2025.0–2030.0 validity notes; add the same attribution note to both `core/THIRD_PARTY_NOTICES.md` and `apps/sailfish/THIRD_PARTY_NOTICES.md`, and verify no new Cargo dependency or network access is introduced.
- [ ] 2.2 Implement the platform-neutral declination API returning east-positive degrees for latitude, longitude, and instant; return typed errors/unavailable for non-finite or out-of-range coordinates, ±90° latitude, magnetic-pole blackout/low horizontal field, and instants outside the 2025.0–2030.0 model window without NaN, panic, or a fabricated value.
- [ ] 2.3 Add deterministic host tests with published WMM2025 `h = 0 km` reference fixtures across 2025–2029 and multiple hemispheres asserting agreement within 0.05°, plus out-of-window, pole/blackout, longitude-wrap, and invalid-input fixtures; verify `task test` and `task lint` pass.
- [ ] 2.4 Document the declination API, altitude/sign/units, validity window, error/unavailable behavior, and WMM2025 source/notices in `core/README.md`; verify the documented example matches a test fixture.

## 3. Sailfish FFI and controller integration

- [ ] 3.1 Expose the declination calculation through the Sailfish FFI bridge with typed result/error/unavailable handling and host bridge tests; verify `task smoke` passes and no panic crosses the FFI boundary.
- [ ] 3.2 Add controller properties/updates for declination of the active location and current real instant; refresh on active-location change, app resume/page activation, live minute/date rollover, and Reset to Now; verify the pure refresh-policy helper with host state tests where practical and confirm scrubbing time/date does not change declination.
- [ ] 3.3 Add Qt-free compass trust/filter logic in `src/solarstate.*`: warm-up pending state, fresh-reading timeout, calibration trust mapping for qreal 0.0–1.0 (reject NaN/out-of-range, initial threshold 0.6), circular heading smoothing across 0°/360°, signed face-up tilt calculation with non-finite/near-zero/face-down guards, upper/lower tilt hysteresis, missing-accelerometer state, declination-available gate, and unified precedence structs.
- [ ] 3.4 Add host smoke tests for warm-up/no-flash, timeout/stale readings, calibration bounds/threshold, smoothing wrap, face-down/upside-down/near-zero/non-finite tilt, hysteresis boundaries, missing accelerometer, declination gate, and trust precedence; verify `task smoke` and `task lint` pass.
- [ ] 3.5 Wire controller slots/properties for sensor readings and trust state, stop/clear stale heading on deactivate, keep any staleness watchdog foreground-only on the active main page, emit coordinate-free `compass_sensor_start`/`compass_sensor_stop` trace events, and verify no background timer or KeepAlive is started.

## 4. QML compass sensors, status row, and lifecycle

- [ ] 4.1 Add `QtSensors 5.2` `Compass` and `Accelerometer` objects on `CompassPage.qml` wired to the controller, active only when `page.status === PageStatus.Active` and the app is active, with `axesOrientationMode: Sensor.AutomaticOrientation`, `if (!reading)` guards, bounded data rate/throttle, and no-reading timeout; verify the imports load on the Sailfish target.
- [ ] 4.2 Implement the compact centered status row below the dial with separate `Sensor` and `Calibration` indicators using distinct non-color state glyphs, labels, and accessible reasons (warm-up, no sensor, calibrate, not applicable, healthy) plus the localized declination readout and declination-unavailable state; verify all states render without clipping on narrow widths and German strings.
- [ ] 4.3 Implement the transient localized `Hold phone flat` and tilt-unavailable warnings in reserved space or an overlay near the dial without shifting the time/slider, with trust-precedence suppression and hysteresis; verify manually/on device that layout does not jump.
- [ ] 4.4 Ensure startup unresolved, navigation away, dialog/page deactivation, backgrounding, and cover activation stop subscriptions and show no stale needle/declination; verify with `compass_sensor_start`/`compass_sensor_stop` traces and device lifecycle checks.

## 5. Dial visual refresh and magnetic needle rendering

- [ ] 5.1 Add every-30° bearing labels to `CompassDial.qml` (`30, 60, 120, 150, 210, 240, 300, 330`) while keeping `N/E/S/W` unnumbered and international in all locales; wire Theme color/colorScheme repaint triggers and verify labels scale/render without overlap on dial resize and dark/light ambience.
- [ ] 5.2 Replace the plain sun dot with a yellow sun glyph (disc + rays, contrast outline), keep below-horizon treatment using manual dashes or hollow stroke without `setLineDash()`, and verify readability over golden/blue wedges in both ambiences without changing wedge colors/geometry.
- [ ] 5.3 Add the fixed declination-positioned `MN` tick and offset `MN` tag avoiding `N`/`30`/`330` and the sun track across small, zero, and ±30° declinations; verify reference renderings at representative declinations.
- [ ] 5.4 Split `CompassDial.qml` into four layers: static background Canvas (rings, ticks, wedges, `MN` tick), rotating segmented needle item/Canvas around the upright readout with non-yellow shape + contrast halo, sun glyph overlay Canvas above the needle, and top labels/readout; verify needle rotation uses a QML transform without static/sun Canvas repaint per sensor sample.
- [ ] 5.5 Add/update dial accessibility descriptions and all new compass/dial strings in both translation catalogs with real German translations (formal *Sie*, zero `unfinished`), including statuses, warnings, declination unavailable, and localized declination directions; verify German locale render has no untranslated placeholders.

## 6. Packaging, docs, and release identity

- [ ] 6.1 Add new QML files/imports to `DISTFILES`, add `qt5-qtdeclarative-import-sensors` to RPM `Requires`, keep `Permissions=Location` only, and keep `core/THIRD_PARTY_NOTICES.md` and `apps/sailfish/THIRD_PARTY_NOTICES.md` in sync; verify packaged files, notices, and permissions in the built RPM.
- [ ] 6.2 Update README/About text to describe the magnetic needle, declination/WMM2025 scope, local-only sensor privacy, trust states, and no background compass, and apply the `about-page` modified-capability delta; verify docs and About page match implemented behavior.
- [ ] 6.3 Refresh translation catalogs and verify a clean-tree build leaves both catalogs unchanged and the German catalog has zero unfinished entries.
- [ ] 6.4 When preparing the release, bump package `Version`/`Release`, `%changelog`, About page identity/changelog, and the matching `about-page` spec requirements together; verify `task build` and `task check` pass with 0 errors/warnings.

## 7. Device acceptance and integration verification

- [ ] 7.1 On device, verify the needle follows phone heading in portrait and landscape, aligns with the fixed `MN` tick to make dial top True North, and stays live while scrubbing time/date.
- [ ] 7.2 On device, verify the declination readout and `MN` tick update on active location/app resume/page activation/live date rollover/Reset to Now, stay unchanged while scrubbing, match a known local reference, and handle zero/east/west formatting and German directions.
- [ ] 7.3 On device/host fixtures, verify trust scenarios: neutral warm-up without red flash, missing sensor, poor calibration, missing/unusable accelerometer, excessive tilt with hysteresis, face-down/upside-down rejection, warning precedence, and declination unavailable fail-closed states.
- [ ] 7.4 On device, verify sensor lifecycle on background/resume, page navigation, dialog deactivation, startup-unresolved, and cover activation; confirm trace events are coordinate/heading-free, no stale needle, and no background timer.
- [ ] 7.5 On device, visually verify the dial refresh (30° labels, sun glyph, distinct needle, MN tick collision, four-layer stacking, dark/light ambience theme changes) and German locale strings/accessibility.
- [ ] 7.6 Run `task test`, `task lint`, `task smoke`, and `task check` after the final changes and record results in the change notes.

## Workflow follow-up

- Archive the change after implementation and device acceptance pass.
- Verify the archived main specs include `live-magnetic-compass`, `solar-dial-presentation`, and the updated `about-page`.
