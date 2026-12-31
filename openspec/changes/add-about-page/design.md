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
- Complete MIT attribution including an app-local `apps/sailfish/LICENSE` file.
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
Both links open in the external browser through the launcher; no `Internet` permission is added. Verify both exact URLs on device from a normal launcher start of the installed RPM under Sailjail with `Permissions=Location` only. If handoff fails, do not silently accept a fallback; revisit the plan/acceptance before changing behavior or permissions.

### Version and changelog sync
Display package identity `harbour-solarcompass 0.1-1` (matching RPM `Version: 0.1` and `Release: 1`) statically, and include the `0.1-1` initial-release highlights matching `rpm/harbour-solarcompass.spec` `%changelog`. Document in README/packaging notes that a release must update spec `Version`/`Release`, `%changelog`, `AboutPage.qml` version, and changelog together (same upkeep rule as sibling `sailfish-app`). Final verification compares the displayed identity and newest highlights with the built RPM.

### License files
Add `apps/sailfish/LICENSE` with the MIT text and `Copyright (c) 2026 Timo Sulg`. The file lives in the app directory because the verified nested `sfdk` workflow archives `apps/sailfish/`, not the repository root. Copy it in the RPM `%install` alongside `THIRD_PARTY_NOTICES.md` and `LICENSE-SOLUNATUS` under `/usr/share/harbour-solarcompass/`. The About page states app MIT plus solunatus 0.2.0 MIT (Copyright 2025 Michael A. McLarney) and the embedded city-database notice.

### Accurate privacy wording
Describe: calculations fully offline, no network, telemetry, or coordinate logging; opt-in `SOLARCOMPASS_TRACE_STARTUP=1` tracing records startup events without coordinates; startup may automatically request a GPS fix only when no valid stored active location exists; GPS uses device-configured IANA time zone (stale zone must be fixed in Sailfish Settings); active and saved locations persist locally in `settings.ini`. Do not claim locations are memory-only.

## Risks / Trade-offs

- [External URL opening may be blocked on older Sailfish/Sailjail builds] -> Verify both exact URLs from a normal launcher start of the installed RPM under Sailjail with `Permissions=Location` only; if handoff fails, revisit the plan before changing scope or permissions.
- [Hardcoded version/changelog drifts from RPM spec] -> Document sync steps in README/packaging notes, compare displayed identity/newest highlights with the built RPM during final verification, and keep the release checklist updated.
- [`lupdate` rewrites `.ts` during build leaving dirty files or unfinished entries] -> Refresh both tracked catalogs (`harbour-solarcompass.ts` and `harbour-solarcompass-de.ts`), ensure zero `type="unfinished"` German entries, verify formal *Sie* register, and confirm a subsequent clean-tree build leaves both catalogs unchanged.
- [Privacy wording overclaims] -> Explicitly mention local `settings.ini` persistence, automatic startup GPS when no valid stored location exists, opt-in coordinate-free startup tracing, and device timezone assumption; compare against actual settings/trace code before merging.
- [Qt 5.6.3/QML compatibility] -> Use existing page patterns and properties; no newer Qt APIs.
