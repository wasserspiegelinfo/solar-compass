# Tasks

## 1. Device and dependency verification

- [x] 1.1 Run a minimal sensor probe under Sailjail with `Permissions=Location` only; confirm `Compass` and `Accelerometer` availability and temporarily record actual `calibrationLevel` values (qreal 0.0–1.0) flat, upright, portrait, and landscape plus the face-up accelerometer `z` sign; verify probe output is temporary and never persisted/logged by the app.
- [ ] 1.2 Verify the QtSensors azimuth sign/orientation in portrait, both supported landscape directions, and the transition against a known heading; account for sensorfw forwarding native azimuth (unsupported axes orientation mode), record the explicit native-to-page conversion mapping/results in `apps/sailfish/notes/harbour-packaging.md`.
- [x] 1.3 Confirm the SDK target has `QtSensors 5.2` QML and that adding `qt5-qtdeclarative-import-sensors` to the RPM `Requires` is accepted by Harbour validation without a new Sailjail permission.

## 2. Core offline WMM2025 declination

- [x] 2.1 Add WMM2025 spherical harmonic coefficients (degree/order 12, assumed `h = 0 m` above the WGS84 ellipsoid) to `core/` with source/provenance and `[2025-01-01, 2030-01-01)` UTC validity notes; add the same attribution note to both `core/THIRD_PARTY_NOTICES.md` and `apps/sailfish/THIRD_PARTY_NOTICES.md`, and verify no new Cargo dependency or network access is introduced.
- [x] 2.2 Implement the platform-neutral declination API returning east-positive degrees for latitude, longitude, and instant; return typed errors/unavailable/weak-field caution for non-finite or out-of-range coordinates, ±90° latitude, instants outside the UTC validity interval, NOAA blackout `H < 2,000 nT` (unavailable), and caution zone `2,000 <= H < 6,000 nT` (declination + caution flag), without NaN, panic, or fabricated values.
- [x] 2.3 Add deterministic host tests using pinned NOAA WMM2025 reference rows at 2025.0 and 2027.5 with `h = 0 km` above the WGS84 ellipsoid across multiple hemispheres asserting agreement within 0.05°, plus exact validity-endpoint, blackout/caution cutoff, pole, longitude-wrap, and invalid-input fixtures; pin separate NOAA reference outputs if late-window coverage is needed; verify `task test` and `task lint` pass.
- [x] 2.4 Document the declination API, WGS84 altitude datum, sign/units, UTC validity window, blackout/caution policy, remote-location scope, error result, and WMM2025 source/notices in `core/README.md`; verify documented examples match test fixtures.

## 3. Sailfish FFI and controller integration

- [x] 3.1 Expose the declination calculation through the Sailfish FFI bridge with typed result/error/unavailable/caution handling and host bridge tests; verify `task smoke` passes and no panic crosses the FFI boundary.
- [x] 3.2 Add controller properties/updates for declination of the active location and current real instant; refresh on active-location change, app resume/page activation, foreground date rollover/clock correction, and Reset to Now; verify scrubbing within the window does not change declination and host state tests cover the pure refresh/validity policy where practical.
- [x] 3.3 Add Qt-free compass trust/filter logic in `src/solarstate.*`: warm-up pending state, bounded 2,000 ms maximum sample age / warm-up timeout on a monotonic clock with independent freshness for compass and accelerometer streams, calibration trust mapping for qreal 0.0–1.0 (reject NaN/out-of-range, initial threshold 0.6), circular heading smoothing across 0°/360° with orientation-change reset/rebase, signed face-up tilt calculation with non-finite/near-zero/face-down guards, upper/lower tilt hysteresis, stale/missing-accelerometer state, declination-available/caution gate, unified trust gate, and single-warning precedence structs.
- [x] 3.4 Add host smoke tests for warm-up on each stream, freshness boundary 1,999 ms fresh vs 2,000 ms stale and warm-up timeout, tilt-only dropout/recovery, calibration bounds/threshold, smoothing wrap and rotation rebase, face-down/upside-down/near-zero/non-finite tilt, hysteresis boundaries, missing accelerometer, declination gate/caution/blackout, validity endpoints/clock correction in scrubbed mode, and single-warning precedence; verify `task smoke` and `task lint` pass.
- [x] 3.5 Wire controller slots/properties for sensor readings and trust state, own the single foreground watchdog for freshness of both streams and real-instant validity/clock checks even while scrubbed, stop/clear stale heading/watchdog on deactivate, emit coordinate-free `compass_sensor_start`/`compass_sensor_stop` trace events, and verify no background timer or KeepAlive is started.

## 4. QML compass sensors, status row, and lifecycle

- [x] 4.1 Add `QtSensors 5.2` `Compass` and `Accelerometer` objects on `CompassPage.qml` wired to the controller, active only when `page.status === PageStatus.Active` and the app is active, with `if (!reading)` guards and bounded data rate/throttle; report readings/availability/errors to the controller without relying on `axesOrientationMode`, pass/derive the current page orientation for explicit native-to-page conversion, and verify imports load on the Sailfish target without QML-owned timeouts.
- [x] 4.2 Implement the compact centered status row below the dial with separate `Sensor` and `Calibration` indicators using distinct non-color state glyphs, labels, and accessible reasons (warm-up, no sensor, calibrate, not applicable, healthy), the localized declination readout, declination-unavailable and weak-field caution states, and declination accessibility wording noting the active-location/remote-alignment limitation; verify all states render without clipping on narrow widths and German strings.
- [ ] 4.3 Implement the transient localized `Hold phone flat` and tilt-unavailable warnings in reserved space or an overlay near the dial without shifting the time/slider, honoring single-warning precedence and hysteresis; verify on device that layouts do not jump and warnings never overlap.
- [ ] 4.4 Ensure startup unresolved, navigation away, dialog/page deactivation, backgrounding, and cover activation stop subscriptions/watchdog and show no stale needle/declination; verify with `compass_sensor_start`/`compass_sensor_stop` traces and device lifecycle checks.

