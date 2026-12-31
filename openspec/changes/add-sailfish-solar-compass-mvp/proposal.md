# Proposal

## Why

Photographers need to know when and in which direction sunrise, sunset, golden hour,
and blue hour occur at a chosen photopoint so they can arrive before the light and
point the camera correctly. Issue #1 asks for an offline-first Sailfish OS app for
this, built on a shared Rust core so the same astronomy and location rules can be
reused later by Android and iOS apps.

## What Changes

- Scaffold a multi-platform monorepo with a platform-neutral Rust core workspace
  (`core/`) and the first app under `apps/sailfish/`, so Android and iOS apps can
  later link the same core through their own thin FFI layers.
- Implement offline solar calculations in Rust for a location and date/time:
  sun azimuth and geometric (unrefracted) elevation, sunrise/sunset with their
  bearings, solar noon, and morning/evening golden-hour and blue-hour windows with
  start/end azimuths. All azimuths are relative to True North. Magnetic
  declination is out of scope.
- Avoid the full `solunatus` crate (its unconditional `reqwest`/OpenSSL/TUI/CLI
  dependencies are unsuitable for the shared core and Sailfish cross-build).
  Instead vendor a minimal MIT-attributed subset of its solar position helpers
  and embedded city data into `core/`, patch its numerical edge cases, and use a
  lightweight local city search.
- Add location management: device GPS, offline city search using the embedded
  city database, and saved locations with names, coordinates, and IANA time zones.
- Add the Sailfish Silica main screen with a compass dial, colored hour arcs,
  radial sun indicator, digital azimuth/elevation readout, 24-hour time slider,
  date switching, schedule summary (including sunrise/sunset direction),
  pull-down menu actions, and a footer stating that azimuths are relative to True
  North.
- Handle time in each location's local wall clock: dates, slider time, and event
  times are interpreted and displayed in the selected location's IANA time zone.
  DST overlaps/gaps preserve or deterministically resolve the actual instant and
  are surfaced rather than silently miscalculated.
- Include host-runnable offline Rust tests, a C++/cxx bridge, Sailfish packaging
  (including MIT attribution in the RPM), and a build/deploy Taskfile modeled on
  the sibling `sailfish-app` project.
- Apply post-review hardening: interval-boundary extrema and grazing regressions,
  explicit 1900–2100 date range, skipped-date/gap consistency, verified
  `crosses_midnight` reasons, south-hemisphere counterclockwise wedges, distinct
  DST gap/overlap/offset UI messages, atomic settings commits, malformed-coordinate
  fallback, retry on invalid GPS fixes, and robust engine/deploy scripts.
- Out of scope: magnetic north, moon data, weather, online geocoding, push
  notifications, Android/iOS app implementations, and armv7/i486/emulator package
  builds (MVP targets aarch64 Sailfish devices plus host tests).

## Capabilities

### New Capabilities

- `solar-astronomy`: offline sun position, sunrise/sunset/solar-noon (times and
  bearings), and golden/blue-hour window calculations for a location and local
  date/time, including DST and polar edge cases.
- `location-management`: GPS, offline city search, saved locations, and
  per-location time zone persistence.
- `sun-compass-ui`: Sailfish OS main screen showing the compass, hour arcs, sun
  indicator, time scrubbing, date selection, and schedule summary.
- `platform-neutral-core`: platform-independent Rust core and thin per-platform
  FFI boundary that can be reused by future Android and iOS apps without network,
  TLS, UI, or platform dependencies.

### Modified Capabilities

None.

## Impact

- New repository structure: Cargo workspace `core/` plus `apps/sailfish/`
  (QML, C++ bridge, Rust FFI crate, RPM spec, translations, icons, Taskfile), with
  a root forwarding Taskfile and a documented fallback if nested `sfdk` packaging
  cannot use the current spec layout directly.
- Core dependencies are limited to lightweight pure-Rust crates (`chrono`,
  `chrono-tz`, `serde`, `serde_json`); the vendored solunatus subset and city
  data keep their MIT license/attribution, and the notice is shipped in the RPM.
  No network/TLS/TUI/CLI dependencies in the core or mobile libraries.
- Sailfish package identity `harbour-solarcompass` with Location permission for
  GPS; calculations and city search remain fully offline.
- Issue #1's handover notes are the baseline; this change narrows MVP scope to
  True North only and aarch64 device builds, and makes location selection concrete
  (GPS, offline city search, saved places).
