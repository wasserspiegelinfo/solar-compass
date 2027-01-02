# about-page Specification

## Purpose
Provide an in-app About screen where users can understand Solar Compass, its offline limits, version and changelog, privacy behavior, source/feedback links, and license attribution.

## Requirements

### Requirement: About page access
The main screen's `PullDownMenu` SHALL include an `About` action that opens the About page, and Back navigation SHALL return to the main screen with the same active location. Scrubbed date/time MUST be preserved; live mode MUST remain live and show the current local date/time.

#### Scenario: Return from About while scrubbed
- **WHEN** the user opens About from a scrubbed main screen and navigates back
- **THEN** the main screen still shows the same active location, date, and selected time

#### Scenario: Return from About while live
- **WHEN** the user opens About while live mode is active and navigates back after time passes
- **THEN** the main screen remains live at the same active location and shows the current local date/time

### Requirement: App description and offline limits
The About page SHALL state that Solar Compass shows sun position and photographic light windows offline with azimuths relative to True North. It MUST state that city search covers about 570 embedded cities, uses case folding only (no accent folding), and GPS/saved locations cover arbitrary places.

#### Scenario: Limitations are visible
- **WHEN** the user opens the About page
- **THEN** the page shows the offline/True North note and the ~570-city gazetteer with the accent-folding limitation

### Requirement: Version and package identity
The About page SHALL display package identity `harbour-solarcompass 0.1-1`, matching RPM `Version: 0.1` and `Release: 1`. The displayed identity MUST stay in sync with the RPM spec and final verification MUST compare it with the built RPM.

#### Scenario: Version is shown
- **WHEN** the user opens the About page
- **THEN** the page shows package `harbour-solarcompass` and version/release `0.1-1`

### Requirement: External links
The About page SHALL provide actions opening the repository (`https://github.com/wasserspiegelinfo/solar-compass`) and feedback/issues (`https://github.com/wasserspiegelinfo/solar-compass/issues`) in the external browser. The app MUST keep `Permissions=Location` only and MUST NOT gain app network access for these links.

#### Scenario: Open repository link
- **WHEN** the user taps the repository action
- **THEN** the URL opens externally without adding an `Internet` Sailjail permission to the app

#### Scenario: Open feedback link
- **WHEN** the user taps the feedback/issues action
- **THEN** the GitHub Issues URL opens externally

### Requirement: Changelog and highlights
The About page SHALL show a changelog/highlights section whose newest entry matches the RPM `%changelog` for `0.1-1`. The changelog content MUST be updated together with the RPM changelog and spec version/release on releases and verified against the built RPM.

#### Scenario: Initial release highlights
- **WHEN** the user opens the About page for `0.1-1`
- **THEN** the changelog lists the initial MVP highlights for offline solar position, sunrise/sunset bearings, and golden/blue hour windows matching the RPM changelog

### Requirement: License and attribution
The About page SHALL state that Solar Compass is MIT licensed and MUST attribute the vendored solunatus 0.2.0 subset (MIT, Copyright 2025 Michael A. McLarney) and the embedded city database extracted from solunatus. The app directory `apps/sailfish/` SHALL contain an MIT `LICENSE`, and the newly built RPM MUST package `LICENSE`, `THIRD_PARTY_NOTICES.md`, and `LICENSE-SOLUNATUS`.

#### Scenario: Attribution content
- **WHEN** the user opens the About page
- **THEN** app MIT licensing, the solunatus 0.2.0 MIT notice, and the city-database notice are shown

#### Scenario: Packaged license files
- **WHEN** the newly built RPM is inspected
- **THEN** `/usr/share/harbour-solarcompass/` contains the app `LICENSE`, `THIRD_PARTY_NOTICES.md`, and `LICENSE-SOLUNATUS`, copied from files in the `apps/sailfish/` archive source

### Requirement: Privacy disclosure
The About page SHALL state that calculations are offline with no network, telemetry, or coordinate logging (opt-in startup tracing records events without coordinates); startup may request a GPS fix automatically when no valid stored active location exists; GPS uses the device-configured IANA time zone; and active/saved locations persist locally in `settings.ini`. It MUST NOT claim locations are memory-only.

#### Scenario: Accurate location privacy wording
- **WHEN** the user opens the About page
- **THEN** the privacy note discloses local settings storage, automatic startup GPS when no valid stored location exists, coordinate-free opt-in tracing, and the device-timezone assumption

### Requirement: German localization
All new About page and menu strings SHALL have real German translations in the German catalog with zero `unfinished` entries using formal *Sie* register. Both tracked catalogs (`harbour-solarcompass.ts` and `harbour-solarcompass-de.ts`) MUST be refreshed so a final clean build leaves them unchanged, and the new QML file MUST be listed in `DISTFILES`.

#### Scenario: German locale
- **WHEN** the app runs with German locale
- **THEN** the About action and all About page text are shown in German, with no untranslated placeholders

#### Scenario: Catalogs stable after build
- **WHEN** both tracked catalogs are refreshed and a clean-tree build is run
- **THEN** the build does not modify either catalog and the German catalog has zero `unfinished` entries

### Requirement: Compass and declination disclosure
The About page SHALL explain that the magnetic compass needle and tilt guidance use local device sensors only, that solar azimuths remain relative to True North, and that magnetic declination uses offline WMM2025 for the active location and current real instant over `[2025-01-01, 2030-01-01)` UTC. It MUST state that physical True North alignment is only guaranteed when the active location represents the phone's actual location; remote/saved planning locations provide estimate-only declination.

#### Scenario: Compass scope is visible
- **WHEN** the user opens the About page
- **THEN** the page explains the local-only magnetic compass/tilt sensors, the True North solar reference, the WMM2025 declination scope and UTC validity interval, and the remote-location alignment limitation

### Requirement: Sensor privacy disclosure
The About page SHALL state that compass and tilt sensor readings are processed on-device only and are not persisted, logged, or transmitted, and that opt-in tracing may record sensor lifecycle events without headings, coordinates, or declination.

#### Scenario: Sensor privacy wording
- **WHEN** the user opens the About page
- **THEN** the privacy note states that compass/tilt readings stay local, are not stored or logged, and any opt-in trace omits headings, coordinates, and declination

### Requirement: WMM2025 attribution
Both `core/THIRD_PARTY_NOTICES.md` and the packaged `apps/sailfish/THIRD_PARTY_NOTICES.md` SHALL include the WMM2025 source and validity attribution, and the About page SHALL attribute the declination model.

#### Scenario: WMM2025 attribution
- **WHEN** the core and packaged notices are inspected and the About page is opened
- **THEN** both notices and the About attribution include the WMM2025 source/validity note and the packaged notice matches the app notice source
