# Proposal

## Why

Issue #8 identifies that the app has QML translations but still leaks hard-coded
user-facing English text and scattered magic strings across the Rust FFI, C++
controller, and QML. Raw diagnostic messages, fixed number/date formats, and
stringly-typed status checks make the UI untranslatable, fragile to change, and
hard to keep consistent across layers.

## What Changes

- Make all user-facing text translatable through Sailfish/Qt translation
  mechanisms: QML strings via `qsTr`, C++ text via Qt translation calls, and
  typed error/reason identifiers mapped to localized messages instead of showing
  raw English engine/diagnostic text.
- Add plural-aware translation patterns (Qt numerus forms) and locale-aware
  display formatting for dates, times, coordinates, azimuths, elevations, and
  declination values, while keeping FFI/wire formats (ISO dates/times, numeric
  degrees) stable and locale-independent.
- Centralize stable identifiers behind typed enums/constants and mapping helpers
  across Rust core/FFI, C++ controller, and QML: error kinds, availability
  reasons, time-resolution/occurrence kinds, window IDs, compass indicator/
  reason/warning states, GPS/startup error kinds, saved-settings schema keys,
  trace event names, and theme/icon/color identifiers. Keep stable wire/FFI and
  persistence identifiers separate from user-facing localized labels.
- Keep English as the source language and German as the shipped translation;
  refresh both tracked catalogs (`harbour-solarcompass.ts` and `-de.ts`) and
  keep the German catalog complete with real German strings in the formal *Sie*
  register, plural forms, and no unfinished entries.
- Add automated checks that user-facing QML/C++ strings are translatable, no
  raw user-facing literals remain, catalogs are complete/consistent, and German
  translations cover all source strings including plural forms. Document the
  translation update and verification workflow.

## Capabilities

### New Capabilities

- `localization`: translatable user-facing UI and error/reason text, plural
  handling, locale-aware display formatting, German catalog completeness, and
  translation verification/documentation.
- `cross-layer-identifiers`: stable, centralized typed identifiers and
  constants across Rust/FFI, C++, and QML, separated from localized text and
  from persistence/wire formats.

### Modified Capabilities

- `cover-page`: the current/next light-window display times use locale-aware formatting instead of fixed `HH:MM` display strings, while keeping UTC-instant selection unchanged.

## Impact

- `core/` and `apps/sailfish/rust/`: keep existing typed enums and stable
  serialized/persistence identifiers; add or refine typed identifiers where
  user-facing classification is missing. Diagnostic messages remain non-UI
  English detail and are not displayed directly.
- `apps/sailfish/src/`: replace stringly-typed conversions/comparisons and
  hard-coded UI messages with shared identifier constants/mappings and Qt
  translations; add locale-aware formatting properties; centralize settings
  schema keys, trace events, and GPS/startup error classification.
- `apps/sailfish/qml/`: replace magic strings with shared constants/enums and
  map identifiers to `qsTr` labels; use controller-formatted locale strings for
  dates/times/coordinates and localized numerals.
- `apps/sailfish/translations/`, `apps/sailfish/harbour-solarcompass.pro`,
  Taskfiles, README/notes: catalog refresh, German translations, new
  translation-check task/script, and documented update workflow. No new
  permissions, network access, or runtime dependencies.
