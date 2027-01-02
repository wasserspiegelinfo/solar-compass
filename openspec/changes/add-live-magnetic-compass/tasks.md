# Tasks

## 1. Device and dependency verification

- [ ] 1.1 Confirm the target Sailfish device exposes a QtSensors `Compass` sensor and an `Accelerometer` using a minimal sensor probe or temporary debug trace; record whether readings arrive flat and upright.
- [ ] 1.2 Verify the QtSensors azimuth sign/orientation on the device against a known heading and record the mapping needed for the needle rotation; document the result in `notes/harbour-packaging.md`.
- [ ] 1.3 Confirm the SDK target has `QtSensors 5.2` QML and that adding `qt5-qtdeclarative-import-sensors` to the RPM `Requires` is accepted by Harbour validation without a new Sailjail permission.

## 2. Core offline WMM2025 declination

- [ ] 2.1 Add WMM2025 spherical harmonic coefficients to `core/` with source/provenance and validity notes (2025–2030), and verify no new Cargo dependency or network access is introduced.
- [ ] 2.2 Implement the platform-neutral declination calculation API returning east-positive degrees for latitude, longitude, and instant; verify invalid/non-finite/out-of-range coordinates return the existing typed core error.
- [ ] 2.3 Add deterministic host tests with published WMM2025 reference fixtures (including east/west declination and southern/eastern hemispheres) asserting agreement within 0.5°, and verify `task test` and `task lint` pass.
- [ ] 2.4 Document the declination API, units, sign convention, and WMM2025 validity/source in `core/README.md` and notices; verify the documented example matches a test fixture.

## 3. Sailfish FFI and controller integration

- [ ] 3.1 Expose the declination calculation through the Sailfish FFI bridge with typed result/error handling and host bridge tests; verify `task smoke` passes and no panic crosses the FFI boundary.
- [ ] 3.2 Add controller properties/updates for declination of the active location and current real instant; recompute on active-location change, real-date rollover, and app resume; verify with host state tests that scrubbing time/date does not change declination.
- [ ] 3.3 Add Qt-free compass trust/filter logic in `src/solarstate.*`: sensor fresh/available state, calibration trust mapping, circular heading smoothing across 0°/360°, tilt calculation, upper/lower tilt hysteresis, and structured status reasons.
- [ ] 3.4 Add host smoke tests for smoothing wrap, timeout/stale readings, calibration thresholds, tilt hysteresis boundaries, and trust-gated needle visibility; verify `task smoke` and `task lint` pass.
- [ ] 3.5 Wire controller slots/properties for sensor readings and trust state, start/stop only when the main page is visible and the app is active, clear stale heading on stop/resume, and verify no background timer/KeepAlive is started.

## 4. QML compass sensors, status row, and lifecycle

- [ ] 4.1 Add `QtSensors 5.2` `Compass` and `Accelerometer` objects on `CompassPage.qml` wired to the controller, with availability/no-reading timeout handling and active state tied to page visibility and application active; verify the imports load on the Sailfish target.
- [ ] 4.2 Implement the compact centered status row below the dial with separate `Sensor` and `Calibration` indicators using shape/text plus accessible descriptions, and the localized declination readout; verify all states (missing sensor, untrusted calibration, healthy, not applicable) render without clipping.
- [ ] 4.3 Implement the transient `Hold phone flat` warning coupled to tilt trust state, hiding the needle above the upper threshold and restoring it only below the lower threshold; verify hysteresis manually/host tests and on device.
- [ ] 4.4 Ensure startup unresolved, navigation away, backgrounding, and cover activation do not run/subscribe to sensors or show a needle/declination; verify lifecycle with the existing startup trace and device background/resume checks.

## 5. Dial visual refresh and magnetic needle rendering

- [ ] 5.1 Add every-30° bearing labels to `CompassDial.qml` (`30, 60, 120, 150, 210, 240, 300, 330`) while keeping numbered labels off `N/E/S/W`; verify labels scale/render without overlap on dial resize and dark/light ambience.
- [ ] 5.2 Replace the plain sun dot with a yellow sun glyph (disc + rays, contrast outline), keep below-horizon dashed/hollow treatment, and verify readability over golden and blue wedges in both ambiences.
- [ ] 5.3 Add the fixed declination-positioned `MN` tick and its offset `MN` label so small declinations do not collide with `N`/adjacent labels; verify reference renderings across declination values.
- [ ] 5.4 Add the rotating segmented needle layer around the upright readout, visually distinct from the sun glyph with contrast halo, with layer order static art → needle → sun glyph → labels/readout; verify needle rotation uses QML transform without repainting the static Canvas per sample.
- [ ] 5.5 Add/update dial accessibility descriptions and all new compass/dial strings in both translation catalogs with real German translations (formal *Sie*, zero `unfinished`); verify German locale render has no untranslated placeholders.

## 6. Packaging, docs, and release identity

- [ ] 6.1 Add any new QML files and imports to `DISTFILES`, add `qt5-qtdeclarative-import-sensors` to the RPM `Requires`, and keep the desktop file at `Permissions=Location` only; verify packaged files/permissions in the built RPM.
- [ ] 6.2 Update README/About offline and True North wording to describe the magnetic needle, declination/WMM2025 scope, sensor trust states, and no background compass; verify docs match the implemented behavior.
- [ ] 6.3 Refresh translation catalogs and verify a clean-tree build leaves both catalogs unchanged and the German catalog has zero unfinished entries.
- [ ] 6.4 Bump package `Version`/`Release` and `%changelog` with matching About page identity/changelog only when preparing the release; verify `task build` and `task check` pass with 0 errors/warnings.

## 7. Device acceptance and integration verification

- [ ] 7.1 On device, verify the needle follows phone heading, aligns with the fixed `MN` tick to make dial top True North, and stays live while scrubbing time/date.
- [ ] 7.2 On device, verify the declination readout and `MN` tick update with active location/current date, stay unchanged while scrubbing, and match a known local reference.
- [ ] 7.3 On device, verify trust scenarios: missing/disabled sensor hides needle with red sensor status; poor calibration hides needle with calibrate status; excessive tilt shows `Hold phone flat` and hides needle; returning flat restores it without flicker.
- [ ] 7.4 On device, verify sensor lifecycle on background/resume, page navigation, startup-unresolved, and cover activation; confirm no stale needle and no background timer.
- [ ] 7.5 On device, visually verify the dial refresh (30° labels, sun glyph, distinct needle, MN tick collision, layering, dark/light ambience) and German locale strings/accessibility.
- [ ] 7.6 Run `task test`, `task lint`, `task smoke`, and `task check` after the final changes and record results in the change notes.

## Workflow follow-up

- Archive the change after implementation and device acceptance pass.
- Verify the archived main specs include `live-magnetic-compass` and `solar-dial-presentation`.
