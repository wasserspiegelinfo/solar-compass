# Tasks

## 1. Controller live-mode state and reset behavior

- [ ] 1.1 Add explicit `liveMode` state/property/signal to `SolarController`, initialize fresh launches live, and add internal `resetToNow()` used by startup and `Jump to Now`; verify `task test`/`task smoke` host checks and `task build` succeed.
- [ ] 1.2 Make manual `setMinute`/`setDateFromPicker` exit live mode, stop timers, and preserve existing explicit-instant clearing; keep same-minute early return so programmatic slider updates do not exit live mode; verify host state tests and `task build`.
- [ ] 1.3 Implement location-change semantics: live location change jumps to new location current local date/time without re-persisting; scrubbed location change preserves wall-clock date/time and remains scrubbed; verify tests for both branches and existing persistence behavior.

## 2. Minute timer, lifecycle, and DST handling

- [ ] 2.1 Implement Qt-free next-minute-boundary delay/helper plus live/session state helpers in `solarstate` (or equivalent testable helpers); verify host smoke tests cover arbitrary epoch alignment and live/scrub/background/resume transitions.
- [ ] 2.2 Add single-shot minute-boundary timer in `SolarController`: refresh current time/sun at each tick using exact current epoch, advance date and recompute schedule at local midnight only when date changes, and reschedule without drift; verify host tests and device minute tick.
- [ ] 2.3 Handle app lifecycle: pause timer when app becomes inactive/backgrounded, refresh immediately and reschedule on resume if live, leave scrubbed state unchanged; verify device background/resume checks and code review.
- [ ] 2.4 Preserve DST behavior: live refresh/reset uses exact current epoch/offset, manual scrub still clears explicit instant, and UI reports adjustment/offset appropriately during overlap/gap; verify core/FFI regression tests and device/manual DST scenario checks.

## 3. QML live indicator and Reset to Now UI

- [ ] 3.1 Update `CompassPage.qml`: show subtle `Live` indicator near the time while live; show inline `Reset to Now` button while scrubbed; keep `Jump to Now` in pull-down menu invoking the same reset action; ensure programmatic slider updates do not trigger manual scrub.
- [ ] 3.2 Add German translations for new strings (`Live`, `Reset to Now`, any helper labels), ensure no unfinished entries, and keep base/de catalogs synced; verify build/lupdate output and translation checks.

## 4. Verification and documentation

- [ ] 4.1 Run offline test/lint/smoke and strict OpenSpec validation; verify `task test`, `task lint`, `task smoke`, and `openspec validate add-live-current-time-mode --strict` pass.
- [ ] 4.2 Build/check/deploy Sailfish RPM and verify on device: fresh launch live, minute tick, scrub -> Reset button, Reset/Jump -> live, background/resume in both modes, location change in both modes, DST offset handling, German labels; take screenshots and record results in packaging notes.
- [ ] 4.3 Update docs/review-learnings with any timer/lifecycle/DST/UI findings and record live/scrubbed session-only behavior in Sailfish README/notes; verify documented commands match Taskfiles.

## Workflow follow-up

- Archive this change after implementation/review and sync the capability spec into `openspec/specs/`.
