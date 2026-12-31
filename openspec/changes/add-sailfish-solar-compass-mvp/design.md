# Design

## Context

See `proposal.md` for motivation and scope. This is a greenfield repository whose
only existing content is a README, so the design must establish the monorepo
layout, core/FFI boundary, and Sailfish packaging from scratch. The sibling
`../sailfish-app` project provides proven Sailfish patterns: qmake + C++ Qt glue,
`sfdk` + Docker build-engine cross-compilation of a Rust staticlib using `cxx`,
QSettings/INI persistence under `QStandardPaths::AppConfigLocation`, Taskfile
tasks, Harbour/RPM packaging, and offline Rust tests. Its review-learnings also
record Qt 5.6.3, Sailjail, FFI epoch, translation and device-install gotchas.

Constraints and confirmed decisions:
- Sailfish implementation is native Silica QML (QtQuick 2.0 / Sailfish.Silica 1.0), Qt 5.6.3 target.
- Calculations must be 100% offline and use True North; no Internet permission.
- The same Rust core must be reusable later by Android and iOS apps.
- MVP location inputs: device GPS, offline city search, saved locations.
- Time is interpreted and displayed in the selected location's IANA time zone.
- True North only; magnetic declination and toggle are deferred.
- MVP targets aarch64 Sailfish devices plus host x86_64 Rust/C++ tests; armv7,
  i486/emulator packaging, and armv7 cross-builds are deferred.
- Full `solunatus` is not a dependency: it unconditionally pulls
  `reqwest`/OpenSSL/TLS/TUI/CLI crates. Use a minimal MIT-attributed vendored
  subset of its solar helpers and city data instead, with numerical fixes.
- Apply the sibling project's review-lessons: typed FFI errors, explicit
  availability/reasons instead of sentinels, sandbox-writable persistence with
  explicit sync and status checks, reset/notify transitions on selection changes,
  independent async request state, offline test seams, achievable task ordering,
  no silent overwrite of corrupt data, and device install/relaunch checks.

## Goals / Non-Goals

**Goals:**
- One platform-neutral Rust crate (`solar-core`) owning astronomy, local-date
  time-zone semantics, hour-window solving, location validation, city search,
  and saved-location serialization, with only lightweight pure-Rust dependencies.
- Thin Sailfish-only FFI crate + C++ controller + QML page, with future
  Android/iOS apps adding their own `apps/<platform>/` directories and FFI
  crates against `solar-core`.
- Deterministic offline host tests for accuracy, DST/local-day behaviour, polar
  and grazing cases, city search, validation, serialization, and async
  supersession state.
- Buildable/signable Sailfish RPM `harbour-solarcompass` (aarch64) with a
  cross-build script, deploy task, lupdate-checked German translations, packaged
  MIT attribution, and documented limitations.

**Non-Goals:**
- Android/iOS implementations (layout/dependency direction only).
- Magnetic declination, device-compass sensors, moon data, weather, online
  geocoding/search, notifications, active cover, sharing/export.
- armv7/i486/emulator package builds; per-second UI updates; accent-folded city search.

## Decisions

### Repository, workspace, and dependency footprint

```text
Cargo.toml                       # workspace: core, apps/sailfish/rust; shared profiles
Cargo.lock                       # committed, staged into SDK engine
core/                            # solar-core: pure Rust library, no FFI/platform deps
  Cargo.toml
  src/lib.rs
  src/error.rs                   # CoreError + stable ErrorKind incl. SkippedDate
  src/astronomy.rs               # local-day bounds, events, windows, solver, public API
  src/vendor/solunatus/
    mod.rs                       # minimal Location/julian/normalize helpers (patched)
    sun.rs                       # NOAA solar position (patched, geometric elevation)
    units.rs                     # degree/radian helpers (patched normalization)
  src/time.rs                    # IANA wall-clock resolution, DST metadata, local_now
  src/location.rs                # Location validation, saved JSON, city search
  data/urban_areas.json          # 570-city database extracted from solunatus (MIT)
  THIRD_PARTY_NOTICES.md         # solunatus MIT license/copyright/attribution
  README.md
  tests/                         # offline fixtures/integration tests
apps/sailfish/
  harbour-solarcompass.pro
  Taskfile.yml
  src/main.cpp
  src/solarcontroller.h/.cpp     # QObject glue: properties, GPS, threading, QSettings
  src/solarstate.h/.cpp          # Qt-free request supersession/day-key state (host-testable)
  qml/                           # Silica QML pages/components (all listed in DISTFILES)
  rust/                          # solar-sailfish-ffi crate + engine scripts/smoke
    Cargo.toml
    build.rs
    src/lib.rs
    engine-setup.sh
    engine-build.sh
    include/                     # generated headers (gitignored)
    target/                      # host/engine artifacts (gitignored)
    smoke/                       # host C++ bridge + state smoke tests
  rpm/, icons/, translations/, notes/, README.md
docs/review-learnings.md
AGENTS.md
Taskfile.yml                     # root forwarding tasks (delegates to apps/sailfish)
```

