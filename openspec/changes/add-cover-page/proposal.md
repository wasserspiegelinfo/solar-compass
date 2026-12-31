# Proposal

## Why

Issue #23 reports that minimizing Solar Compass shows the generic `Default cover`
placeholder in the Sailfish cover/app-switcher preview. A real cover should show
useful at-a-glance solar information at the active location, while respecting the
offline/no-extra-permission posture and the existing startup/live-mode rules.

## What Changes

- Add `qml/cover/CoverPage.qml` and wire it as the `ApplicationWindow` cover, with
  the file listed in `harbour-solarcompass.pro` `DISTFILES`.
- Display app branding, active location name, selected local date/time, live vs
  scrubbed state, and a sun summary (azimuth/elevation, below-horizon wording, or
  loading/unavailable state).
- Derive the current/next available photographic light window using the FFI UTC
  instants for window boundaries and the resolved selected instant: current is
  `[start, end)`, next is the earliest `start > selected`, unavailable/invalid
  windows are skipped, and display times remain `HH:MM`. Put the selection in a
  Qt-free host-tested helper and show explicit loading/error/no-window states with
  clear precedence.
- Show a no-location placeholder (“Choose a location”) when
  `startupLocationRequired` is true; never show Berlin, zeros, or stale values in
  that state.
- Add a small `Q_INVOKABLE` controller refresh hook and call it when the cover
  becomes active: live mode refreshes its current local time/sun snapshot, while
  scrubbed state is preserved. Do not add KeepAlive/background timers, dependencies,
  or new Sailjail permissions.
- Add a `CoverActionList` with a `Jump to Now`/reset action enabled only when the
  location is resolved and the app is scrubbed; verify the theme icon on device.
- Add real German translations, update README/packaging notes, and verify the cover
  on the device (with location, no-location startup, live/scrubbed, action,
  German locale, and Longyearbyen polar solstice/twilight states plus exact-pole
  fixtures).

Out of scope: continuous per-minute background updates, `Nemo.KeepAlive`
scheduling, new persistence, network access, new Sailjail permissions, and
changes to solar calculations/core/FFI.

## Capabilities

### New Capabilities

- `cover-page`: Sailfish cover/preview behavior, content, no-location placeholder,
  activation refresh, live/scrubbed semantics, optional cover action, and
  localization/packaging constraints.

### Modified Capabilities

- None.

## Impact

- Sailfish app: `qml/harbour-solarcompass.qml` cover wiring, new
  `qml/cover/CoverPage.qml`, small `SolarController` refresh/instant exposure and
  Qt-free `solarstate` window-selection helper + host smoke tests, `DISTFILES`,
  German translation catalog, README/packaging notes.
- No Rust core/FFI changes, settings schema, permissions, or dependency changes.
