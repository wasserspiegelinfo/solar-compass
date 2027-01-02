# Design

## Context

See `proposal.md` for motivation and the two new capability specs plus the
`cover-page` delta for required behavior. The current implementation has:

- QML strings wrapped in `qsTr` with per-file translation contexts and a complete
  German catalog, but also raw literals such as `"gap_shifted"`,
  `"crosses_midnight"`, `"morning_blue"`, theme icon URLs, and duplicate window
  color helpers.
- A C++ controller that converts FFI enums to snake_case strings with switch
  helpers, compares/emits those tokens to QML, stores raw English/FFI
  `error_message` strings in properties (`dayError`, `searchError`, `savedError`,
  `gpsError`, `startupError`) and binds several of them directly to QML text.
  C++ also contains English user messages for persistence failures, GPS errors,
  and saved-location guards.
- Fixed display formatting: `yyyy-MM-dd` dates, `HH:MM` times, `QString::number`
  style coordinate/angle formatting, and QML `toFixed(...)`.
- Hard-coded persistence keys, trace event names, and model-map field names.

Constraints: Sailfish target is Qt 5.6.3 (no newer Qt/QLocale APIs); host checks
run offline without Qt or the Sailfish SDK; FFI/wire formats (ISO dates/times,
numeric degrees/offsets, integer minutes) and the `settings.ini` schema/keys
must stay compatible; `lupdate` runs in the SDK build environment and catalogs
must be stable after a clean build; German uses formal *Sie* with zero
`unfinished` entries; no new permissions or dependencies.

## Goals / Non-Goals

**Goals:**
- One typed source of truth for stable identifiers, persistence/wire keys, trace
  events, and non-text UI resources across Rust/FFI, C++, and QML.
- All user-facing text localized through QML `qsTr` with typed error/reason
  classification; no raw diagnostics or English C++ prose shown to users.
- Locale-aware presentation formatting in C++ without changing wire/storage
  formats or parsing display text.
- Offline checks that catch untranslatable literals, incomplete/out-of-sync
  catalogs, missing plural forms, and identifier drift.
- Documented translation update and verification workflow.

**Non-Goals:**
- Adding new shipped languages beyond English source + German catalog.
- Changing FFI wire formats, solar calculations, saved-location JSON schema,
  settings keys, or existing `ErrorKind` token values.
- Translating Rust diagnostic `message` strings or adding C++-side UI message
  catalogs.
- Device-locale changing at runtime without restart; verification covers app
  restart in English/German.
- Release version bump/changelog changes unless separately requested.

## Decisions

### 1. Typed identifiers and one source of truth

- Keep the Rust core/FFI enums (`ErrorKind`, `AvailabilityReason`,
  `TimeResolutionKind`, `LocalOccurrence`, `WindowId`) and their stable
  snake_case token values. Add a typed `ErrorDetail` classification alongside
  `ErrorKind` (for example `None`, `EmptyName`, `DuplicateName`,
  `InvalidCoordinates`, `InvalidDate`, `Generic`) so ambiguous `InvalidInput`
  conditions that users see (such as duplicate saved name) are distinguishable
  without parsing messages. `CoreError`/FFI DTOs carry the detail; existing
  `ErrorKind` values and tests stay compatible.
- Add a Qt-free `apps/sailfish/src/solarids.h/.cpp` module that owns:
  - FFI-enum-to-stable-token mapping helpers returning non-Qt strings/tokens.
  - Named constants for saved-settings schema keys (`active/name`,
    `active/lat`, `active/lon`, `active/tz`, `saved_locations_json`,
    `settings.ini`), trace event names, and QML/model field names.
  - Stable GPS/startup/error-category tokens used by the controller QML
    properties.
  - Non-text UI resource constants: window colors, indicator/sun/dial colors
    that are shared, and theme icon URLs (`icon-m-edit`, `icon-m-delete`,
    `icon-cover-refresh`).
