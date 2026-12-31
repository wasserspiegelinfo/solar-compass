# Spec Delta

## Purpose

Provide a Sailfish cover/preview for Solar Compass that shows an at-a-glance solar snapshot for the active location and handles no-location, live, scrubbed, and unavailable states safely offline.

## ADDED Requirements

### Requirement: Cover is wired and packaged
The application window SHALL define `qml/cover/CoverPage.qml` as its Sailfish cover, and the QML file MUST be listed in the packaging `DISTFILES`. Minimizing the app MUST show the cover instead of `Default cover`.

#### Scenario: Minimized app shows cover
- **WHEN** the user minimizes Solar Compass on Sailfish
- **THEN** the cover area shows the Solar Compass cover content and the RPM contains the cover QML file

### Requirement: Cover snapshot content
When a location is resolved, the cover SHALL show the app name, active location name, selected local date and time, live or scrubbed state, and either the sun azimuth/elevation, a below-horizon indication, or an explicit loading/unavailable state.

#### Scenario: Resolved location cover
- **WHEN** the app is minimized with a resolved active location and sun data
- **THEN** the cover shows the location, date/time, live/selected state, and sun azimuth/elevation or below-horizon wording

#### Scenario: Loading or unavailable data
- **WHEN** the cover is shown while the day calculation is loading or unavailable
- **THEN** the cover shows an explicit loading/unavailable label rather than zero or stale sun values

### Requirement: No-location placeholder
When `startupLocationRequired` is true, the cover SHALL show a localized placeholder asking the user to choose a location and MUST NOT show Berlin defaults, zeros, or stale sun/window values.

#### Scenario: Minimized during startup flow
- **WHEN** the app is minimized before a valid startup location is selected
- **THEN** the cover shows the app name and “Choose a location” placeholder without solar values

### Requirement: Current or next light window
The cover SHALL show a current available photographic light window when the selected minute falls inside one, otherwise the next available window starting later that day, including its title and time information and color cue. Unavailable windows MUST be ignored; when none remain, the cover SHALL show an explicit no-light-window state.

#### Scenario: Inside a window
- **WHEN** the selected time is inside an available light window
- **THEN** the cover shows that window’s title and time range

#### Scenario: Before next window
- **WHEN** the selected time is before an available window
- **THEN** the cover shows the next available window’s title and start time

#### Scenario: No available windows
- **WHEN** no photographic windows are available for the selected day
- **THEN** the cover shows the explicit no-light-window state

### Requirement: Activation refresh for live snapshots
When the cover becomes active, the controller SHALL refresh the live current-time snapshot if startup is resolved and live mode is active; scrubbed state and unresolved startup MUST remain unchanged. The refresh MUST NOT start a background timer or KeepAlive job, and returning to the app MUST keep existing live resume behavior.

#### Scenario: Cover activates while live
- **WHEN** the cover becomes active while live mode is active and a location is resolved
- **THEN** the cover snapshot updates to the current local time/sun values for that location

#### Scenario: Cover activates while scrubbed
- **WHEN** the cover becomes active while the user has scrubbed to another time
- **THEN** the cover preserves the scrubbed date/time and does not switch to live mode

#### Scenario: No background timer dependency
- **WHEN** the cover remains active without user interaction
- **THEN** no KeepAlive job or new background timer is started, and no new Sailjail permission is requested

### Requirement: Cover reset action
The cover SHALL provide a `Jump to Now` reset action enabled only when a location is resolved and the app is scrubbed; activating it MUST reset to live/current time and update the cover. The action MUST be disabled or hidden while live or during unresolved startup.

#### Scenario: Reset from scrubbed cover
- **WHEN** the cover shows scrubbed time and the user triggers the cover action
- **THEN** the app resets to live/current time and the cover updates

#### Scenario: Action hidden in live mode
- **WHEN** the app is live or startup is unresolved
- **THEN** the reset cover action is not enabled

### Requirement: Cover localization and packaging
All new cover strings SHALL have real German translations with zero `unfinished` entries using formal *Sie* register, both tracked translation catalogs MUST remain stable after a clean build, and the cover MUST work offline with `Permissions=Location` only.

#### Scenario: German cover
- **WHEN** the app runs with German locale
- **THEN** the cover labels and placeholder are shown in German with no untranslated placeholders

#### Scenario: Offline permission set
- **WHEN** the built RPM is inspected
- **THEN** the packaged desktop keeps `Permissions=Location` only and the cover performs no network or persistence work
