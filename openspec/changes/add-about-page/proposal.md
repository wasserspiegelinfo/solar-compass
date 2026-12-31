# Proposal

## Why

Issue #9 asks for an in-app About page so users can learn what Solar Compass does,
its offline/True North and city-gazetteer limits, version/package identity, repository
and feedback links, changelog, attribution/license, and privacy behavior. Today there
is no About screen and the repository lacks an app-level MIT `LICENSE` file despite the
RPM declaring `License: MIT`.

## What Changes

- Add a Sailfish Silica `AboutPage.qml` reachable from the main screen PullDownMenu,
  with:
  - short description, offline/True North calculation note, and ~570-city gazetteer
    limitation (case folding only; accented names need accented queries);
  - app version/package identity (`0.1`, `harbour-solarcompass`);
  - links to the GitHub repository and GitHub Issues feedback (opened externally);
  - bundled highlights/changelog matching the RPM `%changelog`;
  - MIT attribution for Solar Compass plus the vendored solunatus 0.2.0 subset and
    embedded city database notice;
  - accurate privacy note: offline calculations, no network/telemetry or coordinate
    logging (opt-in startup tracing logs events without coordinates), automatic
    startup GPS only when no valid stored active location exists, GPS uses the
    device-configured IANA time zone, and active/saved locations are stored locally in
    `settings.ini` (not claimed to be unsaved).
- Keep `Permissions=Location` only; external links use `Qt.openUrlExternally`, which
  delegates to the browser/launcher and does not grant app network access. Verify on
  device.
- Add an app-local MIT `LICENSE` at `apps/sailfish/LICENSE` (the nested `sfdk` archive
  source directory) and package it alongside the existing `THIRD_PARTY_NOTICES.md` and
  `LICENSE-SOLUNATUS`.
- Add real German translations for all new strings and document version/changelog sync
  with the RPM spec.
- Reconcile the pending MVP `sun-compass-ui` menu requirement in place to include the
  fourth `About` action.

## Capabilities

### New Capabilities

- `about-page`: in-app About screen content, menu access, external links, version and
  changelog presentation, privacy disclosure, and license/attribution information.

### Modified Capabilities

- None in `openspec/specs/`; the pending MVP `sun-compass-ui` delta is reconciled in
  place to include the `About` menu entry.

## Impact

- Sailfish app only: new `qml/pages/AboutPage.qml`, `CompassPage.qml` menu item,
  `harbour-solarcompass.pro` `DISTFILES`, German translation catalog, RPM spec
  packaging/attribution, root `LICENSE`, README/packaging notes, and MVP `sun-compass-ui`
  spec delta.
- No Rust core, FFI, C++ controller, dependency, network permission, or settings-schema
  changes.
