# Tasks

## 1. Cover page and activation refresh

- [ ] 1.1 Add `qml/cover/CoverPage.qml` with app/location branding, date/time and live/scrubbed state, sun azimuth/elevation or below-horizon/loading/unavailable labels, current/next light-window selection, no-location placeholder, and the `Jump to Now` cover action; wire `cover: Qt.resolvedUrl("cover/CoverPage.qml")` in `harbour-solarcompass.qml` and add the QML file to `harbour-solarcompass.pro` `DISTFILES`; verify all states/strings are present and QML stays Qt 5.6.3-compatible.
- [ ] 1.2 Add `SolarController::refreshLiveForCover()` as a `Q_INVOKABLE` guarded to no-op when startup is unresolved or scrubbed and otherwise refresh live epoch/sun via existing `applyLiveCurrentEpoch`, and call it from `CoverPage` on `Cover.Active`/completion; verify live refresh, scrubbed preservation, startup placeholder behavior, and that no background timer/KeepAlive job starts while minimized.

## 2. German translations

- [ ] 2.1 Run `lupdate` for both `translations/harbour-solarcompass.ts` and `translations/harbour-solarcompass-de.ts` and add real German translations for every new cover string using formal *Sie* register; verify zero `type="unfinished"` entries and a clean-tree build leaves both tracked catalogs unchanged.

## 3. Documentation

- [ ] 3.1 Update `apps/sailfish/README.md` and `notes/harbour-packaging.md` with cover content, activation-refresh snapshot behavior, no KeepAlive/background timer, cover action, German localization, and unchanged `Permissions=Location`; verify documented behavior matches the cover QML/controller.

## 4. Integration verification

- [ ] 4.1 Run `task test`, `task lint`, `task smoke`, `openspec validate add-cover-page --strict`, and `openspec validate add-sailfish-solar-compass-mvp --strict`; verify all pass offline.
- [ ] 4.2 Build and check the RPM via `task build` and `task check` (commit first for clean-tree requirement); verify Harbour/rpmlint pass, the packaged QML includes `qml/cover/CoverPage.qml`, and packaged desktop keeps `Permissions=Location` only.
- [ ] 4.3 Deploy the installed RPM and verify on device: minimizing shows the real cover instead of `Default cover`; resolved-location content, no-location startup placeholder (backup/restore `settings.ini`), live activation refresh, scrubbed preservation, cover reset action behavior, German locale labels, and no background timer/KeepAlive dependency; record results in notes.

## Workflow follow-up

- Archive this change after review/acceptance and sync the `cover-page` spec to `openspec/specs/`.
- Add any reusable findings from implementation/review to `docs/review-learnings.md`.