- Create **stub manifests/files for both workspace members** (`core` and
  `apps/sailfish/rust`) in task 1.1 so `cargo metadata`/`cargo test -p solar-core`
  can resolve the workspace before the bridge implementation exists. The stub FFI
  crate must not invoke `cxx_build` yet (or host `g++` is documented as a
  prerequisite); the cxx build starts in task 4.1.
- `solar-core` dependencies: `chrono` (`std`, `serde`, no `clock` feature),
  `chrono-tz`, `serde` (derive), `serde_json`. No `solunatus`, `anyhow`,
  `fuzzy-matcher`, or other runtime crates. The vendored
  solunatus files are copied as modules under `src/vendor/solunatus/`, keep the
  MIT license text and attribution, and are limited to solar position/units/
  Julian helpers (no moon/calendar/CLI/TUI/network/AI modules). Remove unused
  helpers and map vendored `Result<_, String>` errors to `CoreError`. City JSON
  keeps its attribution; `THIRD_PARTY_NOTICES.md` is shipped in the RPM.
- **Vendored numerical fixes are required, not optional:** clamp `sin_alt` to
  `[-1.0, 1.0]` before `asin`; short-circuit exact poles (`cos(lat).abs() < eps`)
  and zenith (`cos(alt).abs() < eps`) to `0°` azimuth while preserving elevation;
  normalize azimuth with `rem_euclid(360.0)` plus `if az >= 360.0 { 0.0 }` so tiny
  negative angles never return `360.0`; include fractional seconds from
  `nanosecond()` in Julian day and true solar time so bisection is not quantized
  to whole seconds; import needed traits explicitly instead of relying on
  `use super::*` re-exports.
- `solar_position` returns **geometric (unrefracted) elevation** and clockwise
  True North azimuth. All specs, fixtures, README, and threshold logic use
  geometric elevation; sunrise/sunset uses the `-0.833°` threshold (standard
  refraction + solar radius) and photographic thresholds use `-6°`/`-4°`/`+6°`.
  Fixtures must not mix in NOAA apparent/refracted elevation columns.
- City search is our own small `location.rs` function: parse the embedded JSON
  once via `std::sync::OnceLock` into `City { name, lat, lon, tz, country, state }`,
  format `"Name, State, Country"` / `"Name, Country"` like solunatus, and match
  case-folded (case folding only, not accent folding) fragments. Trimmed empty
  queries return no results. Deterministic ordering: exact/prefix matches first,
  then `(name, country, state)`. Duplicate names (Portland, etc.) stay distinct
  by context; 21 non-ASCII names (e.g. `Zürich`, `São Paulo`) require accented
  queries. This is a ~570-major-city gazetteer limitation, documented.
- Location names are trimmed/canonicalized on construction; non-empty and
  case-insensitively unique among saved locations. IANA zones validated through
  `chrono_tz`; `UTC`/`Etc/UTC` accepted, empty/`Factory`/fixed-offset/unrecognized
  IDs rejected. Day-result identity uses `(lat, lon, tz, date)`, not display name,
  so renaming the active saved location does not discard an in-flight calculation.
- Workspace profiles live at the root: release uses `opt-level = "s"`, LTO, and
  **`panic = "unwind"`** (required for catchable FFI panics).