## 5. Dial visual refresh and magnetic needle rendering

- [x] 5.1 Add every-30° bearing labels to `CompassDial.qml` (`30, 60, 120, 150, 210, 240, 300, 330`) while keeping `N/E/S/W` unnumbered and international in all locales; wire Theme color/colorScheme repaint triggers and verify labels scale/render without overlap on dial resize and dark/light ambience.
- [x] 5.2 Replace the plain sun dot with a yellow sun glyph (disc + rays, contrast outline), keep below-horizon treatment using manual dashes or hollow stroke without `setLineDash()`, and verify readability over golden/blue wedges in both ambiences without changing wedge colors/geometry.
- [x] 5.3 Add the fixed declination-positioned `MN` tick and offset `MN` tag avoiding `N`/`30`/`330` and the sun track across small, zero, and ±30° declinations; verify reference renderings at representative declinations.
- [x] 5.4 Split `CompassDial.qml` into four layers: static background Canvas (rings, ticks, wedges, `MN` tick), rotating segmented needle item/Canvas around the upright readout with non-yellow shape + contrast halo, sun glyph overlay Canvas above the needle, and top labels/readout; verify needle rotation uses a QML transform without static/sun Canvas repaint per sensor sample.
- [x] 5.5 Add/update dial accessibility descriptions and all new compass/dial strings in both translation catalogs with real German translations (formal *Sie*, zero `unfinished`), including statuses, caution/tilt/declination warnings, remote-location disclaimer, and localized declination directions; verify German locale render has no untranslated placeholders.

## 6. Packaging, docs, and release identity

- [x] 6.1 Add new QML files/imports to `DISTFILES` (it lists new or moved files; QtSensors import is covered by the RPM runtime dependency), add `qt5-qtdeclarative-import-sensors` to RPM `Requires`, keep `Permissions=Location` only, and keep `core/THIRD_PARTY_NOTICES.md` and `apps/sailfish/THIRD_PARTY_NOTICES.md` in sync; verify packaged files, notices, and permissions in the built RPM.
- [x] 6.2 Update README/About text to describe the magnetic needle, WGS84/UTC-validity WMM2025 scope, blackout/caution policy, local-only sensor privacy, remote-location alignment limitation, trust states, and no background compass, and apply the `about-page` modified-capability delta; verify docs and About page match implemented behavior.
- [x] 6.3 Refresh translation catalogs and verify a clean-tree build leaves both catalogs unchanged and the German catalog has zero unfinished entries.
- [x] 6.4 Keep package `Version`/`Release`, `%changelog`, and About identity at `0.1-1` matching the RPM and base `about-page` spec (do not bump in this change); if a release bump is wanted with this change, add `MODIFIED` identity/changelog requirements to the `about-page` delta and update spec/RPM/About together; verify `task build` and `task check` pass with 0 errors/warnings.

## 7. Device acceptance and integration verification

- [ ] 7.1 On device, verify the needle follows phone heading and detects known bearings in portrait, both supported landscape directions, and the transition; verify the needle remains phone-relative (never rotated by active/remote declination), only the `MN` tick/readout use the active location model, aligning with the fixed `MN` tick makes dial top True North when the active location matches the phone's location, and the needle stays live while scrubbing.
- [ ] 7.2 On device, verify the declination readout and `MN` tick update on active location/app resume/page activation/foreground date or clock change/Reset to Now, stay unchanged while scrubbing within the window, match a known local reference, and handle zero/east/west formatting, German directions, and remote-location disclaimer visibility.
- [x] 7.3 On device/host fixtures, verify trust scenarios: neutral warm-up without red flash, 2,000 ms freshness boundary and warm-up timeout, missing sensor, poor calibration, missing/unusable/stale accelerometer/tilt-only dropout and recovery, excessive tilt with hysteresis, face-down/upside-down rejection, single-warning precedence/no overlap, blackout/caution/declination-unavailable fail-closed states, and scrubbed expiry/clock-correction handling where feasible.
- [ ] 7.4 On device, verify sensor lifecycle on background/resume, page navigation, dialog deactivation, startup-unresolved, and cover activation; confirm trace events are coordinate/heading-free, no stale needle, and no background timer.
- [x] 7.5 On device, visually verify the dial refresh (30° labels, sun glyph, distinct needle, MN tick collision, four-layer stacking, dark/light ambience theme changes) and German locale strings/accessibility.
- [x] 7.6 Run `task test`, `task lint`, `task smoke`, and `task check` after the final changes and record results in the change notes.

## Workflow follow-up

- Archive the change after implementation and device acceptance pass.
- Verify the archived main specs include `live-magnetic-compass`, `solar-dial-presentation`, and the updated `about-page`.
- If a package release bump is later desired, update the `about-page` identity/changelog requirements, RPM spec, and About page together during release upkeep.
- Follow-up OpenSpec change (out of scope for this change): add a compass calibration help/re-calibration page reachable from the main compass status/menu, with concise figure-8/movement guidance and a small illustrative image, live local sensor diagnostics (sensor availability, calibration score/level, tilt/heading status; never persisted or logged), and localized German strings/accessibility; no new permissions or network access.
