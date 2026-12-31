# Solar Compass — Sailfish OS app

Native Sailfish OS (Silica QML + C++ Qt glue) front end for `solar-core`.
Shows sun azimuth/elevation, sunrise/sunset times and bearings, and
morning/evening blue- and golden-hour windows for a selected location and local
time. Fully offline; all azimuths are relative to True North (no magnetic
declination in MVP).

## Architecture

- `rust/` — `solar-sailfish-ffi` cxx bridge (`staticlib` + `rlib`) exposing
  non-throwing DTOs and shared enums (`ErrorKind`, `AvailabilityReason`,
  `TimeResolutionKind`, `WindowId`), with `catch_unwind` panic safety and a
  test-only `ffi-test` panic seam. `build.rs` generates headers into `rust/include/`.
- `src/solarstate.h/.cpp` — Qt-free independent request generations, day-result
  keying by `(lat, lon, tz, date)`, and latest-minute tracking (host-tested).
- `src/solarcontroller.h/.cpp` — QObject glue: properties/signals for QML, GPS on
  the controller event loop (fresh/skew checks, ~15 s deadline, 500 ms retry
  backoff, cleanup on page exit/backgrounding), QtConcurrent for day/search
  computation, QSettings persistence with explicit `sync()`/`status()` checks,
  separate active/saved keys, corrupt-data non-overwrite, Berlin fallback.
- `qml/` — `CompassPage.qml` (`SilicaFlickable`, `PullDownMenu`, `Slider`,
  schedule `DetailItem`s, `DatePickerDialog`), `LocationsPage.qml` (GPS/search/
  saved locations/dialogs), `components/CompassDial.qml` (`Canvas` with cardinal
  ticks, colored hour wedges, sun indicator, center readout).
- `rpm/`, `icons/`, `translations/`, `harbour-solarcompass.desktop` — Harbour
  package `harbour-solarcompass` v0.1 with `Permissions=Location` only; MIT
  notices packaged under `/usr/share/harbour-solarcompass/`.

## Build / test / deploy

From repository root:

```bash
task deps            # fetch host Rust dependencies (network once)
task test            # offline Rust workspace tests
task lint            # cargo fmt --check + clippy -D warnings
task smoke           # host C++ bridge (ffi-test) + state tests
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
- True North only; magnetic declination toggle is deferred.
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
- Live current-time mode is session-only: fresh launches start live at the active
  location's current time and refresh at local minute boundaries (paused while
  backgrounded, refreshed on resume). Manual slider/date edits switch to scrubbed
  mode with an inline Reset to Now button; `Jump to Now` in the menu performs the
  same reset. Scrubbed state is not persisted across app restarts.
