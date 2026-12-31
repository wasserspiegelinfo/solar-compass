# Spec Delta

## Purpose

Define the Sailfish OS main screen that visualizes sun direction and photographic light windows at the active location and lets the user scrub time and change the planning date.

## ADDED Requirements

### Requirement: Main screen header and menu
The main screen SHALL show a `PageHeader` titled `Solar Compass` with a description containing the active location name, coordinates, selected date, and visible IANA time zone. A `PullDownMenu` in a `SilicaFlickable` MUST offer `Select location`, `Switch date`, `Jump to Now`, and `About`.

#### Scenario: Initial screen content
- **WHEN** the main screen opens with a valid active location and date
- **THEN** the header shows the location name, latitude/longitude, selected date, and local time zone, and the pull-down menu offers the four actions

#### Scenario: Jump to now
- **WHEN** the user chooses `Jump to Now`
- **THEN** the selected date and time slider move to the current local date and minute at the active location, calculations use the exact current instant/offset even during a DST overlap, and the programmatic slider update does not trigger manual-scrub resolution

### Requirement: Compass dial with hour arcs and sun indicator
The main screen SHALL display a compass dial with cardinal ticks at True North, East, South, and West. The dial MUST show colored arc wedges for morning blue hour, morning golden hour, evening golden hour, and evening blue hour between each window's start and end azimuths, plus a radial indicator for the sun's azimuth at the selected time. Geometry MUST use the correct Canvas angle origin (0 radian is East) and repaint on data, geometry, or theme changes.

#### Scenario: Normal day dial
- **WHEN** the selected date has all four photographic windows
- **THEN** four distinct colored wedges span their respective start-to-end azimuths and a radial sun indicator points to the sun's azimuth for the selected time

#### Scenario: Sun below horizon
- **WHEN** the selected time has the sun below the horizon
- **THEN** the dial still shows the sun's azimuth and clearly distinguishes that the sun is below the horizon

#### Scenario: Missing window
- **WHEN** a photographic window does not occur on the selected date
- **THEN** its wedge is omitted and the remaining wedges and sun indicator are still rendered correctly

#### Scenario: Azimuth wrap and reversed movement
- **WHEN** the selected time moves the sun azimuth across `0°/360°` or from evening back to morning, or the Canvas is resized/themed
- **THEN** the canvas clears and repaints at the correct direction without taking the long way around, crashing on zero size, or leaving stale pixels

#### Scenario: Southern-hemisphere counterclockwise wedge
- **WHEN** a window's end azimuth is slightly less than its start azimuth (e.g. a 7.5° counterclockwise southern-hemisphere arc)
- **THEN** the dial draws the short signed counterclockwise wedge rather than wrapping nearly 360° around the dial

### Requirement: Digital azimuth and elevation readout
The compass center SHALL show the selected time's sun azimuth and signed geometric elevation in degrees, with one decimal place and degree symbols. The readout MUST update together with the sun indicator when the selected time, date, or location changes.

#### Scenario: Readout matches selected time
- **WHEN** the selected time changes
- **THEN** the center readout and radial sun indicator update to the values for that local time at the active location

### Requirement: Time scrubbing
The main screen SHALL provide a slider covering `00:00` through `23:59` at one-minute granularity in the active location's local time. Moving it MUST update the sun indicator and azimuth/elevation readout without recomputing unrelated location data or letting a late day calculation overwrite the newly scrubbed minute.

#### Scenario: Scrub across the day
- **WHEN** the user drags the slider to a new minute
- **THEN** the displayed time, sun azimuth, sun elevation, and indicator update to that minute on the selected date

#### Scenario: Decorative schedule does not change while scrubbing
- **WHEN** the user moves the slider on the same date
- **THEN** the sunrise/sunset and hour-window schedule remains unchanged because it depends on date and location only

#### Scenario: Late day calculation keeps latest minute
- **WHEN** a day calculation started before the user moved the slider completes afterward
- **THEN** the schedule is updated but the sun indicator/readout still use the latest selected minute

