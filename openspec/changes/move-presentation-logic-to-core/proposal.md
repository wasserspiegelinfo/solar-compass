# Proposal

## Why

Issue #10 notes that the Sailfish views still contain domain math and display rules that future Android and iOS apps would otherwise duplicate: dial angle/sweep geometry, formatting rules, and relative-status selection now living in Sailfish C++/QML. Moving reusable presentation logic into the platform-neutral `solar-core` keeps platform views thin and makes the same rules testable once and reusable across platforms.

## What Changes

- Add a platform-neutral dial geometry API in `solar-core` for the day/night sky arc, light-window wedges, signed shortest sweeps, typed day-arc membership, and independently updated normalized sun/declination marker bearings; expose typed DTOs through the Sailfish FFI so QML performs only Canvas drawing, polar-to-pixel math, layout, colors, and localized labels.
- Add platform-neutral formatting rules to `solar-core`: degree rounding/sign rules, coordinate precision, local time-of-day parts, UTC-offset text, declination near-zero/direction classification, and needle heading normalization. Locale-dependent separators, 12h/24h clock rendering, and short dates remain in the platform adapter via `QLocale`.
- Move relative-status selection and schedule-event ordering from `apps/sailfish/src/solarstate.*` into `solar-core` behind typed FFI DTOs, preserving existing behavior and QML localized text composition/plurals.
- Make canonical token strings for core-owned enums single-source in Rust so C++/QML constants—and the resulting QML `appConstants` token map—cannot drift from a second hand-written table; keep localized strings in QML translations and keep Sailfish-only compass sensor/trust logic in the app.
- Update `solar-dial-presentation`, `relative-event-status`, and `cross-layer-identifiers` specs/design docs and add tests/checks that keep normalization, sweeps, duration decomposition, and display rounding out of QML.
- Out of scope: moving Sailfish-only sensor trust, live-session, startup, cover-window, settings, or navigation state into core; changing user-facing wording, layout, permissions, persistence keys, or platform locale behavior; Android/iOS implementations.

## Capabilities

### New Capabilities

- `platform-presentation-core`: platform-neutral solar-core APIs and typed FFI DTOs for dial geometry, formatting rules, relative-status selection/order, and canonical core enum tokens, with QML limited to drawing, layout, colors, and localization.

### Modified Capabilities

- `solar-dial-presentation`: dial arc/sweep/wedge/star-exclusion geometry comes from core DTOs; QML keeps only drawing and layout math while preserving existing visual behavior.
- `relative-event-status`: status selection and schedule ordering are computed by the shared core API behind typed FFI fields; QML remains responsible only for localized wording and plural assembly, with behavior unchanged.
- `cross-layer-identifiers`: canonical token mappings for core-owned enums and relative-status identifiers have one Rust source of truth exposed across FFI/C++/QML, with drift checks failing on mismatch.

## Impact

- `core/src/`: new `dial`, `relative`, and `format` modules (plus canonical token helpers) with Rust unit tests and no new dependencies beyond the existing core constraint list.
- `apps/sailfish/rust/src/lib.rs`, generated headers, and smoke tests: typed FFI DTOs/functions for dial geometry, relative status/events/windows, and formatting rules.
- `apps/sailfish/src/solarcontroller.*`, `solarstate.*`, `solarids.*`, `main.cpp`: consume core/FFI results, delegate token mappings, remove ported C++ logic, and preserve Q_PROPERTY/NOTIFY behavior.
- `apps/sailfish/qml/`: `CompassDial.qml`, `CompassPage.qml`, `SolarText.qml`, cover/location pages use precomputed geometry/rule fields and localized text helpers; no new translations required unless wording changes are discovered.
- `apps/sailfish/scripts/check-i18n.py`, Taskfile smoke steps, OpenSpec specs/design/tasks and architecture docs: guard the view/minimal-logic boundary and document the reusable APIs.
- No persisted data, wire settings keys, permissions, or network behavior changes; existing device UX and locale formatting must remain equivalent.
