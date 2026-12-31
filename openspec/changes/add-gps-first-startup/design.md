# Design

## Context

See `proposal.md` and issue #4. The current controller initializes Berlin defaults
before loading persisted `active/*` keys; when no valid stored location exists it
still calls `applyLiveCurrentEpoch()` and shows the main dial for Berlin. GPS
already exists as a bounded manual request on `LocationsPage` (freshness/skew
checks, 15 s deadline, 500 ms retry backoff, cleanup), and selecting a location
persists it atomically. Live mode/timer (`live-current-time-mode`) is archived in
main specs, but its "fresh app start is live" wording and the pending MVP
`location-management` Berlin-fallback scenario conflict with explicit GPS-first
startup; this change includes deltas to reconcile both in landing order.

## Goals / Non-Goals

**Goals:**
- Detect valid stored active location vs missing/invalid fallback at startup.
- GPS-first dedicated startup flow only when no stored location exists.
- One atomic completion transition into live main mode with exactly one day
  request and no Berlin calculations before selection.
- Cancel/invalidate startup GPS on background, Cancel, page exit, or competing
  selection; explicit Retry only, no automatic retry on resume.
- Persist GPS/search/saved/explicit-Berlin choices; keep saved-list edits guarded
  and preserve corrupt saved JSON.
- Localized actionable errors and accessible startup controls.
- Keep existing LocationsPage/manual behavior and post-startup live/scrubbed
  location-change semantics.