- Future Android/iOS add `apps/android/rust` and `apps/ios/rust` depending on
  `../../../core`; core never depends on an app/FFI crate.

### Astronomy engine and local-day semantics

- **Local-day bounds:** find the first UTC instant whose local civil date in the
  location's IANA zone equals the selected date, and the first instant whose local
  date is **strictly greater** than the selected date (not blindly "next date",
  so the day before a skipped date still works, e.g. `Pacific/Apia` 2011-12-29
  ends at the first instant of 2011-12-31). Search within a concrete UTC bracket
  around local midnight covering UTC−12 through UTC+14 plus DST transitions
  (`[utc_midnight(date) - 15h, utc_midnight(date) + 39h]`), using monotonic local
  date refinement rather than assuming midnight exists. If no instant maps to the
  selected civil date, return `ErrorKind::SkippedDate`. Event ordering is compared
  by UTC instants; local times/offsets are kept for presentation. Supported
  dates are `1900-01-01..2100-12-31`; outside that range return typed
  `InvalidInput` (pre-1900 LMT transitions are explicitly out of scope).
- **Event/window solver:** sample elevation across the exact local-day interval
  at 5-minute resolution, detect sign changes, and locate/refine local
  maxima/minima both at sample points and strictly inside every sampling interval
  (including the first/last intervals near local midnight, golden-section
  refinement) before deciding a threshold is absent. Bracket rising and falling branches separately and bisect to ~1
  second. Do not assume two crossings exist or that a day-boundary extremum is
  solar noon.
  - Sunrise/sunset threshold: `-0.833°`; include azimuth at each event instant.
    Unavailable reasons: `always_above` (polar day) or `always_below` (polar night).
  - Solar noon: highest refined interior elevation maximum in the local day
    (earliest on tie). At exact poles with no interior maximum it is unavailable
    with reason `no_daily_extremum`.
  - Photographic thresholds: `-6°`, `-4°`, `+6°`. Partition the day at refined
    solar noon: morning crosses before noon, evening after noon. Morning chains
    use rising `-6→-4` (blue) and `-4→+6` (golden); evening chains use falling
    `+6→-4` (golden) and `-4→-6` (blue). Require chronological crossings with
    window duration ≥ 1 s; when multiple same-direction chains exist in a
    half-day, pick the earliest valid chain. Crossings outside their half-day are
    not assigned to the selected date.
  - Availability carries an explicit `AvailabilityReason` enum (shared across
    FFI): `always_above`, `always_below`, `not_crossed`, `tangent`,
    `crosses_midnight`, `no_daily_extremum`. Tangency means a threshold touch
    within `1e-4°` or a window shorter than `1 s`. Windows during polar twilight
    are found even when sunrise/sunset is absent. Windows not fully contained in
    the local day are unavailable with `crosses_midnight`. Tangency, grazing and
    multiple-crossing cases are validated against a finer independent reference
    scan in tests.
- **Wall-clock and DST semantics:** resolve selected local date+minute through
  `chrono_tz`. `Single` maps directly; `Ambiguous` manual selection chooses the
  earliest occurrence; `None` (spring-forward gap) shifts forward to the first
  valid local time and returns adjustment metadata. Batch results include
  requested local time, resolved local time, resolved UTC instant/offset, and
  `TimeResolutionKind` (`exact`, `ambiguous_earliest`, `gap_shifted`). "Jump to
  Now" passes the actual current UTC instant directly so the second occurrence
  of an ambiguous wall time is never re-resolved to the earlier one. Manual
  slider scrub clears any preserved explicit instant and re-resolves wall time.
  FFI DTOs carry resolved instant/offset and resolution kind to the UI.
- **Accuracy/edge conventions:** fixtures record NOAA/USNO source/version and
  numeric tolerances (`0.5°` angular circular difference for azimuth/geometric
  elevation, `2 min` for event/window times). Exact poles/zenith return finite
  values with `0°` azimuth convention and valid elevation (no NaN/panic).
  Reference fixtures cover cardinal directions, Berlin/Tallinn, equinox/solstice,
  independent geometric-elevation-at-noon and expected photographic-window
  times, polar day/night, polar twilight, grazing peaks inside midnight sampling
  intervals, short/multiple crossings, one-event days, 25-hour DST and sub-hour
  transitions, UTC+14/UTC−11, skipped dates, long clock gaps (Vostok), the day
  before a skipped date (`Pacific/Apia` 2011-12-29/30), and out-of-range dates.

