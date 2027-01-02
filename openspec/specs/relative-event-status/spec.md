# relative-event-status Specification

## Purpose

Keep a human-friendly relative solar status visible on the main screen so users can tell what light event or window is happening now, coming next, or just ended for the selected place, date, and time.

## Requirements

### Requirement: Always-visible relative solar status
The main screen SHALL show a dedicated status row always populated while the main screen is visible, not only while scrubbing. It MUST show current/next/past status when the schedule is available and explicit loading/unavailable text otherwise, never empty on a resolved location, including live mode. The row MUST coexist with existing day loading/error labels and the Reset button without sharing their visibility conditions.

#### Scenario: Live app opens during a window
- **WHEN** the app opens or resumes in live mode with the selected instant inside an available golden-hour window
- **THEN** the status row is visible without user interaction and shows the localized current-window name such as “Morning golden hour” or “Evening golden hour”

#### Scenario: Status during loading or error
- **WHEN** the day schedule is loading or has failed and the main screen is visible
- **THEN** the status row remains visible alongside existing loading/error feedback and shows explicit localized loading or unavailable text instead of blank or stale relative text

### Requirement: Status selection from schedule instants
The app SHALL select the status using the selected location’s resolved UTC instant and available schedule boundaries: sunrise, sunset, solar noon, and each available light-window start/end. Selection MUST use half-open `[start, end)` window membership, with an active window taking precedence over other candidates.

#### Scenario: Inside an available window
- **WHEN** the selected instant is at or after a window start and before its end
- **THEN** the status selects that current window regardless of other upcoming boundaries

#### Scenario: Exact window boundaries
- **WHEN** the selected instant equals a window start or end
- **THEN** start selects that window as current and end treats the window as no longer current

#### Scenario: Nearest upcoming boundary
- **WHEN** no window is current and one or more available boundaries are strictly after the selected instant
- **THEN** the status selects the earliest such boundary, skipping unavailable or zero-length windows and including solar noon when it is next

### Requirement: Current-window wording
While the selected instant is inside an available window, the status SHALL show the localized morning/evening window name and the remaining time until the window ends, without a “Now:” prefix, in both live and scrubbed modes.

#### Scenario: Current window in live and scrubbed modes
- **WHEN** the selected instant is inside an available golden-hour window with 25 minutes remaining
- **THEN** the status shows “Evening golden hour ends in 25 minutes” in the active locale, with no prefix

#### Scenario: Current window less than a minute remaining
- **WHEN** the selected instant is inside an available window with less than one rounded minute remaining
- **THEN** the status shows the window name followed by “ends in less than a minute” without displaying “0 minutes”

### Requirement: Upcoming boundary wording
For an upcoming boundary the status SHALL name the event or window start and remaining duration, distinguishing a window start (“<window> in <duration>”) and an event (“<event> in <duration>”).

#### Scenario: Upcoming window and event
- **WHEN** no window is current and the selected instant is before an available evening blue window, before sunset, or before solar noon
- **THEN** the status shows “Evening blue hour in 5 hours”, “Sunset in 45 minutes”, or “Solar noon in 2 hours 15 minutes” respectively using localized names and duration units

### Requirement: Past boundary wording
When no boundary remains later on the selected day, the status SHALL name the most recent ended event or window and elapsed duration (“<event> <duration> ago”, “<window> ended <duration> ago”), using just-happened wording for an exact boundary instant.

#### Scenario: After the day’s last boundary
- **WHEN** the selected instant is after the last available boundary on the selected day
- **THEN** the status shows the most recent ended event or window with elapsed time such as “Sunset 35 minutes ago” or “Evening blue hour ended 35 minutes ago”

#### Scenario: Exact point boundary
- **WHEN** the selected instant equals an available event instant
- **THEN** the status uses the just-happened wording for that boundary rather than showing a misleading countdown or “0 minutes ago”