### Requirement: Date selection
The main screen SHALL let the user switch the planning date through the `Switch date` action using a Silica date picker reading year/month/day components without accidental device-time-zone conversion. Changing the date MUST clear any preserved `Jump to Now` instant, recalculate solar events, hour windows, and the selected time's sun position while keeping the selected wall-clock time.

#### Scenario: Switch to tomorrow
- **WHEN** the user selects a different date via `Switch date`
- **THEN** the header date, schedule times, hour arcs, and sun readout update for the new date at the same selected local time, and any preserved exact instant is cleared

### Requirement: DST gap and overlap feedback
The UI MUST keep calculations consistent with the resolved instant and MUST surface when the selected wall-clock time is ambiguous or does not exist.

#### Scenario: Selected skipped wall-clock time
- **WHEN** the selected local time falls in a DST spring-forward gap
- **THEN** the slider remains on the requested minute, the UI shows the adjusted resolved time and UTC offset used for calculations, and it says the wall clock time does not exist rather than silently showing a mismatched sun position

#### Scenario: Manual scrubbing during a DST overlap
- **WHEN** the user manually scrubs the slider to an ambiguous local time that occurs twice
- **THEN** manual selection uses the earliest occurrence deterministically, the UI says the time occurs twice and shows the first occurrence plus its UTC offset (not a nonexistent-time warning), and any preserved "Jump to Now" exact instant is cleared

#### Scenario: Jump to Now preserved offset in DST overlap
- **WHEN** "Jump to Now" lands in the second occurrence of an ambiguous local time
- **THEN** calculations keep the supplied instant/offset and the UI shows the current instant with its preserved UTC offset

### Requirement: Schedule summary
The main screen SHALL show sunrise, sunset, and the four photographic windows as a readable schedule in the active location's local time. Sunrise and sunset MUST show both local time and azimuth (for example `07:42 · 128.3°`); available windows MUST show start/end times and start/end azimuths; unavailable items MUST state why they are unavailable rather than showing blank or zero values.

#### Scenario: Complete schedule
- **WHEN** all events are available for the selected date
- **THEN** the schedule lists sunrise and sunset with local time and bearing, plus morning blue, morning golden, evening golden, and evening blue windows with local time ranges and azimuth ranges

#### Scenario: Unavailable event or window
- **WHEN** an event or window is unavailable for the selected date
- **THEN** its schedule row shows the explicit reason label and other rows remain accurate

### Requirement: True North footer and offline indication
The main screen SHALL show a footer note stating that azimuths are relative to True North. It MUST NOT present a magnetic-north toggle in this MVP.

#### Scenario: Footer is visible
- **WHEN** the main screen is displayed
- **THEN** the footer identifies True North as the azimuth reference and no magnetic-north control is shown

### Requirement: Independent loading and error states
GPS lookup, city search, and day calculation MUST have independent loading/error state so one operation's late result or failure cannot overwrite another operation's newer state. During GPS lookup, Cancel MUST remain enabled and selecting a city or saved location MUST cancel the GPS request and proceed with the selection.

#### Scenario: GPS lookup in progress
- **WHEN** a GPS lookup is running
- **THEN** the UI indicates GPS progress, keeps Cancel enabled, and keeps valid current calculations visible until completion or timeout

#### Scenario: Selecting location while GPS is busy
- **WHEN** the user selects a city or saved location while GPS is still running
- **THEN** GPS is cancelled, its stale result cannot override the selection, and the chosen location becomes active

#### Scenario: Late search or day result
- **WHEN** a city search or day calculation completes after a newer query, date, or location was requested
- **THEN** the stale result is discarded and only the newest state is shown

#### Scenario: Location lookup failure
- **WHEN** a location lookup fails
- **THEN** the error is shown without replacing the previous valid location and its calculations with zeros or stale new-location values
