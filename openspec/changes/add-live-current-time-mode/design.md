# Design

## Context

See `proposal.md` and issue #5 for motivation. The current Sailfish app already
has `SolarController` properties for active location/date/minute, exact-instant
handling (`m_explicitInstantActive`), async day snapshots keyed by
`(lat, lon, tz, date)`, and a `jumpToNow()` action that resolves the current epoch
via `local_now(tz, epoch_ms)`. Manual slider/date edits clear the explicit instant
but no live-mode state or timer exists. The main screen (`CompassPage.qml`) after the UI polish shows one large time above
the slider, schedule rows, and `Jump to Now` in the pull-down menu.

## Goals / Non-Goals

**Goals:**
- Explicit live-mode state owned by `SolarController` and exposed to QML.
- Minute-boundary timer using the real current instant, respecting location-local
  time zone and DST.
- Clear Live / Reset-to-Now UI state, lifecycle pause/resume, and location-change
  semantics agreed in issue #5 exploration.
- Keep state/timer logic testable on host without Qt where possible and preserve
  existing scrubbed/date-picker/DST behavior.

**Non-Goals:**
- Per-second animation or continuous timer wakeups (minute granularity agreed).
- GPS-first startup, relative event text, legends, About page, localization
  refactor, or expanded location DB follow-ups.
- Changing astronomy/core calculations or persisted schema (live/scrubbed state
  is intentionally not persisted across fresh app launches).

## Decisions

### Explicit live state and controller API

- Add `bool m_liveMode` to `SolarController`, initialized to `false` then set to
  `true` during `initialize()` before `resetToNow()`; expose `Q_PROPERTY(bool
  liveMode ... NOTIFY liveModeChanged)`.
- `resetToNow()` (Q_INVOKABLE, existing `jumpToNow()` delegates to it) will:
  1. Resolve `local_now(activeTz, currentEpochMs)`.
  2. Set `m_liveMode = true`, set date/minute from the resolved local time, and
     set explicit instant (`m_explicitInstantActive = true`,
     `m_explicitInstantMs = epoch`) so DST overlap/offset is preserved.
  3. Update sun position from the exact instant, recompute the day schedule, and
     start/reschedule the live timer.
- `setMinute()` and `setDateFromPicker()` are manual edits: they set
  `m_liveMode = false`, stop the live timer, clear the explicit instant as today,
  and emit `liveModeChanged` only if the state changed. The existing early return
  for `setMinute(same)` prevents programmatic slider binding updates from exiting
  live mode.
- `resetToNow()` is also the handler for the pull-down `Jump to Now` action, so
  both reset paths share exact-instant and DST behavior.

### Minute-boundary timer and lifecycle

- Reuse a single-shot `QTimer` owned by the controller. Schedule the next tick to
  the next UTC minute boundary (`delayMs = 60000 - (nowMs % 60000)`, clamped to a
  small positive minimum) and start it only when `m_liveMode` and the app is
  active. This aligns with local minute boundaries for modern IANA offsets (whole
  minutes; supported range 1900–2100) and avoids drift from repeated fixed 60s
  intervals.
- On tick: if still live and app active, call an internal live refresh that
  resolves `local_now`/exact instant for the current epoch, updates minute/date,
  updates sun position, recomputes the day only when the local date changed (or
  location changed), and schedules the next tick. No tick while inactive.
- Lifecycle: controller listens to `QGuiApplication::applicationStateChanged`
  (via the application instance) or main forwards state changes; on leaving
  `Qt.ApplicationActive` stop the timer; on becoming active, if `m_liveMode`
  refresh immediately and reschedule, otherwise leave scrubbed state untouched.
- Fresh launch starts live; live/scrubbed state is not persisted, so every launch
  starts live at current time for the restored active location.

### Location changes

- `applyActiveLocation()` remembers `wasLive = m_liveMode` before switching.
  After applying the new location:
  - if `wasLive`, call `resetToNow()` (without re-persisting active location) so
    the dial jumps to the new location's current local date/time and schedule;
  - if scrubbed, keep the selected wall-clock date/minute, remain scrubbed, and
    recompute day/sun as today (Reset remains visible).
- `resetToNow()` should take an internal `persist=false` path or separate helper
  so it does not rewrite `settings.ini` during live ticks/location switches;
  persistence only happens for explicit active-location changes.

### DST and exact instant behavior

- Live refresh always uses the actual current epoch (`local_now` + explicit
  instant) for sun calculation, not a wall-clock re-resolution. At a fall-back
  overlap this keeps the second occurrence and its offset; at spring-forward gaps
  it resolves to the valid adjusted local time and the existing resolution
  notice/offset text remains accurate.
- Manual scrubbing still clears the explicit instant and resolves wall time
  deterministically as before. Reset uses the exact current instant and returns
  to live mode.
- To avoid showing an odd/confusing notice during ordinary live tracking, the
  existing explicit-instant notice should be shown when the resolved time/offset
  needs distinguishing (DST adjustment/overlap or when the user lands on a
  non-current explicit instant); live mode has its own subtle Live indicator.
  Preserve the existing offset information for `Jump to Now`/Reset in overlaps.

### QML/UI

- `CompassPage.qml` near the large time:
  - while `appController.liveMode`, show a compact subtle `Live` indicator
    (e.g. small highlighted dot/label) with accessible name;
  - while not live, show an inline `Reset to Now` button (`Button` or compact
    action) that calls `appController.resetToNow()`; hide the Live indicator.
  - `PullDownMenu` `Jump to Now` remains and calls `appController.resetToNow()`.
- Prevent programmatic slider updates from being interpreted as manual scrub:
  existing equality check in `setMinute()` already handles same-minute binding
  updates; reset updates date/minute before/with live state so slider changes do
  not flip `liveMode` off.
- Add German translations for `Live` and `Reset to Now` (and any helper labels),
  keeping `harbour-solarcompass-de.ts` and base `.ts` in sync via build/lupdate.

### Testability

- Put pure timer/state helpers (next-minute delay calculation, live/scrub state
  transition, date-rollover decision) in Qt-free `solarstate.h/.cpp` or directly
  testable controller helpers and cover them in `smoke/state_smoke.cpp`:
  - next minute boundary delay for arbitrary epoch ms;
  - manual scrub exits live; reset enters live; location change behavior flags;
  - background/resume live vs scrubbed decisions.
- Controller-level checks: ensure reset/live refresh uses explicit epoch and does
  not mutate persistence; verify `setMinute` early return; verify live timer is
  stopped when inactive.
- Device verification: live minute tick, live indicator, scrub -> Reset button,
  reset -> live resumes, background/resume, location change live vs scrubbed,
  DST overlap offset notice, German labels; record in notes.

## Risks / Trade-offs

- **Timer/battery**: minute-boundary wakeups are infrequent, but must pause in
  background; if future platforms expose different lifecycle APIs, keep this in
  platform glue and reuse core/state decisions.
- **DST/minutes offset**: minute-boundary alignment assumes whole-minute local
  offsets; supported modern dates satisfy this, and exact epoch is used for
  calculations regardless.
- **Async day results at midnight**: live date rollover requests a new day key;
  existing generation/day-key supersession must discard stale results. Add a
  regression test for midnight/date change during in-flight day computation.
- **Persistence**: live/scrubbed state is intentionally session-only; a fresh app
  launch always starts live. Document this so users don't expect a scrubbed state
  to survive restart.
- **UI crowding**: Live indicator / Reset button must fit near the large time in
  the polished layout on 1080x2340 and German labels; verify via device screenshot.
