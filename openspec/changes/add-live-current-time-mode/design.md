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
- Manual intent must be explicit and separate from programmatic updates:
  - Add `Q_INVOKABLE void beginManualScrub()` called when the user presses/touches
    the Silica slider (`down`/`pressed` state), so even a press that ends on the
    same minute exits live mode.
  - `setMinute(int)` and `setDateFromPicker(y,m,d)` are manual edits: they MUST
    NOT early-return solely because the value matches current. They set
    `m_liveMode = false`, stop the live timer, clear the explicit instant, update
    the value, recalculate the sun (re-resolving wall time at the same minute,
    important for DST overlaps), and emit `liveModeChanged` if changed.
  - Programmatic updates from reset/live ticks update controller fields directly
    and suppress the QML slider callback (e.g. comparison guard + internal update
    flag); they never route through `setMinute`/`setDateFromPicker`.
- `resetToNow()` is also the handler for the pull-down `Jump to Now` action, so
  both reset paths share exact-instant and DST behavior.

### Minute-boundary timer and lifecycle

- Reuse a single-shot `QTimer` with `Qt::PreciseTimer` owned by the controller.
  Compute the next local minute boundary using the active location's current
  offset from core/local_now (`localMs = nowMs + offsetSeconds*1000; delayMs =
  60000 - (localMs % 60000)`), not `nowMs % 60000`, so historical second-level
  offsets remain correct. Clamp to a small positive minimum and verify on timeout
  that the next local minute was actually reached (if Qt fires early, reschedule
  for the remaining time instead of publishing a duplicate minute). Start it only
  when `m_liveMode` and the app is active; expose the alignment/state decisions
  through a testable helper.
- On tick: if still live and app active, call an internal live refresh that
  resolves `local_now`/exact instant for the current epoch, updates minute/date,
  updates sun position, recomputes the day only when the local date changed (or
  location changed), and schedules the next tick. No tick while inactive.
- Lifecycle: `initialize()` runs before `view->show()` in `main.cpp`, so it must
  read `QGuiApplication::applicationState()` (or accept a forwarded state) and
  only start the timer when already `Qt::ApplicationActive`; otherwise start it
  on the initial active-state change. Controller listens to
  `QGuiApplication::applicationStateChanged` (via the application instance) or
  main forwards state changes; on leaving `Qt.ApplicationActive` stop the timer
  and ignore any queued tick; on becoming active, if `m_liveMode` refresh once
  immediately from the latest real epoch and reschedule, otherwise leave scrubbed
  state untouched.
- Fresh launch starts live; live/scrubbed state is not persisted, so every launch
  starts live at current time for the restored active location.

### Location changes

- `applyActiveLocation()` remembers `wasLive = m_liveMode` before switching and
  must issue exactly **one** day request after the final state is applied:
  - persist/validate the new location once (no persistence during live ticks);
  - if `wasLive`, resolve current local date/minute/instant for the new location
    using the same epoch, set live state, then request the day once for that
    final `(location,date)`;
  - if scrubbed, keep the selected wall-clock date/minute, remain scrubbed, and
    request the day once. If that date is skipped in the new zone, keep the
    selected date/time visible, surface the typed skipped-date error in the
    schedule, and keep Reset available.
- Separate helper functions ensure `resetToNow()` and `applyActiveLocation()` do
  not each independently call `requestDayCompute()`; persistence only happens for
  explicit active-location changes, never during live ticks or reset.

### DST and exact instant behavior

- Live refresh always uses the actual current epoch (`local_now` + explicit
  instant) for sun calculation, not a wall-clock re-resolution. At a fall-back
  overlap this keeps the second occurrence and its offset; at spring-forward gaps
  it resolves to the valid adjusted local time and the existing resolution
  notice/offset text remains accurate.
- Manual scrubbing still clears the explicit instant and resolves wall time
  deterministically as before. Reset uses the exact current instant and returns
  to live mode.
- Add typed local-occurrence metadata to core/FFI results so UI can distinguish
  ordinary unique explicit instants from DST overlaps instead of guessing from
  `usesExplicitInstant`: extend `ResolvedTime`/FFI resolution data with occurrence
  information (`unique`, `ambiguous_first`, `ambiguous_second` / equivalent
  shared enum) computed for explicit instants by comparing against the zone's
  earliest/latest local times. Manual ambiguous wall-time selection remains
  `ambiguous_earliest`; gap remains `gap_shifted`.
- UI notice rule: show the resolution/offset notice when resolution kind is
  non-exact (manual gap/overlap) or when explicit occurrence is ambiguous
  (first/second); hide the ordinary "Current instant" notice during normal unique
  live minutes, which are represented by the Live indicator. Tests must cover
  both occurrences of Berlin 2026-10-25 02:30 and an ordinary live minute.

### QML/UI

- `CompassPage.qml` near the large time:
  - while `appController.liveMode`, show a compact subtle `Live` indicator with
    readable `Live` text (not a dot alone) and accessible name;
  - while not live, show an inline `Reset to Now` button (`Button` or compact
    accessible action with `Accessible.role`/`onPressAction`) that calls
    `appController.resetToNow()`; hide the Live indicator.
  - wire `beginManualScrub()` on slider press (`down`/`pressed` state) so a
    same-minute touch/drag exits live even when value does not change, and guard
    programmatic reset/live assignments so they never invoke manual edits.
  - `PullDownMenu` `Jump to Now` remains and calls `appController.resetToNow()`.
- Prevent programmatic slider updates from being interpreted as manual scrub:
  existing equality check in `setMinute()` already handles same-minute binding
  updates; reset updates date/minute before/with live state so slider changes do
  not flip `liveMode` off.
- Add German translations for `Live` and `Reset to Now` (and any helper labels),
  keeping `harbour-solarcompass-de.ts` and base `.ts` in sync via build/lupdate.

### Testability

- Put the live decision/timer alignment logic in Qt-free `solarstate.h/.cpp` so
  host tests can drive a fake clock and controlled timeout events:
  - local minute-boundary delay using offset seconds for arbitrary/elevated epoch
    and historical second-offset examples;
  - manual scrub exits live; reset enters live; same-value manual scrub still
    exits live; location change behavior flags; live/scrub background/resume;
  - queued/early timeout after deactivation ignored; early firing reschedules;
  - midnight date rollover decision and single day-request decision after
    location switch/date change (delayed-result supersession).
- Controller-level checks (host smoke or injectable clock/timer seam): reset/live
  refresh uses explicit epoch and does not mutate persistence; programmatic
  updates do not call manual edits; initial inactive state defers timer start;
  timer stops while inactive and resumes with the latest epoch; in-flight day
  result cannot override a newer location/date request.
- Device verification: live minute tick, live indicator, scrub -> Reset button,
  reset -> live resumes, background/resume, location change live vs scrubbed,
  DST overlap offset notice, German labels; record in notes.

## Risks / Trade-offs

- **Timer/battery**: minute-boundary wakeups are infrequent, but must pause in
  background; if future platforms expose different lifecycle APIs, keep this in
  platform glue and reuse core/state decisions. `Qt::PreciseTimer` minimizes
  early/late drift on Sailfish Qt 5.6.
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
  the polished layout on 1080x2340 including the German label and larger text
  sizes; use readable Live text + accessible Reset, and verify via device screenshot.
