# Design

## Context

See `proposal.md` for motivation and `specs/relative-event-status/spec.md` for the behavior contract.

Current constraints:
- The day snapshot already returns typed sunrise/sunset/solar-noon events and four light windows with availability reasons. FFI `FfiEvent` and `FfiWindow` already carry UTC instants, but the controller’s `EventUiData` currently drops event instants and keeps only local display time.
- `apps/sailfish/src/solarstate.*` already owns Qt-free selection logic for the cover (`select_cover_window`) and is compiled into offline host smoke tests. `SolarController` stores the selected resolved UTC epoch and recomputes derived cover state from it.
- QML is Qt 5.6.3/Silica and routes localized text through `SolarText.qml`; `scripts/check-i18n.py` enforces translated literals, shared identifiers, plural forms, and zero `unfinished` German entries.
- `CompassPage.qml` has no always-visible relative-status row; it only shows schedule rows, dial wedges, and compass status.
- Only the selected local day is computed. Computing a second day snapshot for “next event tomorrow” would add async state and request cost.

## Goals / Non-Goals

**Goals:**
- One Qt-free, host-tested selection function that maps a selected UTC instant plus the day’s events/windows to a typed relative-status result.
- Deterministic handling of boundaries, rounding, polar/midnight/skipped-date states, and stale-state invalidation.
- Localized, accessible always-visible status row driven only by typed identifiers and QML translation helpers.
- No new permissions, network access, persistence keys, or day requests.

**Non-Goals:**
- Per-second countdown timers.
- Computing or fetching the next day’s schedule.
- Changing the cover, dial geometry, notifications, or persisted settings.

## Decisions

### Qt-free selection in `solarstate` rather than a new FFI surface
Add a pure C++ selection API alongside `select_cover_window` in `apps/sailfish/src/solarstate.*`. It accepts the selected epoch and typed boundary inputs (available events with instants, available windows with IDs and start/end instants) and returns a typed result. This reuses the existing host-tested C++ seam and avoids adding presentation-oriented DTOs to the reusable Rust core/FFI. Host tests live in `apps/sailfish/rust/smoke/state_smoke.cpp`.

Candidate boundaries are:
- available sunrise, sunset, and solar-noon events with a valid time;
- available light windows with valid start/end and `end > start`, contributing both start and end boundaries.

Unavailable/invalid windows are skipped.

### Selection and ordering rules
- Polar precedence runs before normal boundary selection: when no light window is available and both sunrise and sunset are unavailable due to `always_above` (or both `always_below`), return `unavailable` with `polarDay` (or `polarNight`) even if solar noon is available. A polar-twilight day with an available light window keeps normal selection.
- If the selected instant lies in an available window `[start, end)`, select `current` with that window ID and remaining duration to the window end (using the same nearest-minute rounding as other boundaries). This takes precedence over all boundaries; the current window displays its remaining time until end.
- Otherwise choose the earliest boundary strictly after the selected instant (`upcoming`). Because a current window wins while active, an available window’s end boundary is never selected as a separate `upcoming` row; its end time is shown as the current-window remaining duration, and window ends otherwise participate in past/just-ended selection.
- If none exists, choose the latest boundary at or before the selected instant (`past`). Exact equality with an event instant or window end produces a `justNow` flag instead of a duration; exact equality with a window start is already handled as `current`.
- Ties at the same instant use a deterministic order: window start, window end, sunrise, sunset, solar noon.
- Otherwise (not polar, no candidate boundaries) return `unavailable` with a typed reason derived from availability reasons: `polarDay`/`polarNight` when applicable, `crossesMidnight` when midnight-crossing windows are the only reason, otherwise `noEvents`. Skipped-date and other day errors are controller-level typed states.

Durations use `abs(boundaryEpochMs - selectedEpochMs)`, rounded to the nearest minute with `(deltaMs + 30_000) / 60_000`. A zero rounded value marks `lessThanMinute` unless the boundary is exact (then `justNow`). The result carries integer `hours` and `minutes` split in C++ so rounding/plural input is host-tested; QML only localizes the integers.

