# Tasks

## 1. About page and navigation

- [ ] 1.1 Add `qml/pages/AboutPage.qml` with the app description, offline/True North note, ~570-city gazetteer/accent-folding limitation, version/package identity (`0.1`, `harbour-solarcompass`), repository and GitHub Issues links, `0.1` changelog highlights, app/solunatus/city-database attribution, and accurate privacy note (offline/no logging, device IANA zone assumption, local `settings.ini` persistence); verify all required sections and strings are present and QML stays Qt 5.6.3-compatible.
- [ ] 1.2 Add `About` to `CompassPage.qml`'s `PullDownMenu` pushing `AboutPage.qml`, and add `qml/pages/AboutPage.qml` to `harbour-solarcompass.pro` `DISTFILES`; verify the menu entry navigates to the page/back and the QML file is packaged.
- [ ] 1.3 Keep external links on `Qt.openUrlExternally` and `Permissions=Location` only in `harbour-solarcompass.desktop`; verify the desktop file is unchanged and no `Internet` permission was added.

## 2. License and packaging

- [ ] 2.1 Add root `LICENSE` with the MIT license text and Copyright 2026 Timo Sulg; verify it exists and matches the MIT terms used by the spec metadata.
- [ ] 2.2 Package the app `LICENSE` under `%{_datadir}/%{name}/LICENSE` in `rpm/harbour-solarcompass.spec` alongside `THIRD_PARTY_NOTICES.md` and `LICENSE-SOLUNATUS`; verify the built RPM `/usr/share/harbour-solarcompass/` contains all three files.

## 3. German translations

- [ ] 3.1 Run `lupdate`/build translation update and add real German translations for every new About/menu string in `translations/harbour-solarcompass-de.ts`; verify zero `type="unfinished"` entries and that a subsequent clean-tree build leaves the German catalog unchanged.

## 4. Documentation

- [ ] 4.1 Update `apps/sailfish/README.md` and `notes/harbour-packaging.md` to describe the About page, privacy/offline limits, packaged MIT `LICENSE`, and the release upkeep rule syncing spec `Version`, `%changelog`, About version, and changelog; verify the documented sync steps match the actual files.

## 5. Integration verification

- [ ] 5.1 Run `task test`, `task lint`, `task smoke`, and `openspec validate add-about-page --strict` plus `openspec validate add-sailfish-solar-compass-mvp --strict`; verify all pass offline.
- [ ] 5.2 Build and check the RPM via `task build` and `task check` (commit first for clean-tree requirement); verify Harbour/rpmlint pass and `Permissions=Location` remains in the packaged desktop file.
- [ ] 5.3 Deploy on device and verify About opens from the pull-down menu, Back returns with location/date/time preserved, repository and feedback links open the external browser, German locale shows translated About text, and the privacy wording matches actual settings persistence; record results in notes.

## Workflow follow-up

- Archive this change after review/acceptance and sync the `about-page` spec to `openspec/specs/`.
- Add any reusable findings from implementation/review to `docs/review-learnings.md`.
