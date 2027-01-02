# localization Specification

## Purpose

Make every user-facing string translatable in the shipped locales and format displayed dates, times, coordinates, and angles for the user's locale without changing stable wire or storage formats.

## Requirements

### Requirement: Translatable QML user-facing text
Text in QML that conveys labels, actions, headings, explanations, placeholders, dialog text, status or warning messages, or accessibility names SHALL be translatable through Qt translation calls (`qsTr`). Only non-prose data values, identifiers, URLs, and symbols MAY appear as literals.

#### Scenario: German UI fully translated
- **WHEN** the app runs with the German locale across the main dial, schedule, locations, startup flow, About page, and cover
- **THEN** all user-facing text and accessible names come from the German catalog with no English prose or `unfinished` entries

#### Scenario: Hard-coded prose rejected
- **WHEN** the translation check finds a QML text, title, description, label, placeholder, dialog, or accessible-name literal not wrapped in a translation call or an explicit data allowlist
- **THEN** the check fails and reports the file and line

### Requirement: Localized error and reason labels
All user-visible errors, warnings, availability reasons, and status conditions SHALL be rendered from typed identifiers through translated message mappings. Raw core/FFI diagnostic text and hard-coded C++ English user messages MUST NOT be displayed as UI text.

#### Scenario: Typed failure shows translated message
- **WHEN** location validation, duplicate saved-name handling, corrupt saved data, GPS/startup, day computation, or persistence fails
- **THEN** the UI shows a localized message selected by its typed classification rather than raw diagnostic text

#### Scenario: Unknown classification fallback
- **WHEN** the UI receives an unrecognized error or reason identifier
- **THEN** it shows a generic translated fallback without exposing raw diagnostic text

### Requirement: Plural-aware count messages
Any user-facing message whose wording depends on a count SHALL use Qt plural translation forms with the count passed to the translation call. The base catalog MUST contain the matching numerus-enabled source entry, and shipped translation catalogs MUST contain the required singular and plural forms with no unfinished entries.

#### Scenario: Search result count uses locale plural form
- **WHEN** city search returns one match or more than one match
- **THEN** the result count label uses the singular or plural wording of the current locale

#### Scenario: Plural catalog validation
- **WHEN** a plural translation lacks the required German numerus forms or contains an unfinished entry
- **THEN** the translation check fails

### Requirement: Locale-aware display formatting
The app SHALL format displayed dates, times, decimal coordinates, azimuths, elevations, and declination values for the active display locale, including localized date/time layout, decimal separators, time convention, and declination direction letters. Formatting MUST be presentation-only; FFI/wire ISO dates/times and numeric degree or offset values SHALL remain locale-independent.

#### Scenario: German display formatting
- **WHEN** the app runs in German and displays dates, times, coordinates, angles, or a nonzero declination
- **THEN** display strings use German locale formatting and localized east/west direction letters

#### Scenario: English display formatting
- **WHEN** the app runs in English and displays the same values
- **THEN** display strings use English locale formatting without altering stored or calculated values

#### Scenario: Wire values remain stable
- **WHEN** the display locale changes
- **THEN** FFI inputs, day keys, saved values, and persisted schema continue using ISO dates/times, integer minutes, and numeric degrees independent of locale

### Requirement: German catalog completeness and build stability
Both tracked catalogs SHALL cover every translatable QML and C++ source string. The German catalog MUST contain real German translations in the formal *Sie* register with zero unfinished or empty entries, including plural forms, and a clean build MUST not modify either tracked catalog.

#### Scenario: Complete German catalog
- **WHEN** the translation check compares source strings with the German catalog
- **THEN** every source message has a non-empty German translation with no unfinished marker and all plural forms present

#### Scenario: Clean build leaves catalogs unchanged
- **WHEN** both catalogs are refreshed and a clean Sailfish build is run
- **THEN** the build does not modify either tracked catalog

### Requirement: Offline translation verification
The repository SHALL provide an offline host-runnable check that verifies QML/C++ user-facing literals are translatable, German translations are complete and plural-formed, catalogs match source strings, and raw diagnostics are not bound to UI text. The check SHALL exit non-zero with file and line details on violations and MUST require neither network access nor the Sailfish SDK.

#### Scenario: Clean tree passes
- **WHEN** the translation check runs on a compliant tree
- **THEN** it exits successfully without network access or the Sailfish SDK

#### Scenario: Violations fail
- **WHEN** a fixture contains hard-coded UI prose, an unfinished or missing German translation, a missing plural form, or a source/catalog mismatch
- **THEN** the check exits non-zero and names the offending file and line or message

### Requirement: Translation update documentation
Project documentation SHALL describe how to add or change user-facing strings, refresh both catalogs with `lupdate`, fill real German formal *Sie* translations including plural forms, clear unfinished markers, run the translation check, and verify catalog stability with a clean build.

#### Scenario: Documented workflow
- **WHEN** a contributor reads the Sailfish documentation before changing UI strings
- **THEN** the documented steps name both catalogs, the translation check task, and the clean-build stability verification
