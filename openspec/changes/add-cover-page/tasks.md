# Tasks

## 1. Cover page, instant selection, and activation refresh

- [x] 1.1 Add `qml/cover/CoverPage.qml` with app/location branding, date/time and live/scrubbed state, sun azimuth/elevation or below-horizon/loading/unavailable labels, loading/error/no-window precedence for the light-window row, no-location placeholder, and the `Jump to Now` cover action; wire `cover: Qt.resolvedUrl("cover/CoverPage.qml")` in `harbour-solarcompass.qml` and add the QML file to `harbour-solarcompass.pro` `DISTFILES`; verify all state branches/strings are present and QML stays Qt 5.6.3-compatible.
- [x] 1.2 Expose window boundary UTC milliseconds and the resolved selected UTC instant from `SolarController` (cast 64-bit values to `qlonglong`), add a Qt-free `solarstate` helper selecting current `[start, end)` / earliest later available window by UTC instant while skipping invalid/unavailable data, and wire CoverPage to it; add deterministic `state_smoke` cases for exact start/end boundaries, DST spring-forward/fall-back, invalid data, and no-window; verify `task smoke`.
- [x] 1.3 Add `SolarController::refreshLiveForCover()` as a `Q_INVOKABLE` guarded to no-op when startup is unresolved or scrubbed and otherwise refresh live epoch/sun via existing `applyLiveCurrentEpoch`, and call it from `CoverPage` on `Cover.Active`/completion; keep the reset action required, enabled only when resolved and scrubbed, resetting in place without foregrounding and leaving the live timer stopped while inactive; verify guards/action lifecycle by code review and host/build checks (runtime behavior verified in 4.3).

## 2. German translations

- [x] 2.1 Run `lupdate` for both `translations/harbour-solarcompass.ts` and `translations/harbour-solarcompass-de.ts` and add real German translations for every new cover string using formal *Sie* register before the final commit; verify the German catalog has zero `type="unfinished"` entries (the source template may keep unfinished entries); catalog stability after the final build is verified in 4.2.

## 3. Documentation

- [x] 3.1 Update `apps/sailfish/README.md` and `notes/harbour-packaging.md` with cover content, instant-based window selection, loading/error/no-window precedence, activation-refresh snapshot behavior, no KeepAlive/background timer, cover reset action, German localization, and unchanged `Permissions=Location`; verify documented behavior matches the cover QML/controller.

## 4. Integration verification

- [x] 4.1 Run `task test`, `task lint`, `task smoke`, `openspec validate add-cover-page --strict`, and `openspec validate add-sailfish-solar-compass-mvp --strict`; verify all pass offline including new state smoke cases and existing Longyearbyen polar day/night/twilight plus exact-pole fixtures.
- [x] 4.2 Build and check the final RPM via `task build` and `task check` after committing (clean-tree requirement); verify Harbour/rpmlint pass, both tracked translation catalogs are unchanged after the build, the packaged QML includes `qml/cover/CoverPage.qml`, and packaged desktop keeps `Permissions=Location` only.
- [x] 4.3 Deploy the installed RPM and verify on device: minimizing shows the real cover instead of `Default cover` at both cover sizes including long German labels; resolved-location content and loading/error/no-window states; no-location startup placeholder (backup/restore `settings.ini`); cover reactivation after a minute away updates live snapshot without foregrounding Solar Compass; scrubbed preservation and local-date rollover; reset action resets in place without foregrounding and stays disabled while live; foreground resume still restores live behavior; German locale labels; and existing `live_timer_start` trace confirms no background timer/KeepAlive starts while minimized. Also select Longyearbyen offline and verify summer solstice `2026-06-21` (always-above, no-light-window), winter solstice `2026-12-21` (always-below, no-light-window), polar twilight `2026-02-10` (morning blue window shown, sunrise/sunset unavailable), plus exact-pole behavior where a controlled fixture is practical; confirm main dial/schedule localized reason labels and cover states; record results in notes.

## Workflow follow-up

- Archive this change after review/acceptance and sync the `cover-page` spec to `openspec/specs/`.
- Add any reusable findings from implementation/review to `docs/review-learnings.md`.
