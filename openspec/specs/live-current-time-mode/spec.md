# live-current-time-mode Specification

## Purpose
Define explicit live current-time mode for the Solar Compass main screen, including minute-boundary updates, reset controls, lifecycle behavior, and location changes.

## Requirements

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

### Requirement: Minute-boundary live refresh
While in live mode, the app SHALL refresh at each local minute boundary using the real current instant. The displayed time, sun position, and indicator MUST update, and the selected date and schedule MUST advance automatically when the location's local date changes at midnight.

#### Scenario: Minute advances while live
- **WHEN** the active location's local minute changes while live mode is active
- **THEN** the selected time, sun azimuth/elevation, and indicator update to the new current minute

#### Scenario: Midnight date rollover
- **WHEN** live mode crosses local midnight at the active location
- **THEN** the selected date advances and the sunrise/sunset/window schedule recomputes for the new local date

#### Scenario: DST overlap or gap in live mode
- **WHEN** live refresh occurs near a DST transition
- **THEN** calculations use the exact current instant/offset with typed occurrence metadata, preserving first/second occurrence during a fall-back overlap and showing the resolved time/offset notice only when the local wall time is ambiguous/adjusted, not during ordinary live minutes

#### Scenario: Early timer or queued tick after backgrounding
- **WHEN** a timer callback arrives before the location's next local minute boundary or was queued while the app was inactive
- **THEN** the app does not publish a duplicate/premature minute, ignores ticks while inactive, and on resume refreshes exactly once from the latest real epoch

### Requirement: Live lifecycle and location changes
The app SHALL pause the live timer while inactive/backgrounded and refresh immediately on resume if still live; a scrubbed session MUST remain scrubbed. Changing the active location while live MUST jump to the new location's current local date/time; changing location while scrubbed MUST preserve the scrubbed wall-clock date/time (and remain scrubbed).

#### Scenario: Background and resume while live
- **WHEN** the app is backgrounded in live mode and later resumed
- **THEN** it refreshes immediately to the current local date/time/schedule without stale timer updates while inactive

#### Scenario: Background and resume while scrubbed
- **WHEN** the app is backgrounded in scrubbed mode and later resumed
- **THEN** the scrubbed date/time and sun display remain unchanged

#### Scenario: Location change in live mode
- **WHEN** the user changes active location while live mode is active
- **THEN** the dial jumps to the new location's current local date/time and its schedule

#### Scenario: Location change in scrubbed mode
- **WHEN** the user changes active location while scrubbed
- **THEN** the selected local wall-clock date/time is preserved in the new time zone, the schedule recalculates once, and Reset to Now remains visible

#### Scenario: Scrubbed date skipped in new time zone
- **WHEN** changing location while scrubbed selects a local date that does not exist in the new time zone (for example Apia 2011-12-30)
- **THEN** the selected date/time stays visible, the schedule shows the typed unavailable/skipped-date error, and Reset to Now remains offered

### Requirement: Reset/Jump controls and live indicator
While live mode is active, the main screen MUST show a subtle `Live` indicator near the time. While scrubbed, it MUST show an inline `Reset to Now` button near the time instead; `Jump to Now` MUST remain in the pull-down menu as an alternate shortcut. Reset/Jump MUST use the exact current instant/offset and must not be treated as a manual scrub.

#### Scenario: Live indicator and hidden reset
- **WHEN** live mode is active
- **THEN** the `Live` status is visible as readable text/accessible label (not a dot alone) and the inline Reset to Now button is hidden

#### Scenario: Reset button and Jump to Now in scrubbed mode
- **WHEN** the app is scrubbed
- **THEN** the inline Reset to Now button is visible, the `Live` indicator is hidden, and `Jump to Now` in the pull-down menu performs the same reset behavior

#### Scenario: Reset resumes live tracking
- **WHEN** the user taps Reset to Now or chooses Jump to Now
- **THEN** the app moves to the active location's current local date/time using the exact current instant/offset and resumes live minute-boundary updates