### Controller propagation and invalidation
- Extend `EventUiData` with `hasTime` and `epochMs`, populated from `FfiEvent.has_time`/`instant_utc_ms` for sunrise, sunset, and solar noon; existing display fields remain unchanged.
- Add `relativeStatus` (`QVariantMap`, NOTIFY `relativeStatusChanged`) with a stable default map (`kind` = loading/unavailable token). Compute it in one `refreshRelativeStatus()` helper called wherever day/sun/selected-epoch/startup state changes: day request start/clear, day apply/error, sun resolution/errors, location/date changes, startup completion, and live minute refresh.
- Precedence: startup unresolved or day loading → `loading`; day error/skipped date → typed unavailable state; polar day/night classification (no available windows and both sunrise/sunset always above/below) → `unavailable` polar reason before considering solar noon; valid day with no boundaries → unavailable reason; otherwise selection result. Always clear/replace stale state before emitting loading/error so a previous location/date status cannot linger.
- Reuse `m_selectedEpochMs` (resolved UTC instant) and event/window epoch instants, never formatted local strings, so DST gaps/overlaps and fall-back hours are handled by instants.
- No extra day request is issued for status updates.

### Shared identifiers and QML localization
Add stable tokens to `solarids` and expose them through `appConstants` in `main.cpp`:
- status kinds: `loading`, `current`, `upcoming`, `past`, `unavailable`;
- boundary kinds: `sunrise`, `sunset`, `solarNoon`, `windowStart`, `windowEnd`;
- unavailable reasons: `polarDay`, `polarNight`, `crossesMidnight`, `noEvents`, `skippedDate`, `scheduleError`;
- model fields: `kind`, `boundaryKind`, `windowId`, `hours`, `minutes`, `lessThanMinute`, `justNow`, `reason`.
Mapping helpers use exhaustive switches and are checked by `identifiers_smoke.cpp` with `-Wswitch-enum -Werror=switch-enum`; new QML constants are exposed only from these tokens.

Extend `SolarText.qml` with one `relativeStatusText(status)` helper (and shared event/window label mapping) that returns:
- current window: `<window> ends in <duration>` using the localized morning/evening window title (for example `Morning golden hour ends in 25 minutes`), without a `Now:` prefix, in both live and scrubbed modes;
- upcoming event/window start: `<label> in <duration>` (events include sunrise, sunset, and solar noon; window ends are shown as remaining current-window duration rather than a separate upcoming row);
- past event/window end: `<event> <duration> ago`, `<window> ended <duration> ago`, or just-happened forms for exact boundaries;
- duration text using Qt plural translations (`qsTr("%n hour(s)", "", n)`, `qsTr("%n minute(s)", "", n)`) and `less than a minute`;
- typed loading/unavailable messages, including polar day/night, skipped date, and check-next-day wording.

No prose is composed in C++; QML binds the row text and `Accessible.name` to the same helper output. All existing identifier bans apply (no inline status/window tokens or theme/color literals).

### Main-screen status row
Place an always-present centered `Label` in `CompassPage.qml` directly below the time/live row and above the time slider. It uses small theme typography, wrapping/eliding for long German text, and `Accessible.name` bound to the status text. It remains visible while live, while scrubbing, and during loading/error; it coexists with the existing day loading/error labels and Reset button rather than sharing their visibility bindings (the existing labels keep their schedule feedback role).

## Risks / Trade-offs

- [German/English status strings can be long on narrow screens] → allow wrap/elide and verify both locales and long window titles on device.
- [Event instants were previously dropped] → add explicit `hasTime`/`epochMs` propagation and test empty/unavailable events rather than relying on `0` sentinels.
- [Status can go stale on error/loading/location/date changes] → one recompute helper called from every existing invalidation path plus host/controller checks; initialize to a stable map.
- [Tie/rounding edge cases] → deterministic tie order and explicit exact/less-than-minute flags covered in state smoke tests.
- [No tomorrow schedule means late-evening text names the last past event instead of tomorrow’s sunrise] → accepted limitation per spec; unavailable “check next day” wording covers days with no boundaries at all.
- [Translations/plural catalogs can drift] → refresh both catalogs with `lupdate`, fill formal German forms, and run the i18n checker plus clean-build catalog stability check.

## Migration Plan

No persisted data or wire format changes. Existing `settings.ini`, FFI requests, and day requests remain unchanged. Deploy the rebuilt RPM, stop/relaunch the app, and verify live and scrubbed status states; rollback is simply installing the previous RPM.