**Non-Goals:**
- Online reverse geocoding/city names for GPS coordinates.
- Changing saved-location schema or live-mode minute timer/DST semantics.
- Background location tracking or continuous GPS updates.
- Other follow-up issues (#6/#7/#8/#9/#10/#11).

## Decisions

### Startup state and stored-location detection

- Add controller property `Q_PROPERTY(bool startupLocationRequired READ ... NOTIFY
  startupLocationChanged)` and internal `m_startupLocationRequired`.
- In `initialize()`, load persisted `active/*` exactly as today but track a separate
  `bool hasValidStoredActive`. If valid: set `false` for startupLocationRequired and
  run the existing live initialization path (`m_liveSession.initialize(...)`,
  `applyLiveCurrentEpoch(now, true)`, timer/lifecycle wiring).
- If missing/corrupt/invalid: set `startupLocationRequired = true`; do **not**
  resolve Berlin calculations, request a day snapshot, start the live timer, or
  persist Berlin as active. Keep the Berlin constants only as the explicit
  fallback target. Do not publish a location/live-ready state until selection.
- A persisted valid Berlin is a real stored selection (treated like any other stored
  location; no auto-GPS). Only missing/invalid active data triggers startup flow.
- Load saved locations independently of active validity: corrupt/missing active
  data must not hide a valid saved list, and corrupt saved JSON bytes remain in
  memory/on disk until an explicit reset.

### Single startup completion transition

- Add one controller completion path (e.g. `completeStartupLocation(name, lat, lon,
  tz)`) used by GPS success, city selection, saved selection, and
  `continueWithBerlin()`. Before committing, cancel/invalidate any pending GPS
  request/timer/generation so a late fix cannot race the choice.
- Validate and persist the choice atomically first. On failure, keep
  `startupLocationRequired = true` and keep all startup/in-memory location, mode,
  day, and timer state unchanged; surface a localized persistence error on the
  startup page and stay there. Relaunch must still open the startup flow.
- On successful write, adopt the final location, initialize the live session from
  one exact current epoch (`QDateTime` now, using existing exact-instant/live
  semantics), issue exactly one day request for the final `(location, date)`, and
  start the live timer only if the app is active. `m_startupLocationRequired` is
  cleared before notification, but `startupLocationChanged` is emitted only after
  date/live state is settled; emit location/live signals in one ordered sequence.
- Refactor the existing `applyActiveLocation()` commit/adopt logic so startup
  completion shares validation/persistence/adoption without routing through its
  scrubbed branch. Post-startup location changes keep existing live-jump vs
  scrubbed wall-clock preservation behavior.
- `startupLocationRequired` is session state; once GPS/search/saved/Berlin is
  persisted, startup flow will not reappear on later launches.
- Choose the QML initial page once at launch from `startupLocationRequired`:
  `initialPage: appController.startupLocationRequired ? StartupLocationPage :
  CompassPage` (with pageStack). On startup completion, call
  `pageStack.replace(CompassPage)` (not push/pop and not a reactive binding that
  could double-navigate); startup page is not left on the back stack and no main
  dial/Berlin values are instantiated before selection. Normal launches still
  start at CompassPage.

### Startup GPS ownership and lifecycle

- Do not start GPS from `initialize()` before QML/window creation. Schedule a
  single-shot dispatch after the startup page is active/visible; at dispatch time
  recheck `startupLocationRequired`, startup page current/visible, app active, and
  `!m_startupGpsAttempted`. Mark `m_startupGpsAttempted = true` and advance a GPS
  request generation/token **before** calling the provider.
- Reuse the existing bounded GPS source/deadline/retry/freshness implementation; no
  second GPS stack. Late callbacks carrying an older generation token are ignored
  in addition to existing cleanup.
- If the app becomes inactive/backgrounded while startup GPS is pending: cancel the
  request/source/timer and invalidate the generation; keep
  `m_startupGpsAttempted = true` and `startupLocationRequired = true`. On resume,
  do **not** auto-request; keep the flow open in idle/error state with explicit
  Retry/Settings guidance. Retry calls `requestCurrentLocation()` as a fresh
  manual generation and allows repeated attempts.
- Explicit Cancel or leaving the startup page follows the same cancel/invalidate
  rule and leaves Retry available without automatic restart. Selecting a city,
  saved location, or Continue with Berlin cancels/invalidates pending GPS before
  the single completion transition (city/saved already cancel; Berlin must too).
- System permission prompt timing under Sailjail must be verified on device: if the
  permission sheet causes a transient application-inactive state, the initial
  automatic attempt must not be silently consumed without acquisition or clear
  localized permission guidance/Retry. Track the pending permission/provider state
  as needed so permission grant can acquire or denial leaves actionable guidance.
- Existing LocationsPage manual GPS still cancels on page exit/background and keeps
  its existing behavior; controller startup cleanup must not break manual flow.

### Startup flow UI, localization, and saved-list safety

- Dedicated `StartupLocationPage.qml` shown when `startupLocationRequired`:
  - clear header/explanation that location is needed;
  - GPS locating/error/Retry/Cancel controls bound to existing `gps*` properties
    and `requestCurrentLocation()`/`cancelGpsLookup()`;
  - offline city search field/results and saved locations list as **selection-only**
    actions (no save/rename/delete/reset during startup); reuse LocationsPage
    patterns and accessible row activation;
  - explicit `Continue with Berlin` button visually separated as last-resort;
  - error mapping by typed kind (`permission_denied`, `timeout`, `unavailable`,
    `invalid_timezone`, persistence write failure, etc.) to translated,
    actionable messages, never appending raw English provider guidance; keep
    Retry/Settings/fallback controls visible/reachable;
  - accessible names/roles for rows/buttons/labels and layout that keeps fallback
    controls reachable with the on-screen keyboard open.
- Guard controller actions that require an active location (save/rename/delete
  saved location and any action writing `active/*`) while startup is unresolved;
  startup saved selections persist active + existing raw saved JSON without editing
  saved bytes. Selecting a new active location preserves corrupt saved JSON until
  an explicit reset from LocationsPage.
- Main CompassPage/dial MUST NOT appear/calculate Berlin while startup flow is
  active; avoid flashing Berlin values before GPS resolution.
- On success the startup page transitions once to CompassPage/live main for the
  chosen location; verify layout on 1080x2340, keyboard/search, GPS
  busy/Cancel/error, German labels, accessibility, and no QML warnings.

### Testability and verification

- Add Qt-free `StartupSession`/decision helpers in `solarstate` with host tests for:
  stored-active vs missing/invalid, GPS visibility/active/attempted gating,
  background-cancel and no-auto-retry resume, Cancel/page-exit invalidation, Retry,
  selection superseding pending GPS, completion via GPS/search/saved/Berlin,
  Berlin persisted semantics, corrupt-active/saved-list independence, and
  exactly-one day-request/no live timer before selection.
- `task smoke` compiles bridge and Qt-free state tests only; it does not compile
  `SolarController` or QML. Add a small controller instrumentation seam (guarded
  trace, e.g. `SOLARCOMPASS_TRACE_STARTUP=1`) emitting structured events for
  `day_request`, `live_timer_start`, `gps_request_start/cancel/result` with
  generation/token, and `persist_failure`, plus observable startup state. Use an
  instrumented device run to verify wiring: zero day requests/timer starts before
  selection; exactly one day request after successful commit; late GPS fix after
  Cancel/Retry or competing city/saved/Berlin selection ignored; failed write keeps
  flow open and relaunch still opens startup flow.
- Device UI verification: clean settings first launch auto-GPS permission/result;
  denial/timeout/error fallback with search/saved/Retry/Continue with Berlin;
  permission revocation; persistent stored location relaunch skips startup GPS;
  background during GPS cancels and does not auto-retry; Cancel/page-exit/Retry;
  Berlin fallback persists; saved rows accessibility/keyboard-open layout; German
  strings/screenshots; plus regression for scrubbed location switch into a skipped
  date staying visible with typed error and Reset.
- Run final clean-tree build/check/deploy after `lupdate` and translation cleanup.
- Update docs (`apps/sailfish/README.md`, packaging notes, review-learnings) with
  startup behavior, permission/background gotchas, and stored-Berlin/fallback
  semantics.

## Risks / Trade-offs

- **Permission prompt timing under Sailjail:** auto-GPS on first active startup must
  start after the app/window is visible; verify the permission sheet does not
  consume the only attempt or immediately cancel before acquisition, and keep clear
  localized Retry/Settings guidance if denied.
- **QML initial-page transition:** choose `initialPage` once and replace to
  CompassPage without leaving startup page on the back stack or exposing Berlin dial
  values early; verify on device.
- **Stored Berlin ambiguity:** a persisted Berlin is intentionally treated as an
  explicit stored selection; users can still change via LocationsPage. Document
  that only missing/invalid storage auto-triggers GPS.
- **Offline search coverage:** startup fallback uses the same ~570-city offline
  database; saved locations and GPS cover other places; document limitation.
- **Day/live race:** ensure startup completion and subsequent location changes keep
  a single day request keyed by final `(location,date)` and do not start live timer
  while startup flow is unresolved.
- **Persistence failure/corrupt state:** guard active-requiring actions during
  startup and preserve corrupt saved JSON; verify failed writes keep the flow open
  and relaunch behavior.