### Requirement: Human-friendly duration formatting
Durations SHALL be computed from the absolute time difference between the selected instant and the chosen boundary, rounded to the nearest minute, and displayed with plural-aware localized units. Durations under one hour SHALL use minutes; longer durations SHALL show hours and minutes, omitting zero minutes (for example “2 hours 15 minutes” or “5 hours”). A difference that rounds below one minute MUST use explicit “less than a minute” wording rather than “0 minutes”.

#### Scenario: Duration units and plurals
- **WHEN** a selected instant is 45 minutes before a boundary, 2 hours 15 minutes before another, and exactly 1 hour before another
- **THEN** the status renders “45 minutes”, “2 hours 15 minutes”, and “1 hour” in singular/plural-correct localized form, without seconds

#### Scenario: Sub-minute difference
- **WHEN** the selected instant differs from a boundary by less than one rounded minute
- **THEN** the status uses the localized “less than a minute” wording without displaying “0 minutes”

### Requirement: Live and scrubbing updates
The status MUST recompute whenever the selected minute, date, location, or live current time changes, and when a day schedule result arrives. It SHALL use the selected resolved UTC instant and schedule instants so DST gaps, overlaps, and fall-back hours produce the same relative result as the dial/sun display. Loading, day errors, and location/date invalidation MUST NOT leave a stale status from the previous schedule.

#### Scenario: Scrubbing updates status
- **WHEN** the user moves the time slider to a different minute while the schedule is available
- **THEN** the status updates immediately for the new selected instant without issuing a new day request

#### Scenario: Live minute refresh updates status
- **WHEN** live mode advances across a minute or a window boundary
- **THEN** the status updates to the new current/next/past state while remaining in live mode

#### Scenario: DST and invalidated schedule
- **WHEN** the selected time falls in a DST overlap or gap, or the location/date changes and the new day request is still loading
- **THEN** relative selection uses the resolved UTC instant and the row shows loading/unavailable instead of the prior location/date status

### Requirement: Unavailable and edge-case statuses
Polar day/night MUST be classified before normal boundary selection, including solar noon, when no light window is available and both sunrise and sunset report always above/below; status then shows clear typed polar wording. Other days with no usable boundaries MUST show unavailable/check-next-day wording; skipped dates MUST show skipped-date text; no second day computation is required.

#### Scenario: Polar day and polar night
- **WHEN** the active location and date have no available light window and both sunrise and sunset are unavailable as always above or always below, even if solar noon is available
- **THEN** the status states that the sun stays above or below the horizon all day instead of showing a solar-noon or event countdown

#### Scenario: Midnight-crossing window with no usable boundary
- **WHEN** the only light-window data is unavailable because it crosses local midnight and no other usable boundary exists
- **THEN** the status shows a localized unavailable/check-next-day message

#### Scenario: Skipped date
- **WHEN** the selected location/date is skipped in the location’s time zone and the day calculation reports a skipped date
- **THEN** the status shows the localized skipped-date message and no relative event text

### Requirement: Typed identifiers, localization, and accessibility
Status kinds, boundary kinds, event/window identities, and model fields SHALL use shared cross-layer identifiers rather than inline string literals. All user-facing status, event, window, duration, and unavailable text MUST be translated through QML helpers with complete English source and German formal *Sie* translations (including plural forms and zero `unfinished` entries). The status row SHALL expose an accessible description containing the same localized status text.

#### Scenario: German locale
- **WHEN** the app runs in German across current, upcoming, past, duration, and unavailable status states
- **THEN** all status text is German with correct singular/plural forms, formal *Sie* register, and no untranslated placeholders

#### Scenario: Shared identifiers and accessibility
- **WHEN** QML maps status/boundary identifiers or the status row is read by assistive technology
- **THEN** QML uses the shared constants and the accessible name reflects the localized status message

#### Scenario: Offline checks pass
- **WHEN** the offline identifier and translation checks run
- **THEN** they validate the new status constants, QML mappings, plurals, and German catalog without network or the Sailfish SDK
