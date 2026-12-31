# Proposal

## Why

Issue #5 asks the dial to stay live while the user is looking at the current time,
so the sun position/time naturally advances and follows location changes, and to
provide a clear way back to now after the user scrubs the slider or picks another
date. Today the app has an explicit instant only for `Jump to Now` and no live
mode or minute timer.

## What Changes

- Add an explicit live/current-time mode to the controller and UI. A fresh launch
  starts live at the active location's current local time; manual slider or date
  edits exit live mode until the user explicitly returns to now.
- While live, refresh at each local minute boundary using the real current epoch,
  advancing the selected date and schedule at midnight and preserving the exact
  instant/offset across DST transitions.
- Pause the timer when the app is inactive/backgrounded; resume and refresh
  immediately when returning while live. A scrubbed session stays scrubbed across
  background/resume.
- Changing the active location while live jumps to the new location's current
  local date/time; changing location while scrubbed preserves the scrubbed local
  wall-clock date/time.
- Show a subtle `Live` indicator near the time while live, replaced by an inline
  `Reset to Now` button while scrubbed; keep `Jump to Now` in the pull-down menu
  as an alternate shortcut. Both reset paths use the exact current instant/offset.
- Add German translations for new UI strings and host/device verification.

Out of scope: the separate follow-up items for GPS-first startup (#4), relative
event labels (#7), localization refactor (#8), and legend/About/more locations
(#6/#9/#11); no changes to astronomy calculations or existing scrubbed schedule
semantics beyond the live-mode rules above.

## Capabilities

### New Capabilities

- `live-current-time-mode`: explicit live/current-time state, minute-boundary
  refresh, lifecycle pause/resume, reset/jump controls, live indicator, and
  location-change behavior.

### Modified Capabilities

None (existing MVP capabilities are not yet archived into durable specs; this
change adds the new behavior as its own cohesive capability).

## Impact

- Sailfish controller/QML (`solarcontroller.*`, `CompassPage.qml`, German `.ts`),
  host state helper/tests where appropriate, and docs/review notes.
- No new dependencies or Rust astronomy changes; release packaging and offline
  behavior remain unchanged.
