# Tasks

## 1. Typed status selection and identifiers

- [ ] 1.1 Add shared tokens for status kinds (`loading`, `current`, `upcoming`, `past`, `unavailable`), boundary kinds (`sunrise`, `sunset`, `solarNoon`, `windowStart`, `windowEnd`), unavailable reasons (`polarDay`, `polarNight`, `crossesMidnight`, `noEvents`, `skippedDate`, `scheduleError`), and status map fields (`kind`, `boundaryKind`, `windowId`, `hours`, `minutes`, `lessThanMinute`, `justNow`, `reason`) to `solarids.h/.cpp`, expose them through `appConstants` in `main.cpp`, and extend `identifiers_smoke.cpp` with exhaustive mapping checks; verify with `task smoke` and `task i18n`.
- [ ] 1.2 Implement a Qt-free relative-status selection API in `solarstate.h/.cpp` using selected UTC epoch, available sunrise/sunset/solar-noon event instants, available/valid window `[start, end)` boundaries, and skipping unavailable/invalid windows, with nearest upcoming boundary, current-window precedence, past fallback, deterministic tie order, nearest-minute rounding, `lessThanMinute`/`justNow` flags, hour/minute split, and typed unavailable reason derivation; add `state_smoke.cpp` tests for current, upcoming event (including solar noon)/window start/window end, past event/window end, exact boundaries, adjacent/tied boundaries, rounding to 1 minute, sub-minute, exact event/end, pre-1970 epochs, DST overlap/gap instants, polar day/night, and midnight-crossing-only schedules; verify with `task smoke`.

## 2. Controller propagation and invalidation

- [ ] 2.1 Extend `EventUiData` and FFI event propagation in `solarcontroller.h/.cpp` to retain `hasTime` and `epochMs` from `FfiEvent.has_time`/`instant_utc_ms` for sunrise, sunset, and solar noon while keeping existing local-time/azimuth behavior; verify their display fields are unchanged and epochs are available after a successful day result via build/review (`task build`, committing first per repo workflow).
- [ ] 2.2 Add `relativeStatus` (`QVariantMap`, NOTIFY `relativeStatusChanged`) with a stable default map and a single `refreshRelativeStatus()` helper that applies precedence (startup unresolved/day loading → loading, day/skipped-date error → typed unavailable, no boundaries → unavailable reason from availability reasons, else Qt-free selection), uses `m_selectedEpochMs` and event/window epoch instants only, calls the helper from every day/sun/selection/date/location/startup/live invalidation path, clears stale state before loading/error, and emits only on change; verify with `task build`, a review tracing every invalidation path, and no new day requests while scrubbing/live updating.

## 3. QML status row, translations, and documentation

- [ ] 3.1 Extend `SolarText.qml` with `relativeStatusText(status)` and shared event/window label helpers that map only typed tokens from `appConstants`, render current-window names alone (no `Now:` prefix) plus upcoming/past/just-happened/loading/unavailable wording (including solar noon as an event), build plural-aware duration text with `qsTr("%n hour(s)", "", n)`, `qsTr("%n minute(s)", "", n)`, and `less than a minute`, and handle polar day/night, skipped date, and check-next-day states without inline identifiers or raw prose; verify the helper compiles/runs in QML review and no banned literals appear (`task i18n` after translations are added).
- [ ] 3.2 Add the always-visible centered status row to `CompassPage.qml` directly below the time/live row and above the time slider, bound to `appController.relativeStatus` with wrapping/eliding for long German strings and `Accessible.name` bound to the same localized text; verify the row is visible in live and scrubbed modes (showing only the localized window name inside a window), during loading/error, and does not depend on Reset/scrub state via review and device check.
- [ ] 3.3 Refresh both tracked catalogs with `lupdate` and add real German translations (formal *Sie*, complete singular/plural forms, zero `unfinished`) for all new status, event, duration, and unavailable strings; verify `task i18n` passes and a subsequent clean Sailfish build leaves both `.ts` files unchanged (`task build` after commit).
- [ ] 3.4 Update root `README.md` feature/docs wording to mention the always-visible relative solar status and verify documented commands/behavior match the implementation.

## 4. Integration verification

- [ ] 4.1 Run the full offline suite (`task test`, `task lint`, `task smoke`, `task i18n`) and `openspec validate add-relative-event-status --strict`; verify all pass offline.
- [ ] 4.2 On device, verify live status opens showing the localized current window name (for example “Morning golden hour”) with no `Now:` prefix; scrubbing updates immediately across upcoming/past boundaries, solar-noon boundaries, and exact boundaries; live minute ticks update without leaving live mode; German text and plural forms render without clipping and accessible status is readable; DST overlap/gap dates, Longyearbyen polar day/night, a skipped Apia date, and a cross-midnight/unavailable schedule show explicit unavailable/next-day text; record results in notes.
- [ ] 4.3 Review the implementation against `docs/review-learnings.md` (derived-state invalidation and NOTIFY signals, typed identifiers/no raw UI diagnostics, no sentinel epochs, plural/translation catalog completeness, clean-build stability, install/relaunch) and record any new reusable findings.

## Workflow follow-up

- Archive this change after review/acceptance and sync the `relative-event-status` capability spec into `openspec/specs/`.
