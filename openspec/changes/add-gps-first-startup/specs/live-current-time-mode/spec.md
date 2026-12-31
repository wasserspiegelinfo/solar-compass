# Spec Delta

## MODIFIED Requirements

### Requirement: Explicit live and scrubbed modes
The app SHALL maintain an explicit live/current-time mode as a distinct state. A start with a valid stored active location or a completed startup location selection MUST enter live mode; while startup location flow is unresolved, the main dial and live mode MUST NOT start. Any manual slider movement or date selection MUST exit live mode immediately, remaining scrubbed even if the displayed date/time later matches current time. Only Reset to Now or Jump to Now MUST return to live mode.

#### Scenario: Fresh launch is live
- **WHEN** the app starts with a valid stored active location or completes startup location selection
- **THEN** live mode is active and the selected date/time follows the active location's current local time

#### Scenario: Startup flow delays live mode
- **WHEN** the app starts without a valid stored active location
- **THEN** the dedicated startup location flow is shown and the main dial/live mode does not start until the user selects a location or continues with Berlin

#### Scenario: Manual scrub exits live mode
- **WHEN** the user moves the time slider or picks another date
- **THEN** the app enters scrubbed mode, stops live tracking, and shows the Reset to Now button

#### Scenario: Manual edit at the current value still exits live mode
- **WHEN** the user manually interacts with the slider or accepts the date picker without changing the displayed current minute/date
- **THEN** the app still exits live mode, clears any explicit instant (re-resolving wall time at the same minute), recalculates the sun, and shows Reset to Now rather than treating it as a programmatic update

#### Scenario: Scrubbing back to now stays scrubbed
- **WHEN** the user manually selects the current date and minute while in scrubbed mode
- **THEN** the app remains in scrubbed mode with Reset to Now visible until the user explicitly resets/jumps to now
