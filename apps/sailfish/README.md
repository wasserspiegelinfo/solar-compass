# Solar Compass — Sailfish OS app

Native Sailfish OS (Silica QML + C++ Qt glue) front end for `solar-core`.
Shows sun azimuth/elevation, sunrise/sunset times and bearings, and
morning/evening blue- and golden-hour windows for a selected location and local
time. Fully offline; all solar azimuths are relative to True North. The main
dial also overlays a live phone-relative magnetic needle and a fixed
declination-adjusted MN tick/readout from offline WMM2025 for the active location
and current real instant (valid 2025-01-01..2029-12-31 UTC; physical True North
alignment requires the active location to be the phone's current location).

## Architecture

- `rust/` — `solar-sailfish-ffi` cxx bridge (`staticlib` + `rlib`) exposing
  non-throwing value DTOs and shared enums (`ErrorKind`, `AvailabilityReason`,
  `TimeResolutionKind`, `WindowId`, `DayArcKind`, `DeclinationState`, FFI relative
  enums), plus core dial geometry, formatting rules, relative status/order, and
  canonical token lookups, with `catch_unwind` panic safety and a test-only
  `ffi-test` panic seam. `build.rs` generates headers into `rust/include/`.
- `src/solarstate.h/.cpp` — Qt-free independent request generations, day-result
  keying by `(lat, lon, tz, date)`, latest-minute tracking, and relative-status
  gating precedence (host-tested). Relative selection/order and dial geometry live
  in `solar-core`.
- QML/controller boundary: QML performs Canvas drawing, layout, radii/colors, and
  localized text assembly only; `CompassDial.qml` consumes core day geometry and
  separate sun/declination marker fields, and QML display formatting calls
  controller adapters backed by core formatting rules. The controller applies
  `QLocale` digits/separators/signs/12h-24h/short dates to already-rounded core
  results without re-rounding.
- `src/solarcontroller.h/.cpp` — QObject glue: properties/signals for QML, GPS on
  the controller event loop (fresh/skew checks, ~15 s deadline, 500 ms retry
  backoff, cleanup on page exit/backgrounding), QtConcurrent for day/search
  computation, QSettings persistence with explicit `sync()`/`status()` checks,
  separate active/saved keys, corrupt-data non-overwrite, GPS-first startup flow
  and explicit Continue-with-Berlin fallback.
- `qml/` — `CompassPage.qml` (`SilicaFlickable`, `PullDownMenu`, `Slider`,
  schedule `DetailItem`s, `DatePickerDialog`), `StartupLocationPage.qml`
  (initial GPS/search/saved/explicit-Berlin flow), `LocationsPage.qml` (manual
  GPS/search/saved locations/dialogs), `AboutPage.qml` (offline limits,
  version/package identity, privacy, links, changelog, attribution),
  `cover/CoverPage.qml` (Sailfish cover snapshot), `components/CompassDial.qml`
  (`Canvas` with cardinal ticks, colored hour wedges, sun indicator, center
  readout).
- `rpm/`, `icons/`, `translations/`, `harbour-solarcompass.desktop` — Harbour
  package `harbour-solarcompass` v0.1 with `Permissions=Location` only; MIT
  `LICENSE`, `THIRD_PARTY_NOTICES.md`, and `LICENSE-SOLUNATUS` packaged under
  `/usr/share/harbour-solarcompass/`.

## Sailfish cover

- The minimized cover shows app/location branding, date and local time,
  Live/Selected state, sun azimuth/elevation or below-horizon wording, and the
  current/next available photographic light window (selected by UTC instants,
  current `[start, end)` then earliest later start; `HH:MM` is display only).
- Cover window states have explicit precedence: loading schedule while
  `dayLoading`, schedule unavailable while `dayError` is set, then the selected
  window, otherwise no light window today after a successful calculation.
- With no resolved startup location the cover shows “Choose a location” and no
  solar values. On `Cover.Active` it calls `refreshLiveForCover()`: live mode
  refreshes the current snapshot without starting a timer while minimized, and
  scrubbed state is preserved. No `Nemo.KeepAlive` job/dependency is used; the
  snapshot may age while left open, and returning to the app keeps the normal
  live resume refresh.
- A `Jump to Now` cover action is enabled only when resolved and scrubbed; it
  resets in place without foregrounding and keeps the live timer stopped until
  foreground resume. `Permissions=Location` remains unchanged; the cover is
  offline and reads only existing controller state.

## About page and privacy

- The main pull-down menu opens `AboutPage.qml`, which shows the offline/True
  North scope, ~570-city gazetteer limitation, package identity
  `harbour-solarcompass 0.1-1`, repository and GitHub Issues links (opened
  externally without app network access), `0.1-1` changelog, MIT attribution,
  and privacy notes.
- Privacy wording matches behavior: calculations are offline with no network,
  telemetry, or coordinate logging (opt-in startup tracing records events
  without coordinates); startup may request GPS automatically only when no
  valid stored active location exists; active/saved locations persist locally
  in `settings.ini`; GPS assumes the device-configured IANA time zone.

## GPS-first startup

- A valid stored active location loads immediately into live mode without
  automatic GPS. Missing/invalid/corrupt active data opens
  `StartupLocationPage.qml` as the initial page; the main dial/Berlin
  calculations, day requests, and live timer stay stopped until a location is
  chosen.
- Startup GPS runs automatically once only when the startup page is visible and
  the app is active. Backgrounding, Cancel, page exit, or a competing choice
  invalidates the request; returning shows localized Retry/fallback controls
  without automatically re-requesting GPS.
- Offline city search, selection-only saved locations, and explicit `Continue
  with Berlin` are available as fallbacks. Startup completion validates and
  persists atomically before entering live mode with one day request and timer;
  failed writes keep the startup flow open. Saved-location edits are guarded
  while no active location exists, and corrupt saved bytes remain untouched
  until explicit reset on LocationsPage.
- Guarded startup trace for device verification:
  `SOLARCOMPASS_TRACE_STARTUP=1 sailjail -- /usr/bin/harbour-solarcompass
  >/tmp/startup.log 2>&1 &` emits `[startup-trace]` events for `day_request`,
  `live_timer_start`, `gps_request_start`, `gps_request_cancel`,
  `gps_request_result`, and `persist_failure` without coordinates.

## Localization and shared identifiers

- All user-facing text lives in QML and uses `qsTr`; count-bearing messages use
  Qt numerus forms (`%n`), e.g. the search result count in `components/SolarText.qml`.
  C++/FFI diagnostics are internal only; the UI maps typed error kind/detail
  identifiers to localized text in `SolarText.qml`.
- Stable cross-layer identifiers and non-text resources live in
  `src/solarids.h/.cpp` and are exposed to QML as `appConstants` from
  `src/main.cpp` by iterating `solarids::appConstantsEntries()` rows: enum tokens,
  settings keys (`active/*`, `saved_locations_json`, `settings.ini`), trace event
  names, window/indicator/dial colors, and theme icon URLs. Core-owned enum tokens
  are canonical in Rust and C++ switches are a checked mirror compared in
  `identifiers_smoke`; the resulting `appConstants` key/token table is validated
  there too, including a swapped-entry negative test. Add new identifiers/resources
  there (plus the host `identifiers_smoke` check); never put localized labels in
  persistence/wire identifiers.
- Updating translations:
  1. Add or change QML strings with `qsTr` (and `%n` with a plural count where needed).
  2. In the SDK/Qt environment from `apps/sailfish`, refresh both catalogs, e.g.
     `lupdate -no-obsolete qml -ts translations/harbour-solarcompass.ts translations/harbour-solarcompass-de.ts`
     (the base catalog is the source template; its entries stay unfinished).
  3. Fill real German translations in `translations/harbour-solarcompass-de.ts`
     in formal *Sie* register, including `<numerusform>` singular/plural forms,
     and clear all `unfinished` markers.
  4. Run `task i18n` from the repo root (offline checker + self-test): it fails
     on hard-coded QML/C++ user text, raw diagnostics, inline status/icon/color
     literals, named QML domain-logic regressions (angle normalization, arc/sweep
     math, polar reason branching, moved display rounding), incomplete/unfinished
     German translations, missing plural forms, or catalog/source drift.
  5. Commit the catalogs, run a clean `task build`, and confirm neither `.ts`
     file changes during the build; verify English/German on device and cover sizes.

## Build / test / deploy

From repository root:

```bash
task deps            # fetch host Rust dependencies (network once)
task test            # offline Rust workspace tests
task lint            # cargo fmt --check + clippy -D warnings
task smoke           # host C++ bridge (ffi-test) + state tests + identifiers
task i18n            # offline translation and identifier checks
task engine:setup    # one-time SDK build engine setup
task engine:deps     # optional: warm engine Cargo cache (network once)
task engine:rust     # cross-compile core + FFI for aarch64
task build           # sfdk build --prepare (clean git tree; commit first)
task check           # sfdk check after final RPM build
task deploy          # install RPM, kill/relaunch app on device
```

Or run `task -d apps/sailfish <task>`. `build` requires a clean git tree (commit
first). `DEVICE` defaults to `defaultuser@192.168.2.15`; set `JOLLA_SSH_PASSWORD`
in the environment for deploy (never commit secrets). After installing any new
Sailjail permission or RPM, relaunch the app (single-instance invoker may keep
the old process).

See `notes/harbour-packaging.md` for identity checklist, engine staging paths,
nested monorepo `sfdk` fallback, Harbour/Sailjail constraints, signing and
device-install gotchas.

## Known limitations

- aarch64 Sailfish devices + host tests only in MVP; armv7/i486/emulator package
  builds are deferred.
- Solar azimuths use True North. The live magnetic compass is foreground-only on
  the main page, requires device compass/accelerometer sensors, uses the active
  location's offline WMM2025 declination (valid 2025-2029 UTC; blackout/caution
  limits apply), and is estimate-only when the active location is remote from
  the phone's actual position. No background/cover compass.
