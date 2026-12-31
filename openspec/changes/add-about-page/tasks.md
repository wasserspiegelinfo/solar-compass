# Tasks

## 1. About page and navigation

- [x] 1.1 Add `qml/pages/AboutPage.qml` with the app description, offline/True North note, ~570-city gazetteer/accent-folding limitation, package identity (`harbour-solarcompass 0.1-1`), repository and GitHub Issues links, `0.1-1` changelog highlights, app/solunatus/city-database attribution, and accurate privacy note (offline/no network or coordinate logging, opt-in coordinate-free startup tracing, automatic startup GPS only without a valid stored location, device IANA zone assumption, local `settings.ini` persistence); verify all required sections and strings are present and QML stays Qt 5.6.3-compatible.
- [x] 1.2 Add `About` to `CompassPage.qml`'s `PullDownMenu` pushing `AboutPage.qml`, and add `qml/pages/AboutPage.qml` to `harbour-solarcompass.pro` `DISTFILES`; verify the menu entry navigates to the page/back and the QML file is packaged.
- [x] 1.3 Keep external links on `Qt.openUrlExternally` and `Permissions=Location` only in `harbour-solarcompass.desktop`; verify the desktop file is unchanged and no `Internet` permission was added.

## 2. License and packaging

- [x] 2.1 Add `apps/sailfish/LICENSE` with the MIT license text and Copyright 2026 Timo Sulg so it is inside the nested `sfdk` archive source; verify it exists and matches the MIT terms used by the spec metadata.
- [ ] 2.2 Copy `apps/sailfish/LICENSE` to `%{_datadir}/%{name}/LICENSE` in `rpm/harbour-solarcompass.spec` alongside `THIRD_PARTY_NOTICES.md` and `LICENSE-SOLUNATUS`; verify the newly built RPM `/usr/share/harbour-solarcompass/` contains all three files.

## 3. German translations

- [ ] 3.1 Run `lupdate`/build translation update for both `translations/harbour-solarcompass.ts` and `translations/harbour-solarcompass-de.ts`, and add real German translations for every new About/menu string using formal *Sie* register; verify zero `type="unfinished"` entries in the German catalog and that a subsequent clean-tree build leaves both tracked catalogs unchanged.

## 4. Documentation

- [x] 4.1 Update `apps/sailfish/README.md` and `notes/harbour-packaging.md` to describe the About page, privacy/offline limits, packaged MIT `LICENSE`, and the release upkeep rule syncing spec `Version`, `%changelog`, About version, and changelog; verify the documented sync steps match the actual files.

## 5. Integration verification

- [x] 5.1 Run `task test`, `task lint`, `task smoke`, and `openspec validate add-about-page --strict` plus `openspec validate add-sailfish-solar-compass-mvp --strict`; verify all pass offline.
- [ ] 5.2 Build and check the newly built RPM via `task build` and `task check` (commit first for clean-tree requirement); verify Harbour/rpmlint pass, `Permissions=Location` remains in the packaged desktop file, `/usr/share/harbour-solarcompass/` contains the three license/notice files, and the packaged identity `harbour-solarcompass 0.1-1` plus newest changelog entry match what the About page displays.
- [ ] 5.3 Deploy the installed RPM from a normal launcher start under Sailjail and verify About opens from the pull-down menu; Back preserves location plus scrubbed date/time while live mode stays live and shows the current local date/time; both exact repository and feedback URLs open the external browser with `Permissions=Location` only; German locale shows translated About text; and the privacy wording matches actual settings, startup GPS, and trace behavior; record results in notes.

## Workflow follow-up

- Archive this change after review/acceptance and sync the `about-page` spec to `openspec/specs/`.
- Add any reusable findings from implementation/review to `docs/review-learnings.md`.
