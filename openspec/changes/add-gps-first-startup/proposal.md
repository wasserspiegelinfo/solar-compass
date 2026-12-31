# Proposal

## Why

Issue #4 asks new users to get their current location automatically instead of
silently starting with Berlin. Today `initialize()` falls back to Berlin when no
valid active location is stored, and GPS is only available as a manual action on
LocationsPage. Users should get GPS-first startup with explicit offline search/
saved/Berlin fallback while preserving existing stored-location behavior.

## What Changes

- Detect whether startup has a valid stored active location. If yes, keep current
  behavior (load it immediately, enter live mode, no automatic GPS).
- If no valid stored location exists (first launch, missing/corrupt settings,
  cleared selection), show a dedicated startup location flow instead of main-dial
  Berlin calculations:
  - automatically request GPS only when the startup page is visible and the app is
    active, with bounded progress/Cancel/errors/Retry; cancel pending GPS on
    background, page exit, or when another location choice supersedes it, and do
    not automatically re-request on resume;
  - keep offline city search and saved locations (selection-only during startup)
    available as fallbacks;
  - on GPS success persist `Current location` (coordinates + device IANA zone),
    enter live current-time mode, and show the main screen;
  - if GPS is denied/times out/is unavailable, keep the startup flow open with
    localized actionable errors, Retry, search, saved locations, and an explicit
    last-resort `Continue with Berlin` action;
  - choosing `Continue with Berlin` persists Berlin as the active location so
    future launches use it without auto-GPS;
  - startup completion is one atomic transition: a failed write leaves the flow
    open with the error and no partial selection, live mode, day request, or timer;
    a successful write enters live mode and issues exactly one day request before
    the main screen is shown.
- Keep Berlin only as the explicit default fallback: stored or explicitly selected
  Berlin remains a real selection; the app never silently uses Berlin calculations
  when an active location is missing/invalid or a startup action fails.
- Preserve existing manual LocationsPage GPS/search/saved flow, location-local
  time zone display, validation, and atomic persistence behavior.
- Add host-testable startup state transitions, a controller instrumentation seam
  for wiring checks, and device verification; new UI/error strings translated to
  German with accessible controls.

Out of scope: online reverse geocoding/city-name lookup for GPS, changing
saved-location schema, live-mode timer semantics (already archived), and the
other follow-up issues (#6/#7/#8/#9/#10/#11).

## Capabilities

### New Capabilities

- `startup-location-flow`: startup detection of stored location, GPS-first
  dedicated location flow, atomic completion, fallbacks, persistence, localized
  errors, and lifecycle behavior.

### Modified Capabilities

- `live-current-time-mode`: fresh-start live mode is gated on a valid stored
  active location or completed startup selection; while the startup location flow
  is unresolved the main dial/live mode does not start. Stored or explicitly
  selected Berlin still enters live mode normally.
- Pending MVP `location-management` delta is reconciled in place so missing or
  invalid stored active location opens the startup flow instead of silently
  falling back to Berlin.

## Impact

- Sailfish controller/QML (`solarcontroller.*`, `solarstate.*`, new startup
  location page, main QML initial-page routing, `harbour-solarcompass.pro`,
  German translations, packaging notes).
- OpenSpec: new `startup-location-flow` delta plus `live-current-time-mode`
  MODIFIED requirement delta and pending MVP `location-management` reconciliation.
- No Rust astronomy/core calculation changes beyond consuming existing validation/
  local_now APIs; no network dependencies; packaged app remains offline for search.
