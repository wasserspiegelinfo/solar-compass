# Tasks

## 1. Controller live-mode state and reset behavior

- [x] 1.1 Add explicit `liveMode` state/property/signal to `SolarController`, initialize fresh launches live, and add internal `resetToNow()` used by startup and `Jump to Now`; verify with `task test` and `task smoke` host checks (no intermediate RPM build needed).
- [x] 1.2 Add explicit manual-intent handling (`beginManualScrub()` on slider press plus `setMinute`/`setDateFromPicker` behavior) so same-value manual edits still exit live, clear explicit instant and recompute sun; guard programmatic slider updates so reset/live updates never call manual edits; verify `task smoke`/`task test`.
- [x] 1.3 Implement location-change semantics: live location change resolves new current local date/time without re-persisting and issues exactly one day request; scrubbed location change preserves wall-clock date/time (including skipped-date error display) and stays scrubbed; add delayed-result tests for location switch/midnight; verify `task smoke`/`task test`.

## 2. Minute timer, lifecycle, and DST handling

- [x] 2.1 Implement Qt-free live-session helpers in `solarstate` with fake-clock/controlled-event tests: local-offset second-aware minute-boundary delay, early/queued timeout handling, live/scrub/location/background decisions, midnight rollover and single day-request decision; verify `task smoke` covers all host cases.
- [x] 2.2 Add single-shot `Qt::PreciseTimer` minute-boundary timer in `SolarController`: refresh using exact current epoch, ignore queued ticks while inactive, recheck local minute on early fire, advance date/recompute schedule only when local date changes, reschedule without drift; verify host helper tests and device minute/midnight behavior.
- [x] 2.3 Handle app lifecycle, including initial state before `view->show()`: pause timer on inactive/background, ignore queued timeouts, refresh once and reschedule on active if live, leave scrubbed state unchanged; add controlled-timer/fake-clock controller checks for resume/deactivation; verify host checks and device background/resume.
- [x] 2.4 Add typed local-occurrence metadata for explicit instants across core/FFI (unique vs first/second DST overlap), use it for UI notices (show offset only for ambiguity/adjustment, hide ordinary live notice), preserve explicit epoch/offset for live/reset, and add tests for both Berlin 2026-10-25 02:30 occurrences plus ordinary live minute; verify `task test`/`task smoke` and device DST checks.

## 3. QML live indicator and Reset to Now UI

- [x] 3.1 Update `CompassPage.qml`: show readable/accessible `Live` text while live; show accessible inline `Reset to Now` button while scrubbed; keep `Jump to Now` in pull-down menu; wire slider press to `beginManualScrub()`; ensure programmatic updates never trigger manual scrub; handle scrubbed skipped-date error while keeping Reset available.
- [x] 3.2 Add German translations (`Live`, `Reset to Now` and any helper/occurrence notices), ensure no unfinished entries and base/de catalogs synced; verify build/lupdate output and translation checks (final RPM build only after clean-tree finalized translations).

## 4. Verification and documentation

- [x] 4.1 Run offline test/lint/smoke and strict OpenSpec validation; verify `task test`, `task lint`, `task smoke`, and `openspec validate add-live-current-time-mode --strict` pass.
- [x] 4.2 After committing/finalizing translations and clean tree, build/check/deploy Sailfish RPM and verify on device: fresh launch live, minute tick, same-value slider/date manual edit exits live, scrub -> Reset button, Reset/Jump -> live, background/resume in both modes, location change in both modes incl. skipped-date error, DST offset/occurrence notices, readable Live/German labels; take screenshots and record results in packaging notes. Remaining unautomated device checks tracked in follow-up issue #15.
- [x] 4.3 Update docs/review-learnings with any timer/lifecycle/DST/UI findings and record live/scrubbed session-only behavior in Sailfish README/notes; verify documented commands match Taskfiles.

## Workflow follow-up

- Archive this change after implementation/review and sync the capability spec into `openspec/specs/`.
