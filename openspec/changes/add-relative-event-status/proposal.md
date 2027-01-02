# Proposal

## Why

The main screen shows absolute times and colored dial wedges, but users must mentally map the selected time onto the day’s solar schedule. Issue #7 asks for a human-friendly relative status (for example “Sunset in 45 minutes”, “Evening blue hour in 5 hours”, “Sunset 35 minutes ago”) while scrubbing, and the follow-up comment asks for an always-visible status bar so opening the app during golden hour immediately names the current window instead of only changing while the dial is touched.

## What Changes

- Add an always-visible relative solar status row on the main screen that is driven by the selected location, selected date/time, and the day’s computed sunrise/sunset, solar-noon, and light-window schedule.
- Select the status from UTC event/window instants: while inside an available window show the localized window name with remaining time until its end (for example “Morning golden hour ends in 25 minutes”), otherwise the nearest upcoming boundary including solar noon (`<event/window> in <duration>`), and when only past boundaries remain show the most recent ended event/window with elapsed time (`<event/window> <duration> ago`).
- Keep the text updating while scrubbing and in live minute-boundary updates, respecting the location’s time zone/DST and the selected instant.
- Handle unavailable/edge states explicitly: loading, day/skipped-date errors, polar day/night, midnight-crossing windows with no usable boundaries, and schedules with no available events, using clear unavailable/next-day wording instead of misleading times.
- Add localized English and German status strings with plural-aware durations and formal *Sie* register, plus accessible status text.
- Expose typed status identifiers/fields across C++/QML and host-test the selection/rounding logic offline.

Out of scope: per-second countdowns, fetching tomorrow’s schedule from the network or computing a second day snapshot, changing the dial, and modifying notifications.

## Capabilities

### New Capabilities
- `relative-event-status`: Always-visible main-screen relative solar status selection, live/scrubbing updates, edge/unavailable states, typed presentation fields, and localization/accessibility.

### Modified Capabilities
- None.

## Impact

- `apps/sailfish/src/solarstate.h/.cpp` — Qt-free status selection and duration rounding helpers with host tests.
- `apps/sailfish/src/solarcontroller.h/.cpp` — propagate sunrise/sunset/solar-noon UTC instants, derive and notify the status map on every invalidation path.
- `apps/sailfish/src/solarids.*`, `apps/sailfish/src/main.cpp` — shared typed status/event tokens and QML constants.
- `apps/sailfish/qml/pages/CompassPage.qml`, `apps/sailfish/qml/components/SolarText.qml` — always-visible status row and localized formatting helpers.
- `apps/sailfish/translations/harbour-solarcompass.ts`, `harbour-solarcompass-de.ts` — new source/German strings with plural forms.
- `apps/sailfish/rust/smoke/state_smoke.cpp`, `identifiers_smoke.cpp` — offline behavior/mapping checks.
