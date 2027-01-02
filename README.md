# Solar Compass

Offline-first sun position and photographic light planner for Sailfish OS, built
on a reusable platform-neutral Rust core for later Android/iOS apps.

## Repository layout

```text
core/                  # solar-core: pure Rust astronomy/location/time core (reusable)
apps/sailfish/         # Sailfish OS Silica QML + C++ controller + cxx FFI + RPM
docs/review-learnings.md
openspec/              # OpenSpec change artifacts/specs
Taskfile.yml           # root forwarding tasks
```

Future Android/iOS apps add `apps/<platform>/` with their own thin FFI crate
depending on `core/`; core never depends on platform code.

## Features (MVP)

- Offline sun azimuth and geometric elevation for a location and local time.
- Sunrise/sunset/solar noon times with True North bearings and photographic
  morning/evening blue-hour and golden-hour windows with start/end azimuths.
- Location selection: device GPS, offline city search (~570 major cities), and
  saved locations with per-location IANA time zones.
- Sailfish Silica main screen with compass dial/arcs, time slider, date picker,
  always-visible relative solar status (current/upcoming/past event or window),
  schedule summary, Jump to Now, and True North footer.
- Live magnetic compass needle on the main dial, fixed declination-adjusted
  Magnetic North tick/readout from offline WMM2025 (valid 2025–2029 UTC, active
  location/current instant), sensor/calibration/tilt trust indicators, and a
  refreshed dial (30° bearing labels, sun glyph, distinct needle).
- 100% offline calculations and search; no Internet permission. All solar
  azimuths use True North; the moving needle stays phone-relative. Reusable dial
  geometry, locale-free formatting rules, relative-status selection/ordering, and
  canonical enum tokens live in `solar-core`; QML remains drawing/layout/translation
  only. Target MVP: aarch64 Sailfish devices + host tests.

## Quick start

```bash
task deps            # fetch host Cargo dependencies (network once)
task test            # offline Rust workspace tests
task lint            # formatting + clippy
task smoke           # host C++ bridge + state tests + identifiers
task i18n            # offline translation and identifier checks
task engine:setup    # one-time SDK engine setup
task engine:rust     # cross-compile core + FFI staticlib
task build           # sfdk build --prepare (commit first; clean tree required)
task check           # sfdk check after final RPM build
task deploy          # install RPM and relaunch on device
```

See [`core/README.md`](core/README.md) for core API/accuracy/time-zone/city
search rules, [`apps/sailfish/README.md`](apps/sailfish/README.md) for UI/build
details, and [`apps/sailfish/notes/harbour-packaging.md`](apps/sailfish/notes/harbour-packaging.md)
for Harbour packaging, engine staging, nested build fallback, signing and device
gotchas.

## Continuous integration

`.github/workflows/ci.yml` runs on pull requests, pushes to `main`, and manual
dispatch with read-only permissions and concurrency cancellation:

- **Rust lint and tests** — `task deps`, `task lint`, `task test`.
- **Host smoke tests** — `task deps`, `task smoke`.
- **Offline i18n checks** — `task i18n` (checker self-test + repository check).
- **Sailfish SDK build and Harbour validation** — `scripts/ci/build-rust.sh`
  cross-compiles the Rust core/FFI for aarch64 in the pinned Sailfish OS
  5.1.0.11 platform SDK container; `scripts/ci/build-rpm.sh` builds the RPM,
  checks that the tracked translation catalogs stay unchanged, runs
  `rpmvalidation`, and verifies the `harbour-solarcompass-*.rpm` artifact.

Local equivalents are `task deps`, `task lint`, `task test`, `task smoke`,
`task i18n`, `task build`, and `task check`; CI uses container `mb2` and
`rpmvalidation`, while local `task check` runs the full-SDK `sfdk check`
suites.

## Attribution

Solar position formulas and the embedded city database are extracted from
solunatus 0.2.0 under the MIT License; see `core/THIRD_PARTY_NOTICES.md` and
`core/LICENSE-SOLUNATUS`. The notices are included in the RPM package.
