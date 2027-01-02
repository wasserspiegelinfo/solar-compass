# Spec Delta

## ADDED Requirements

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