- Build one `QVariantMap` from `solarids` in `main.cpp` and expose it as the
  `appConstants` context property. QML compares statuses/window IDs and resolves
  colors/icons via `appConstants` instead of literal strings. QML mapping
  functions keep explicit fallbacks for unknown values. Keep model map field
  names unchanged in C++ (centralized in `solarids`) because QML `modelData`
  property access names are schema, not localized copy.
- Mapping switches enumerate all FFI enum variants; a host-compiled
  `apps/sailfish/rust/smoke/identifiers_smoke.cpp` (added to `task smoke`) links
  `solarids.cpp` against the generated FFI header, asserts the expected stable
  token values, and is compiled with `-Wswitch-enum -Werror=switch-enum` so new
  FFI variants cannot silently lose a mapping.

### 2. Localized messages: QML owns user-facing prose

- Remove user-facing English strings from the C++ controller. Controller
  properties expose stable typed identifiers/details and presence derived from a
  non-empty kind (for example `dayErrorKind`/`dayErrorDetail`,
  `savedErrorKind`/`savedErrorDetail`, `searchErrorKind`/`searchErrorDetail`,
  `gpsErrorKind`/`gpsErrorDetail`, `startupErrorKind`/`startupErrorDetail`).
  Raw diagnostic messages from FFI/C++ remain internal for tests/traces and are
  never bound to visible QML text.
- Centralize identifier-to-text mappings in one QML helper object (for example
  `qml/components/SolarText.qml`): availability reasons, window titles, compass
  warnings/status text, search/saved/day/GPS/startup error messages, count
  labels, and localized declination direction letters. All `qsTr` calls in this
  helper share one context; pages use explicit `qsTr` for their own labels.
  Error mappings select by kind + detail and include a generic localized
  fallback for unknown combinations.
- Persistence failures in C++ map to a typed `persist_failed` category; saved
  edit guards use typed `active_required`/`invalid_saved_data` categories. C++
  keeps diagnostics separate from the token/detail properties.
- Update QML bindings and visibility checks to use the kind/detail properties
  rather than raw message strings (`dayErrorKind === ""`,
  `savedErrorKind !== ""`, etc.). Existing German translations move/rename with
  their QML contexts via `lupdate`; provide real German formal *Sie* text,
  including the duplicate-name/invalid-input/persistence categories.

### 3. Plural handling

- Use Qt numerus translation calls (`qsTr("%n ...", "", count)`) in the shared
  QML helper for count-bearing labels. Add a search-result count label on the
  locations and startup search results using a source string whose English
  fallback remains grammatical with `%n` (for example `Results: %n`), while the
  German catalog supplies distinct singular/plural `<numerusform>` entries
  (for example `Ergebnis: %n` / `Ergebnisse: %n`). This avoids adding an English
  translation catalog while still exercising Qt plural forms.
- The translation check validates that every `%n` source message has
  `numerus="yes"` and the German catalog has the required non-empty plural
  forms with no unfinished markers.

### 4. Locale-aware display formatting without touching wire/storage formats

- Perform presentation formatting in `SolarController` with `QLocale` APIs
  available in Qt 5.6.3 and expose display properties/Q_INVOKABLE helpers:
  - Keep a private ISO date helper (`yyyy-MM-dd`) for FFI requests, day keys,
    and trace events; `dateText()` returns the locale-formatted display date.
    All internal uses switch to the ISO helper so display formatting never
    reaches day lookup/comparison.
  - Format displayed times (`timeText`, slider endpoint labels, sunrise/sunset/
    solar-noon/window/cover times, resolved DST time) from numeric minute or
    FFI ISO time values with locale short-time formatting. FFI DTOs and
    `solarstate` window selection continue using ISO values, minutes, and UTC
    epoch instant fields.
  - Add Q_INVOKABLE helpers for localized coordinate pairs, decimal angles/
    azimuths/elevations (localized decimal separator plus `°`), and signed
    elevation; replace QML `toFixed` usage. Declination magnitude uses the same
    angle helper and localized `E`/`W` text; rounded-zero suppression stays.
  - `resolvedOffsetText` remains a clear `UTC±HH:MM` display derived from the
    numeric offset; the FFI offset seconds value is unchanged.
