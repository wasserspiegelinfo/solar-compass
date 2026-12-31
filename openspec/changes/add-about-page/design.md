# Design

## Context

See `proposal.md` for motivation. Existing conventions that constrain the approach:

- Sailfish app is Qt 5.6.3 / `Sailfish.Silica 1.0` QML with C++ glue only where stateful logic exists; the sibling `sailfish-app` already has a static `AboutPage.qml` pattern (Page + SilicaFlickable + sections, `Qt.openUrlExternally` links, inline version/changelog).
- The app declares `Permissions=Location` only and markets itself as offline. Sailjail's default Base profile allows opening URLs through the launcher/browser; app network access is not needed.
- Active and saved locations are persisted in `QStandardPaths::AppConfigLocation/settings.ini`; the privacy text must disclose that.
- `lupdate` runs during builds and rewrites `.ts` files; German strings must be real and finished. Every QML file must be listed in `DISTFILES`.
- RPM already packages `THIRD_PARTY_NOTICES.md` and `LICENSE-SOLUNATUS` under `/usr/share/harbour-solarcompass/`, but has no app `LICENSE`.

## Goals / Non-Goals

**Goals:**
- Static, offline About page with accurate Solar Compass content and German translations.
- Menu access from the main screen and packaging of all new files.
- Complete MIT attribution including a root app `LICENSE` file.
- No new permissions, dependencies, C++ controller surface, or network behavior.

**Non-Goals:**
- Runtime parsing of RPM headers or generated changelog tooling.
- In-app browser/WebView, live update checks, roadmap hosting, or telemetry.
- Settings screen beyond the menu entry to About.
- Changes to core/FFI/controller logic.

## Decisions

### Static Silica QML page, no C++ controller changes
Add `qml/pages/AboutPage.qml` as a `Page` with `SilicaFlickable` and sections: description/limits, version/package identity, links (repository + GitHub Issues), changelog, license/attribution, and privacy. Mirror sibling layout (`PageHeader`, `SectionHeader`, `DetailItem`, `BackgroundItem` links, wrapped `Label`s) and Qt 5.6.3-compatible QML.

Alternative: expose version/changelog/notices from C++ or read packaged files. Rejected: adds controller API and file-parsing code for a single release's static content.

### Menu entry and spec reconciliation
Add `About` to `CompassPage.qml`'s `PullDownMenu`, pushing `AboutPage.qml`. Add the file to `harbour-solarcompass.pro` `DISTFILES`. Reconcile the pending MVP `sun-compass-ui` menu requirement in place (four actions) because that capability is not yet synced to `openspec/specs/`.

### Keep `Permissions=Location` only; links via `Qt.openUrlExternally`
Both links open in the external browser through the launcher; no `Internet` permission is added. If device verification shows URL opening fails on the target Sailfish build, fallback is to display the URL as selectable text rather than broadening app permissions (revisit spec before changing).

### Version and changelog sync
Display version `0.1` and package `harbour-solarcompass` statically, and include the `0.1` initial-release highlights matching `rpm/harbour-solarcompass.spec` `%changelog`. Document in README/packaging notes that a release must update spec `Version`, `%changelog`, `AboutPage.qml` version, and changelog together (same upkeep rule as sibling `sailfish-app`).

### License files
Add root `LICENSE` with the MIT text and `Copyright (c) 2026 Timo Sulg`. Copy it in the RPM `%install` alongside `THIRD_PARTY_NOTICES.md` and `LICENSE-SOLUNATUS` under `/usr/share/harbour-solarcompass/`. The About page states app MIT plus solunatus 0.2.0 MIT (Copyright 2025 Michael A. McLarney) and the embedded city-database notice.

### Accurate privacy wording
Describe: calculations fully offline, no network/telemetry/logging; GPS uses device-configured IANA time zone (stale zone must be fixed in Sailfish Settings); active and saved locations persist locally in `settings.ini`. Do not claim locations are memory-only.

## Risks / Trade-offs

- [External URL opening may be blocked on older Sailfish/Sailjail builds] -> Verify on device; use selectable URL text fallback without adding `Internet` permission.
- [Hardcoded version/changelog drifts from RPM spec] -> Document sync steps in README/packaging notes and include a release checklist update.
- [`lupdate` rewrites `.ts` during build leaving dirty files or unfinished entries] -> Run lupdate/translation update, ensure zero `type="unfinished"` German entries, and verify a subsequent clean-tree build leaves the catalog unchanged.
- [Privacy wording overclaims] -> Explicitly mention local `settings.ini` persistence and device timezone assumption; compare against actual settings code before merging.
- [Qt 5.6.3/QML compatibility] -> Use existing page patterns and properties; no newer Qt APIs.