### Location, city search, and persistence

- `Location { name, lat, lon, tz }` validated in core: `lat ∈ [-90,90]`,
  `lon ∈ [-180,180]`, trimmed non-empty canonical name, parseable IANA
  `chrono_tz::Tz`.
- City search uses the embedded 570-city database offline as described above;
  GPS and saved locations cover arbitrary photopoints.
- Saved locations: core validates names case-insensitively unique after trim,
  supports create/rename/delete, and serializes versioned JSON
  (`{"version":1,"locations":[...]}`). Invalid/corrupt/wrong-version payloads are
  rejected as a whole with typed errors (no partial list). Renaming the active
  saved location updates the active display name. Deleting the active saved
  location keeps the current location valid as an unsaved active location.
  Failed writes preserve previous in-memory and persisted state.
- Sailfish persistence: `main.cpp` sets organization/application names **before**
  constructing `SolarController`; `SolarController` creates the config directory
  and stores active location under its own keys and saved locations under a
  separate `saved_locations_json` key in
  `QStandardPaths::AppConfigLocation/settings.ini` (QSettings IniFormat).
  All state changes write a complete temp INI (`settings.ini.tmp`) via QSettings,
  check status, then atomically `rename()` it over `settings.ini` and republish
  the QSettings reader; a failed write leaves in-memory state untouched and never
  leaves pending keys that a later sync could apply (active + saved rename commit
  together). Corrupt saved bytes are never silently overwritten: switching
  locations/active keys preserves them, and an explicit confirmed Save/Reset is
  required before replacing them. Missing/malformed/non-numeric/invalid active
  selection opens the dedicated startup location flow (see
  `add-gps-first-startup`) with no stale numeric state; Berlin (`52.52, 13.405`,
  `Europe/Berlin`) is used only if the user explicitly chooses Continue with
  Berlin. Location selection returns success to QML so the picker/startup flow
  stays open on persistence failure. Initial date/minute are computed via
  `local_now(activeTz, now)` (not device time zone).
