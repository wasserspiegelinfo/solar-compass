# startup-location-flow Specification

## Purpose
Define GPS-first startup behavior when no valid active location is stored, including the dedicated location flow, atomic completion, offline fallbacks, persistence, localized errors, and lifecycle handling.

## Requirements

### Requirement: Startup triggers GPS only without stored location
The app SHALL automatically enter the startup location flow only when no valid stored active location exists (first launch, missing/corrupt settings, or cleared selection). A valid stored active location MUST be used immediately, enter live mode, and MUST NOT be overridden by automatic startup GPS.

#### Scenario: First launch or invalid settings
- **WHEN** the app starts with no stored active location or with invalid/corrupt stored active data
- **THEN** it opens the dedicated startup location flow rather than showing main-dial Berlin calculations

#### Scenario: Stored active location exists
- **WHEN** the app starts with a valid stored active location
- **THEN** it loads that location immediately, shows the main screen/live mode, and does not automatically request GPS

#### Scenario: Stored Berlin is a real selection
- **WHEN** the app starts with a valid persisted Berlin active location
- **THEN** it loads Berlin immediately in live mode and does not automatically request GPS

### Requirement: Dedicated startup location flow
While no active location is selected, the app SHALL show a dedicated startup location flow instead of the main dial. The flow MUST include GPS progress/Cancel/error/Retry, offline city search, selection-only saved locations, and an explicit `Continue with Berlin` last-resort action. Berlin dial calculations MUST NOT be shown until the user chooses a location or continues with Berlin.

#### Scenario: Startup flow contents
- **WHEN** the dedicated startup location flow opens
- **THEN** it shows GPS locating state with Cancel, offline city search, saved locations, and a `Continue with Berlin` last-resort action, without showing Berlin dial calculations

#### Scenario: GPS success during startup
- **WHEN** startup GPS returns a valid fresh fix
- **THEN** the app persists `Current location` with the fix coordinates and device IANA time zone, exits the startup flow into live main mode, and updates the schedule for that location

#### Scenario: GPS failure with offline fallbacks
- **WHEN** startup GPS is denied, times out, is unavailable, or returns an error
- **THEN** the startup flow stays open with a localized actionable error and Retry, and the user can still use offline city search, saved locations, or Continue with Berlin

#### Scenario: Select city or saved location during startup
- **WHEN** the user chooses an offline city or saved location in the startup flow
- **THEN** the app persists the selection, exits the startup flow, and shows live main mode for that location and time zone

### Requirement: Startup completion is atomic
Startup location selection MUST validate and persist the choice before activating it. On a successful write, the app MUST adopt the final location, enter live mode from one exact current instant, issue exactly one day request for that `(location, date)`, and only then show the main screen. On a failed write, the startup flow MUST stay open with a localized error and no partial location, live-mode, day-request, or timer state.

#### Scenario: Successful completion transition
- **WHEN** GPS, city, saved, or Continue with Berlin persistence succeeds during startup
- **THEN** the app adopts the location, enters live mode, requests the final day once, and replaces the startup page with the main screen without exposing Berlin or stale state

#### Scenario: Failed write during startup
- **WHEN** persisting a startup location choice fails
- **THEN** the startup flow stays open with an actionable localized error, the previous in-memory startup state is unchanged, no day request or live timer starts, and relaunch still opens the startup flow

### Requirement: Berlin only as explicit last-resort fallback
Berlin (`52.52, 13.405`, `Europe/Berlin`) MUST be used as the default fallback only when the user explicitly chooses `Continue with Berlin` during the startup flow. A valid stored or explicitly selected Berlin remains a real selection. The app MUST NOT silently use Berlin calculations when an active location is missing, invalid, or a startup action fails.

#### Scenario: Continue with Berlin
- **WHEN** the user chooses Continue with Berlin in the startup flow
- **THEN** Berlin is persisted as active, the startup flow exits into live main mode, and the next launch uses stored Berlin immediately

#### Scenario: No silent Berlin fallback
- **WHEN** no active location is stored or a startup GPS/search/save action fails
- **THEN** the app keeps the startup flow open and does not calculate or display Berlin values unless the user explicitly chooses Continue with Berlin

### Requirement: Startup GPS ownership and lifecycle
The app SHALL automatically start startup GPS only when the startup flow is current and visible, the app is active, and no automatic startup attempt has started; it MUST mark the attempt before calling the provider. Backgrounding, Cancel, page exit, or selecting another location MUST cancel/invalidate the pending request and ignore late results. Returning to the app MUST keep the flow open with Retry and MUST NOT auto-request again until the user taps a GPS action.

#### Scenario: Background during startup GPS
- **WHEN** the app leaves the foreground while startup GPS is running and later resumes
- **THEN** the old GPS request is cancelled, no stale result is applied, and the flow shows Retry/fallback controls without automatically starting another GPS lookup

#### Scenario: Cancel, page exit, or superseding selection
- **WHEN** the user cancels, leaves the startup page, or selects a city, saved location, or Continue with Berlin while startup GPS is pending
- **THEN** the pending request is invalidated, its late callbacks are ignored, and no stale fix replaces the choice

#### Scenario: Retry startup GPS
- **WHEN** the user taps Retry/Use current location (GPS) in the startup flow
- **THEN** a fresh bounded GPS request starts with the existing permission/timeout/cancel handling and can complete into live main mode

### Requirement: Startup fallbacks preserve saved-list safety
During startup, saved locations MUST be selectable but not renamed, deleted, or saved until an active location exists. Missing or invalid active data MUST NOT hide a valid saved-locations list. Selecting a new active location MUST preserve corrupt saved-location bytes until an explicit reset, and actions that require an active location MUST be guarded while startup is unresolved.

#### Scenario: Corrupt active data with valid saved locations
- **WHEN** stored active data is corrupt or missing but saved-location JSON is valid
- **THEN** the startup flow lists the saved locations and allows selecting one without modifying saved data

#### Scenario: Startup saved-list edits are unavailable
- **WHEN** the startup flow is open with no active location
- **THEN** saved locations can only be selected; save, rename, and delete actions are not available and cannot write Berlin as active

### Requirement: Startup errors are localized and accessible
Startup GPS, validation, device time-zone, and persistence errors MUST be mapped to translated, actionable messages rather than raw provider text. GPS retry/Settings guidance and fallback controls MUST remain reachable, and city/saved result rows, buttons, and labels MUST be operable with accessibility and when the on-screen keyboard is open.

#### Scenario: Localized startup error
- **WHEN** startup GPS is denied, unavailable, times out, returns an invalid device time zone, or persistence fails
- **THEN** the startup page shows a translated actionable message with Retry or fallback controls and does not expose raw English guidance

#### Scenario: Accessible fallback rows
- **WHEN** the user navigates the startup page with accessibility or types in the search field with the keyboard open
- **THEN** city/saved rows and fallback buttons remain operable and reachable with clear accessible names

### Requirement: Existing manual location flow remains available
Once a location is active, the regular LocationsPage GPS, offline city search, saved locations, and persistence behaviors MUST continue to work as before. Startup flow state is session-only after a location has been selected/persisted.

#### Scenario: Manual GPS from LocationsPage after startup
- **WHEN** the user opens LocationsPage later and requests current location
- **THEN** the existing GPS lifecycle, persistence, and live/scrubbed location-change behavior remain unchanged

#### Scenario: Scrubbed location change into a skipped date
- **WHEN** the user later changes location while scrubbed to a local date skipped in the new time zone
- **THEN** the selected date/time stays visible, the typed skipped-date error is shown, and Reset to Now remains available

