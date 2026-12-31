# Spec Delta

## Purpose

Provide an in-app About screen where users can understand Solar Compass, its offline limits, version and changelog, privacy behavior, source/feedback links, and license attribution.

## ADDED Requirements

### Requirement: About page access
The main screen's `PullDownMenu` SHALL include an `About` action that opens the About page, and Back navigation SHALL return to the main screen without disturbing the selected location, date, or time.

#### Scenario: Open and return from About
- **WHEN** the user chooses `About` from the main screen pull-down menu
- **THEN** the About page opens, and navigating back returns to the main screen with the same active location, date, and selected time

### Requirement: App description and offline limits
The About page SHALL state that Solar Compass shows sun position and photographic light windows offline with azimuths relative to True North. It MUST state that city search covers about 570 embedded cities, uses case folding only (no accent folding), and GPS/saved locations cover arbitrary places.

#### Scenario: Limitations are visible
- **WHEN** the user opens the About page
- **THEN** the page shows the offline/True North note and the ~570-city gazetteer with the accent-folding limitation

### Requirement: Version and package identity
The About page SHALL display the app version `0.1` and package identity `harbour-solarcompass`. The displayed version MUST be kept in sync with the RPM spec `Version` and documented in the release/upkeep notes.

#### Scenario: Version is shown
- **WHEN** the user opens the About page
- **THEN** the page shows version `0.1` and package name `harbour-solarcompass`

### Requirement: External links
The About page SHALL provide actions opening the repository (`https://github.com/wasserspiegelinfo/solar-compass`) and feedback/issues (`https://github.com/wasserspiegelinfo/solar-compass/issues`) in the external browser. The app MUST keep `Permissions=Location` only and MUST NOT gain app network access for these links.

#### Scenario: Open repository link
- **WHEN** the user taps the repository action
- **THEN** the URL opens externally without adding an `Internet` Sailjail permission to the app

#### Scenario: Open feedback link
- **WHEN** the user taps the feedback/issues action
- **THEN** the GitHub Issues URL opens externally

### Requirement: Changelog and highlights
The About page SHALL show a changelog/highlights section whose newest entry matches the RPM `%changelog` for version `0.1`. The changelog content MUST be updated together with the RPM changelog and spec version on releases.

#### Scenario: Initial release highlights
- **WHEN** the user opens the About page for version `0.1`
- **THEN** the changelog lists the initial MVP highlights for offline solar position, sunrise/sunset bearings, and golden/blue hour windows

### Requirement: License and attribution
The About page SHALL state that Solar Compass is MIT licensed and MUST attribute the vendored solunatus 0.2.0 subset (MIT, Copyright 2025 Michael A. McLarney) and the embedded city database extracted from solunatus. The repository SHALL contain an app-level MIT `LICENSE`, and the RPM MUST package `LICENSE`, `THIRD_PARTY_NOTICES.md`, and `LICENSE-SOLUNATUS`.

#### Scenario: Attribution content
- **WHEN** the user opens the About page
- **THEN** app MIT licensing, the solunatus 0.2.0 MIT notice, and the city-database notice are shown

#### Scenario: Packaged license files
- **WHEN** the built RPM is inspected
- **THEN** `/usr/share/harbour-solarcompass/` contains the app `LICENSE`, `THIRD_PARTY_NOTICES.md`, and `LICENSE-SOLUNATUS`

### Requirement: Privacy disclosure
The About page SHALL state that calculations are offline with no network, logging, or telemetry; that GPS uses the device-configured IANA time zone (which the user may need to correct in Sailfish Settings); and that active and saved locations are stored locally in the app's `settings.ini`. The privacy text MUST NOT claim that locations are never saved.

#### Scenario: Accurate location privacy wording
- **WHEN** the user opens the About page
- **THEN** the privacy note discloses local settings storage and the device-timezone assumption without claiming location is memory-only

### Requirement: German localization
All new About page and menu strings SHALL have real German translations in the German catalog with zero `unfinished` entries, and the new QML file MUST be listed in the packaging `DISTFILES`.

#### Scenario: German locale
- **WHEN** the app runs with German locale
- **THEN** the About action and all About page text are shown in German, with no untranslated placeholders
