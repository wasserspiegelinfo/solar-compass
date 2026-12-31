# Spec Delta

## Purpose

Define how the app obtains, searches, saves, selects, and persists photograph locations and their time zones while remaining fully offline for search and calculation.

## ADDED Requirements

### Requirement: Device GPS location
The system SHALL let the user request their current device location with a bounded single-shot lookup. It MUST adopt only a valid, fresh fix with valid coordinates and timestamp, discard stale/clock-skewed results, cancel cleanly when leaving the flow, and keep the UI responsive with explicit loading, timeout, cancel, and permission-error states.

#### Scenario: Successful GPS fix
- **WHEN** the user requests the current location and the device returns a valid fresh position fix
- **THEN** the app selects a location with the fix's latitude and longitude, a clear label, and the device's current IANA time zone, and refreshes solar calculations for it

#### Scenario: Stale fix, clock skew, or early provider timeout
- **WHEN** the provider returns stale data, invalid coordinates/timestamp, a timestamp more than a small skew in the future, or reports a timeout before the app deadline
- **THEN** stale/skewed/invalid fixes are rejected and the app retries with bounded backoff (~500 ms) within the remaining ~15 s deadline instead of spinning or hanging

#### Scenario: Permission denied or lookup timeout
- **WHEN** the user denies location permission or no valid fix arrives before the deadline
- **THEN** the app stops loading, shows a clear error with retry/Settings guidance, cancels/cleans up the request, and keeps the previously selected location and calculations intact

#### Scenario: Repeated GPS request or flow exit
- **WHEN** the user requests the current location again, leaves the location page, or the app is backgrounded
- **THEN** the app cancels the old source/timer, discards stale callbacks from earlier requests, and uses only the newest lookup outcome

#### Scenario: GPS time-zone assumption
- **WHEN** a GPS location is selected
- **THEN** the active location uses and displays the device's configured IANA time zone (`UTC`/`Etc/UTC` accepted; empty, fixed-offset, `Factory`, or unrecognized IDs rejected without replacing the previous valid selection); the MVP assumption is documented and coordinates are not logged

### Requirement: Offline city search
The system SHALL let the user search for locations using the embedded city database without network access. Search MUST match case-insensitively (case folding only, no accent folding) against formatted `Name, State, Country` / `Name, Country` text, return context to distinguish duplicate names, and return no results for trimmed empty queries.

#### Scenario: Search matches city name
- **WHEN** the user types a non-empty city name fragment
- **THEN** matching cities are listed offline with name, country, and state where available, in deterministic order: exact/prefix matches first, then by `(name, country, state)`

#### Scenario: Multi-token and non-ASCII queries
- **WHEN** the query contains state/country tokens such as `Portland, OR` or accented characters such as `Zürich`
- **THEN** matching uses the formatted string and case folding; accent-less `Zurich` does not match `Zürich`, and this limitation is documented

#### Scenario: Duplicate city names
- **WHEN** a query matches multiple cities with the same name (for example the two Portland records)
- **THEN** each result is distinguishable by its country/state context and selecting one provides the correct coordinates and time zone

#### Scenario: Selecting a city result
- **WHEN** the user selects a city from the search results
- **THEN** the app makes it the active location with the city's coordinates and IANA time zone and refreshes the solar display

#### Scenario: Empty or no-match query
- **WHEN** the search input is empty/whitespace or matches no city
- **THEN** the app shows an explicit empty state and does not fall back to network search

### Requirement: Saved locations
The system SHALL let the user save the active location with a user-provided unique name, rename it, and delete it. Location names MUST be trimmed/canonicalized on construction and validated as unique case-insensitively after trimming. Saved locations MUST persist across app restarts with latitude, longitude, and IANA time zone.

#### Scenario: Save a photopoint
- **WHEN** the user saves the active location with a non-empty name not already used by another saved location
- **THEN** the location appears in the saved list with its name, coordinates, and time zone and survives an app restart

#### Scenario: Reject invalid or duplicate saved location
- **WHEN** the user attempts to save/rename with an empty name, a case-insensitive duplicate name, or invalid coordinates
- **THEN** the app reports the validation problem and leaves the saved list and persisted data unchanged

#### Scenario: Rename a saved location
- **WHEN** the user renames a saved location, including the currently active saved location, with a valid unique name
- **THEN** the new name is persisted, the active header updates if it was active, and the rename survives restart

#### Scenario: Delete a saved location
- **WHEN** the user deletes a saved location
- **THEN** it is removed from the saved list and persisted storage; if it was active, the current location remains valid as an unsaved active location with its coordinates and time zone

### Requirement: Active location and persistence safety
The app SHALL maintain one active location (display name, latitude, longitude, IANA time zone) shown in the main screen header, persisted separately from saved-location JSON, and restored after restart; when missing or invalid, startup obtains an explicit location or last-resort Berlin choice through the startup location flow.

#### Scenario: Switching active location
- **WHEN** the user selects a GPS, city, or saved location
- **THEN** the header, date/time interpretation, sun position, hour windows, and sunrise/sunset bearings all update to the new location and its time zone

#### Scenario: Missing or invalid stored active location
- **WHEN** the persisted active location is missing, has malformed/non-numeric coordinates, or fails validation on startup
- **THEN** the app opens the startup location flow without silently treating malformed coordinates as `0.0`, crashing, displaying stale numeric data, or calculating a silent Berlin fallback; Berlin is used only when the user explicitly chooses Continue with Berlin

#### Scenario: Corrupt saved-location payload
- **WHEN** stored saved-location JSON fails validation or has an unsupported version
- **THEN** the app rejects the whole payload with an explicit error, exposes no partial saved list, keeps active-location keys independent so switching locations does not overwrite corrupt saved bytes, and requires an explicit confirmed save/reset before replacing corrupt bytes

#### Scenario: Failed write preserves state
- **WHEN** persisting a save, rename, delete, or active-location change fails
- **THEN** the app reports the failure and retains the previous valid in-memory state; all affected active/saved keys are committed together atomically (temp INI + rename) so restart cannot see a half-applied rename/selection

#### Scenario: Selection write failure keeps picker open
- **WHEN** selecting a city or saved location fails to persist
- **THEN** the location picker reports the error and stays open instead of popping back to the main screen with an unapplied selection