- GPS uses the device's configured IANA time zone (shown in the header); a
  traveler with a stale device zone must fix the zone in Sailfish Settings.
  Empty/fixed-offset/Factory/unrecognized zones fail safely without replacing
  the previous selection.
- City search covers the embedded ~570 major cities, case folding only (no
  accent folding); GPS and saved locations cover arbitrary photopoints.
- Photographic windows crossing local midnight are reported unavailable
  (`crosses_midnight`); high-latitude/polar cases show explicit reasons.
- Solar elevation is geometric (unrefracted); sunrise/sunset threshold includes
  standard refraction + solar radius (`-0.833°`).
- Settings live in `QStandardPaths::AppConfigLocation/settings.ini` with active
  and saved keys separate; corrupt saved JSON is preserved until explicit reset.
- Release upkeep: update `rpm/harbour-solarcompass.spec` `Version`/`Release` and
  `%changelog`, then update the package/version identity and changelog text in
  `qml/pages/AboutPage.qml` to match. Verify the About page against the built
  RPM during final acceptance.
- Live current-time mode is session-only: fresh launches start live at the active
  location's current time and refresh at local minute boundaries (paused while
  backgrounded, refreshed on resume). Manual slider/date edits switch to scrubbed
  mode with an inline Reset to Now button; `Jump to Now` in the menu performs the
  same reset. Scrubbed state is not persisted across app restarts.
- The cover is an activation-time snapshot with no background timer/KeepAlive;
  it updates when the cover activates or the app resumes and can age while the
  cover stays on screen.