- GPS stays in C++ `Qt Positioning` on the controller's event-loop thread:
  `QGeoPositionInfoSource::requestUpdate()` is already asynchronous and must not
  be moved into `QtConcurrent::run` (workers lack the event loop for signals/
  timers). Accept only valid coordinates with a valid fresh timestamp: reject
  hints older than ~30 s and reject future timestamps beyond a small clock-skew
  allowance (`timestampMs <= now + skew`); invalid/missing-coordinate/timestamp
  fixes also schedule the bounded retry instead of idling until the deadline. Use an app-owned single-shot ~15 s
  deadline; an early provider `updateTimeout` is advisory and triggers a bounded
  re-request after ~500 ms backoff within remaining time (avoids GeoClue
  spinning). Clean up/cancel the source and timer on replacement, leaving
  `LocationsPage.qml` (`status !== PageStatus.Active && !== Activating`),
  app state leaving `Qt.ApplicationActive`, and terminal outcomes. Permission
  denied/revoked or unavailable positioning shows retry/Settings guidance; no
  coordinates are logged. Device zone comes from
  `QTimeZone::systemTimeZoneId()` and is validated by core (`UTC`/`Etc/UTC`
  accepted; empty/fixed-offset/`Factory`/unrecognized rejected) without replacing
  the previous valid selection. The MVP assumption (device zone may differ from a
  traveler's actual location zone) is documented and the active IANA zone is
  always visible.

### Sailfish FFI bridge and async controller

- Crate `apps/sailfish/rust` (`solar-sailfish-ffi`, `staticlib`+`rlib`) uses
  `cxx` namespace `solarcompass`; `build.rs` copies generated headers to
  `apps/sailfish/rust/include/` like the sibling project. Exports: `compute_day`,
  `sun_at`, `local_now`/explicit-instant conversion, `search_cities`, location
  validation, saved JSON load/encode. All entry points return **non-throwing
  value DTOs** with `cxx` shared enums for `ErrorKind`, `AvailabilityReason`,
  and `TimeResolutionKind` (no magic strings and no sibling-style `Result` +
  `e.what()` error-kind round-trip). DTOs include availability flags/reasons,
  resolved instants/offsets, adjustment/resolution kinds, sunrise/sunset
  azimuths, and explicit nullable fields (no sentinels).
- Every exported entry point wraps work in `catch_unwind` and returns a defined
  `internal` error DTO on panic; release profile keeps `panic = "unwind"`. A
  test-only panic-injection seam is gated behind a separate `ffi-test` feature
  bridge module or `extern "C"` test hook (avoid conditional shape inside the main
  `#[cxx::bridge]`), so `task smoke` builds with `--features ffi-test` while
  `engine-build.sh` builds without that feature. Invalid input tests only
  exercise validation.
- Async requests have **independent generations and loading/error state** for
  GPS, city search, and day calculation. Day results are keyed by
  `(lat, lon, tz, date)`, applied only if still current, and the sun
  indicator/readout always evaluate the latest selected minute (an async day
  completion must not restore an older minute). Search results are invalidated
  on clear/selection. Put this supersession/day-key logic in a Qt-free
  `solarstate.h/.cpp` helper with a host C++ smoke test covering delayed
  completions, newer query/date/location supersession, and late day results.
  Blocking core calls (`compute_day`, `search_cities`) run via `QtConcurrent::run`
  with results marshalled back to the GUI thread; `sun_at` per-minute math is
  trivial and stays on the UI thread.
- `SolarController` exposes property groups with complete NOTIFY signals for both
  specific fields and derived lists; location selection clears stale search/day
  results and shows loading until the new snapshot arrives. On aarch64 Qt 5.6.3,
  cast 64-bit FFI epoch values to `qlonglong` before wrapping in
  `QVariant`/`QVariantMap`, and avoid Qt 5.7+ APIs.
- Programmatic slider updates during `Jump to Now` are guarded so they do not
  trigger manual-scrub resolution and wipe the preserved exact instant; switching
  dates clears the preserved instant; a spring-forward gap keeps the slider on the
  requested minute while showing the resolved-time notice.

### QML UI architecture

- `harbour-solarcompass.qml` has `ApplicationWindow` with `CompassPage.qml` as
  initial page; no cover in MVP. Every new QML file is added to `DISTFILES` in
  `harbour-solarcompass.pro` so it is packaged.
- `CompassPage.qml` uses `SilicaFlickable` so `PullDownMenu` and scrolling work:
  - `PageHeader` title `Solar Compass`, description with name, coordinates,
    date, and visible IANA time zone.
  - `PullDownMenu` with `Select location`, `Switch date`, `Jump to Now`.
  - `CompassDial.qml` (`Canvas`) draws cardinal ticks/letters, four colored arc
    wedges, radial sun indicator (distinct below-horizon style drawn with manual
    dashes because Qt 5.6 Canvas has no `setLineDash`), and center readout.
    Canvas `0 rad` points East, so True North `0°` is drawn at
    `(azDeg - 90) * Math.PI / 180`; every `onPaint` calls `clearRect` and guards
    `width <= 0 || height <= 0`; call `requestPaint()` on data/geometry/theme
    changes. Wedge sweep is a short signed wrap in `(-180, 180]` with the arc
    anticlockwise flag, so southern-hemisphere windows do not wrap ~360° and
    north crossings work in both directions.
  - `Slider` `0..1439`, step 1, `HH:MM` label. Time notices branch on
    resolution kind: gap -> "does not exist; using resolved time (offset)",
    ambiguous -> "occurs twice; using first occurrence (offset)", explicit
    Jump-to-Now -> "current instant (offset)" so preserved offset stays visible;
    manual scrub clears preserved exact instant; horizontal slider drag must not
    be stolen by vertical flick/pull-down on device.
  - Schedule summary with `DetailItem`s (`label` property in Silica):
    sunrise/sunset show `HH:MM · azimuth°`; four windows show time and azimuth
    ranges; unavailable rows show the reason. Header description shows name,
    coordinates and date; a separate label shows the visible IANA time zone
    (avoids truncation on long names).
  - Footer `Label`: `Azimuths relative to True North`.
  - UX polish (Gemini Helium review): dial uses non-overlapping radial bands
    (cardinal labels outside the outer ring, light-hour wedges in a dedicated
    track, sun marker/shaft starting outside the center readout safe zone with a
    wedge-track alignment tick); time shown once above the slider with
    `00:00`/`23:59` edge markers; schedule uses left/right event rows and
    two-line window rows with color pills from the dial palette (wrapping
    gracefully); GPS/Cancel controls flow-wrap for long German labels.
- `LocationsPage.qml` (opened by `Select location`): GPS action with progress,
  timeout/error, retry/settings guidance, and enabled Cancel; selecting a city or
  saved location while GPS is busy cancels GPS and proceeds; search field kept
  outside replaced list headers/overlays and above overlays for full typing; city
  result list with context; saved list with select/rename/delete; save-current
  name dialog; cancels GPS when page becomes inactive or app backgrounds.
- `Switch date` uses `DatePickerDialog` from `Sailfish.Silica 1.0` (not a
  separate `DatePickerDialog 1.0` import). Its `year`/`month`/`day` properties
  are read-only; set its writable `date` to a local-noon JS Date for initial
  selection and read `year`/`month`/`day` on accept (no `title` property).
- Icon-only controls use `Accessible.role: Accessible.Button` and
  `Accessible.onPressAction`. Loading/error UI distinguishes GPS, search, and day
  states; stale results never replace current valid values with zeros.
- `sailfishapp_i18n` runs `lupdate` during builds, so `.ts` files may be dirtied
  during UI tasks until task 6.4 finalizes real German translations (no
  `type="unfinished"`); clean-tree build must leave the German catalog unchanged.

### Build, packaging, and offline verification

- Workspace staging/build: commit `Cargo.lock`. `engine-build.sh` stages
  `Cargo.toml`, `Cargo.lock`, `core/`, and `apps/sailfish/rust/` into
  `/home/mersdk/ws-rust`, **clearing only those staged sources while preserving
  `$WS/target`** for incremental builds, and chowns the workspace parent
  directories (`$WS`, `$WS/apps`, `$WS/apps/sailfish`) as well as staged files so
  Cargo can create `$WS/target` on fresh engines. `engine-setup.sh` creates
  `/home/mersdk/cross-tools/bin` before `docker cp` and lets rustup fail loudly;
  both scripts use `grep ... || true` inside container discovery under
  `pipefail` so their explicit container-not-found diagnostic runs. `engine:rust`
  precondition checks the cross wrapper inside the engine. Build with
  `CARGO_TARGET_DIR=/home/mersdk/ws-rust/target`; artifact is
  `$WS/target/aarch64-unknown-linux-gnu/release/libsolar_sailfish_ffi.a`, copied
  back to `apps/sailfish/rust/target/aarch64-unknown-linux-gnu/release/`.
  Generated headers come from `$WS/apps/sailfish/rust/include` (build.rs source
  header `solar-sailfish-ffi/src/lib.rs.h`), copied to
  `apps/sailfish/rust/include/`. qmake links those exact paths with
  `-ldl -lpthread -lrt -lm`.
- Container Cargo cache: host `task deps` only populates the host cache. Either
  document that first `task engine:rust` may fetch crates inside the engine
  (network available during setup) or add an `engine:deps` fetch step; offline
  verification commands apply to host/test runs after `task deps`. Do not forward
  sibling `WASSERSPIEGEL_API` or add `libkeepalive`.
- Nested build risk: sibling `sfdk build --prepare` runs from git root with
  `rpm/*.spec` at root. Running from `apps/sailfish/` in a monorepo may cause
  `sfdk` to archive git root and break `%setup -q -n %{name}-%{version}`/qmake
  paths. The early clean-tree build task validates this; documented fallback is
  to adjust the spec `%setup`/subdirectory or add an explicit archive/staging
  step so the nested project builds deterministically.
- Taskfiles: root `Taskfile.yml` forwards to `apps/sailfish/Taskfile.yml`
  (or documented `task -d apps/sailfish`). `task deps` (and optional
  `engine:deps`) performs fetching separately; `task test` and `task lint` run
  offline with `cargo ... --workspace --locked --offline` once dependencies are
  cached. `task smoke` builds with `--locked --offline --features ffi-test`
  (linking `-lm`/`-lrt` if needed) and runs host C++ bridge + Qt-free state
  tests. `task build` uses `sfdk build --prepare` from the nested app directory
  (clean git tree required), `task check` runs after the final RPM is produced.
  `task deploy` selects the latest non-debug RPM explicitly, pipes
  `JOLLA_SSH_PASSWORD` over stdin (never interpolated into a remote shell
  string), matches `/usr/bin/harbour-solarcompass` by anchored full command line
  (process name is truncated to 15 chars), verifies the old process exited before
  relaunching, and launches with `invoker -n`. Relaunch after any Sailjail
  permission change.
- qmake target `harbour-solarcompass` (`QT += concurrent positioning`,
  `CONFIG += sailfishapp c++17 exceptions`, `sailfishapp_i18n`); all QML files in
  `DISTFILES`; no network modules. RPM v0.1, `Requires: sailfishsilica-qt5`,
  BuildRequires sailfishapp/Qt5 Core/Qml/Quick/Concurrent/Positioning +
  desktop-file-utils (no `libkeepalive`); desktop `[X-Sailjail]
  OrganizationName=org.timgluz`, `ApplicationName=harbour-solarcompass`,
  `Permissions=Location` only; explicit stripping; icons at 86/108/128/172 px;
  `THIRD_PARTY_NOTICES.md` packaged under `%doc` or `%{_datadir}/%{name}` for
  MIT notice redistribution. German translations run through `lupdate`, have no
  `type="unfinished"` entries, and a clean-tree build must leave them unchanged.
- Docs: root README (architecture, offline/True North, commands, limitations),
  `apps/sailfish/README.md`, `notes/harbour-packaging.md`, `AGENTS.md`, and
  adapted `docs/review-learnings.md` including Qt 5.6.3, Sailjail, FFI epoch,
  accessibility, install/relaunch and translation gotchas.

## Risks / Trade-offs

- **Vendored solunatus maintenance/accuracy** → keep the subset small, attributed,
  and patched as specified; pin source version (0.2.0) in notices; reference
  fixtures and geometric-elevation tolerance tests; swapping to `spa`/`sun`
  remains possible behind unchanged `solar-core` API.
- **Vendored city DB is only ~570 major cities, case-fold only** → label as
  offline major-city search, document no accent folding; expansion is a later
  data change.
- **Historical dates outside 1900..2100** → explicitly unsupported with typed
  `InvalidInput` error to avoid pre-1900 LMT offset bracket errors.
- **High-latitude/grazing/multiple crossings and midnight windows** → explicit
  reasons, exact local-day bounds, solar-noon partitioning, earliest valid chains,
  tangency epsilon, and fixture tests; windows crossing local midnight remain
  unavailable in MVP.
- **GPS device-zone assumption can be wrong while traveling** → always show IANA
  zone; document limitation; invalid zone IDs fail safely.
- **Sailfish/GPS/GeoClue quirks** → event-loop source/timer, fresh/skew checks,
  500 ms retry backoff, cleanup on page/app lifecycle, device permission/timeout tests.
- **Async stale results** → independent generations, coordinate/timezone/date
  day keys, host-tested `solarstate`, latest-minute application, guarded
  programmatic slider updates.
- **Workspace/nested SDK build drift** → exact staged/artifact/header paths,
  preserved engine target, committed lockfile, container cache/network note,
  early clean-tree build test and documented `%setup` fallback.
- **QML/Silica runtime issues** → `SilicaFlickable`, Canvas angle/clear/size
  handling, explicit repaint, accessibility, device checks for typing/menu/
  slider/flickable conflict/azimuth wrap.
- **Persistence under Sailjail** → app identity before controller, directory
  creation, `QSettings::status()` checks, separate active/saved keys, no silent
  overwrite of corrupt data, restart verification.
- **Target architecture scope** → explicitly aarch64 device + host tests for MVP;
  emulator/armv7 deferred and documented.