- Never parse displayed localized strings. DatePicker still passes numeric
  year/month/day and initializes from a local-noon JS Date; cover selection
  keeps using `startEpochMs`/`endEpochMs`/`selectedEpochMs`.
- Use a single helper module/pattern in C++ for the formatting calls; Qt 5.6
  compatibility is checked by the SDK build. QML static checks reject
  `toFixed` display formatting and date-pattern formatting in UI code.

### 5. Offline translation and identifier checks

- Add `apps/sailfish/scripts/check-i18n.py` (Python 3 standard library, offline)
  and Taskfile targets (`apps/sailfish` and root forwarding) to:
  - Scan QML user-facing bindings/properties (`text`, `title`, `description`,
    `label`, `placeholderText`, `acceptText`, `Accessible.name`, dialog/menu
    text) and fail on literal prose not wrapped in `qsTr`/allowed data
    allowlist (package/version strings, URLs, numeric constants, data fields,
    `appConstants` lookups).
  - Verify QML has no inline status/reason/window/error identifier literals and
    no raw `image://theme/` URLs or duplicated window color hex literals; require
    `appConstants`/controller helpers instead.
  - Parse both `.ts` catalogs with `xml.etree.ElementTree`: base catalog contains
    every extracted QML source string; German catalog matches the same
    contexts/messages with non-empty translations, zero `unfinished`, and
    required `<numerusform>` entries for plural messages. Allow file/line
    movement; report offending files/messages.
  - Scan C++ controller/error paths for raw English user-facing bindings (for
    example assigning `error_message`/prose to QML-facing error properties) and
    verify stable keys/trace tokens use `solarids` constants.
  - Include a `--self-test` mode using temporary fixture files to prove each
    violation class fails and a compliant fixture passes; the Taskfile target
    runs both self-test and the repository check.
- Add `identifiers_smoke.cpp` to the host smoke task for token/mapping coverage.
  No network, Qt, or Sailfish SDK is required for these host checks.

### 6. Translation workflow documentation

- Update `apps/sailfish/README.md` and `notes/harbour-packaging.md` with the
  workflow: add user-facing strings with `qsTr` (plural with `%n`), keep
  non-text IDs in `solarids`/`appConstants`, run `lupdate` for both tracked
  catalogs in the SDK/Qt environment, fill German formal *Sie* translations and
  plural forms, remove `unfinished` markers, run `task i18n` (offline check +
  self-test), run a clean `task build` and confirm both catalogs stay unchanged,
  then verify English/German on device/cover sizes.

## Risks / Trade-offs

- [Locale-aware times/dates can widen labels or change 12/24-hour layouts] →
  use short locale formats, keep existing elide/wrap behavior, verify both
  locales on device including both cover sizes.
- [Qt 5.6.3 may not support some QLocale/QML overloads] → keep formatting in a
  small C++ helper using long-standing `QLocale::toString` overloads; verify
  with the SDK build before final acceptance.
- [Moving translations to shared QML contexts causes catalog churn] → refresh
  both catalogs with `lupdate`, fill/verify German entries, and run clean-build
  stability check.
- [Extending FFI error detail could drift from core/UI mappings] → preserve
  existing `ErrorKind`/token values; add host mapping smoke coverage and
  explicit unknown fallback.
- [Static i18n checks can false-positive on data strings] → keep a small
  explicit allowlist for data/identifiers with comments, and test the checker
  against fixtures; avoid broad suppression.
- [Removing raw error properties changes controller/QML contract] → update all
  QML pages and cover together, compile/link with the SDK build, and run host
  checks; keep diagnostics internal only.

## Migration Plan

- No data or wire migration: saved-location JSON schema/version, `settings.ini`
  keys, trace event names, FFI enum tokens/ISO/numeric fields, and existing
  `ErrorKind` values remain unchanged. Verify an existing `settings.ini`
  reloads unchanged on device.
- Update Rust core/FFI error detail + C++ controller + QML bindings together as
  one compiling change unit. Refresh catalogs, then run offline translation/
  identifier checks and a clean SDK build.
- Rollback is a normal revert; no persisted data is transformed, so reverting
  the code restores previous behavior without cleanup.
