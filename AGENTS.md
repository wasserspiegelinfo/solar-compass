# Agent Guide

Read first:
- [`docs/review-learnings.md`](docs/review-learnings.md) — reusable lessons from reviews; apply to plans/code.
- [`openspec/config.yaml`](openspec/config.yaml) and `openspec/changes/` — specs, design, tasks.
- [`README.md`](README.md), [`apps/sailfish/README.md`](apps/sailfish/README.md), and
  [`apps/sailfish/notes/harbour-packaging.md`](apps/sailfish/notes/harbour-packaging.md) —
  build/deploy and Sailfish/Harbour constraints.

## Architecture

- `core/` — **solar-core**: platform-neutral Rust library (astronomy, local-day/DST
  resolution, offline city search, saved-location rules, day dial geometry, locale-free
  formatting rules, relative-status selection/schedule ordering, canonical enum tokens).
  Dependencies are limited to `chrono`, `chrono-tz`, `serde`, `serde_json`; solar formulas
  and city data are a minimal MIT-attributed vendored subset of solunatus 0.2.0 (see
  `core/THIRD_PARTY_NOTICES.md`).
- `apps/sailfish/` — Sailfish OS Silica QML app: thin cxx bridge (`rust/`), C++ controller
  (`src/solarcontroller.*`), Qt-free request state (`src/solarstate.*`), QML UI (`qml/`),
  RPM packaging (`rpm/`), icons, German translations. QML keeps drawing/layout/colors/
  localization only; domain normalization, sweeps, formatting rules, and relative status
  selection come from core/controller DTOs. `QLocale` localizes already-rounded values
  without re-rounding, and translations stay in QML.
- Future Android/iOS apps should add `apps/<platform>/` with their own thin FFI crate
  depending on `../../../core`; never add platform code to `core/`.

## Commands (from repo root or `apps/sailfish`)

```bash
task deps           # fetch host Cargo cache (network once)
task test           # cargo test --workspace --locked --offline
task lint           # cargo fmt --check + clippy -D warnings (offline)
task smoke          # host C++ bridge (ffi-test feature) + state tests
task engine:setup   # one-time SDK build-engine setup
task engine:deps    # optional warm engine Cargo cache (network once)
task engine:rust    # cross-compile core + FFI staticlib for aarch64
task build          # sfdk build --prepare (commit first; clean tree required)
task check          # sfdk check after final RPM build
task deploy         # install RPM and relaunch app on device
openspec validate add-sailfish-solar-compass-mvp --strict
```

## Workflow

- Use OpenSpec for changes; run strict validation before implementation.
- Keep tests offline and deterministic: no network, fixed fixtures/time zones.
- Apply `docs/review-learnings.md` (typed enums across FFI, explicit availability/reasons,
  preserved DST instants, independent async states, sandbox QSettings sync/status, Qt 5.6.3
  and Silica QML gotchas).
- Sailfish specifics: `task build` requires a clean git tree (commit first); `lupdate`
  rewrites `.ts` during builds; `DISTFILES` must list every QML file; `Permissions=Location`
  only (offline, no Internet).
