# Tasks

## 1. Core dial geometry

- [ ] 1.1 Add `core/src/dial.rs` and export typed dial geometry (day arc none/full/partial with signed start/sweep, window wedges with valid flag/start/shortest signed delta in `(-180, 180]`, normalized sun/declination bearings, and day-arc azimuth membership) implementing the current polar-day/night, both-events noon-offset, partial-arc noon-clockwise, finite/availability, and wrap rules; verify with `cargo test -p solar-core --locked --offline`.
- [ ] 1.2 Add Rust unit tests for dial geometry covering full/partial/no arcs, polar day/night, southern-hemisphere counterclockwise paths, north wrap, reversed windows, unavailable/non-finite terms, shortest-sweep boundary values, and day-arc membership inside/outside; document the API in `core/README.md` and verify with `task test` and `task lint`.

## 2. Core formatting rules

- [ ] 2.1 Add `core/src/format.rs` with locale-independent rules: canonical fixed-place decimal rounding for degrees (1), coordinates (4), and declination magnitude; signed-degree sign metadata; declination `Unavailable`/`NearZero`/`East`/`West` classification; normalized needle heading rounding; UTC-offset text including zero, half-hour, negative, and historical offsets; and validated minute-of-day/local time parts; verify with `cargo test -p solar-core --locked --offline`.
- [ ] 2.2 Add Rust tests for negative-zero/rounding ties, coordinate precision, near-zero threshold, UTC offset cases, needle normalization, and local time parts; document rule-vs-locale responsibility in `core/README.md` and verify with `task test` and `task lint`.

## 3. Core relative status and schedule order

- [ ] 3.1 Port `RelativeStatusKind`, `RelativeBoundaryKind`, `RelativeUnavailableReason`, `select_relative_status`, duration decomposition/flags, and `order_schedule_events` from `apps/sailfish/src/solarstate.*` into `core/src/relative.rs` using core event/window/reason types with no Sailfish dependencies; verify with `cargo test -p solar-core --locked --offline`.
- [ ] 3.2 Port the relative-status and schedule-order assertions from `apps/sailfish/rust/smoke/state_smoke.cpp` into Rust tests, covering half-open windows, current-window precedence, upcoming/event/window start, exact-boundary just-now/just-ended, ties, sub-minute and nearest-minute rounding, pre-1970 and DST overlap/gap instants, polar precedence with solar noon, missing/invalid windows, and chronological ordering; document the reusable API in `core/README.md` and verify with `task test` and `task lint`.

## 4. Canonical core enum tokens

- [ ] 4.1 Add canonical stable token methods in `solar-core` for core-owned enums used across the boundary (errors/details, availability reasons, time resolution/occurrence, window IDs, relative status/boundary/unavailable kinds, and formatting classifications as needed), preserving all current token strings unchanged; verify with Rust tests asserting every variant token and `task test`.
- [ ] 4.2 Extend FFI token lookup functions for those enums and update `apps/sailfish/rust/smoke/identifiers_smoke.cpp` to compare every C++ `solarids` switch result against the Rust token so any drift fails offline; verify with `task smoke` and `task i18n`.

## 5. FFI DTOs and bridge tests

- [ ] 5.1 Extend the cxx bridge in `apps/sailfish/rust/src/lib.rs` with typed dial geometry DTO fields on the day result (and day-arc membership helper), local-minute fields on event/boundary/resolved-time DTOs, relative-status event/window input and result DTOs, and formatting-rule functions; keep existing `local_datetime`/DTO fields compatible and wrap panics as before; verify with `cargo build -p solar-sailfish-ffi --features ffi-test --locked --offline`.
- [ ] 5.2 Extend `bridge_smoke.cpp` to verify dial arc/wedge fields and membership helper, local-minute equality with `local_datetime`, relative selection/order through FFI, formatting rule results (signed degrees/declination/UTC offset/coordinates/needle), and token lookups; verify with `task smoke` and inspect regenerated headers for expected typed fields.

## 6. Sailfish controller integration

- [ ] 6.1 Update `apps/sailfish/src/solarcontroller.h/.cpp` to store/transmit core dial geometry from day computation, expose it plus the day-arc membership wrapper and core-derived sun/declination/needle fields with correct NOTIFY signals, replace `formatLocalTimeFromIso` substring parsing with core local-minute/locale formatting, and route degree/coordinate/declination formatting rules through core while keeping `QLocale` separators and short time/date rendering; verify with a host build/review and English/German locale output checks.
- [ ] 6.2 Replace the controller's C++ relative-status selection and schedule ordering with FFI results, preserving the existing `relativeStatus`/`scheduleEvents` map shapes, field names, and invalidation/NOTIFY paths (day loading/error/clear, sun update, location/date/startup/live refresh); verify with `task smoke`, review of every invalidation path against `docs/review-learnings.md`, and unchanged `state_smoke` coverage moved to Rust.
- [ ] 6.3 Remove the ported C++ relative/order implementation and obsolete helper declarations from `apps/sailfish/src/solarstate.h/.cpp` and `state_smoke.cpp`, leaving Sailfish-only live/startup/cover/compass state intact; verify with `task smoke` and `task lint`-equivalent host compilation.

## 7. QML thinning, checks, and docs

- [ ] 7.1 Update `CompassDial.qml` to consume controller dial geometry and the day-arc membership wrapper, removing `normalizeDegrees`, day/polar arc reason logic, noon-offset sign flips, wedge delta clamping, and inline rounding while retaining Canvas drawing, polar placement, radii, colors, labels, and theme repaints; verify visual equivalence through source review of every state (polar day/night, partial/complete arcs, wrapped/southern wedges, stars) and `task i18n`.
- [ ] 7.2 Update `CompassPage.qml` and `SolarText.qml` to consume core/controller declination/needle fields and keep only localized text/plural/accessibility composition; remove QML rounding/sign/duration-decomposition domain helpers while keeping existing English/German wording; verify with `task i18n` and source review of all relocated helpers.
- [ ] 7.3 Extend `apps/sailfish/scripts/check-i18n.py` with targeted checks and self-tests that reject QML angle normalization, signed arc/sweep calculations, polar reason branching, and moved display-rounding helpers while allowing drawing `cos`/`sin`/radii math; verify with `python3 apps/sailfish/scripts/check-i18n.py --self-test` and `task i18n`.
- [ ] 7.4 Update architecture/boundary documentation (`AGENTS.md`, `core/README.md`, and relevant README notes) to describe solar-core owning dial geometry, formatting rules, relative selection/order, and canonical core tokens, with QML limited to drawing/layout/colors/translation; verify docs match implemented commands and module names.

## 8. Integration verification

- [ ] 8.1 Run the full offline suite (`task test`, `task lint`, `task smoke`, `task i18n`) and `openspec validate move-presentation-logic-to-core --strict`; verify all pass offline and confirm translation catalogs remain stable with no unfinished German entries.
- [ ] 8.2 Run a clean Sailfish build after commit (`task build`), verify generated headers/staticlib include the new bridges and QML/package contents are unchanged except intended source files, then check (`task check`).
- [ ] 8.3 On device, verify dial arcs/stars/wedges (including wrapped and southern/polar cases if available), sun/needle/declination readouts, relative status in live/scrubbed/different-locale modes, schedule order, and English/German formatting (12h vs 24h, decimal separators) match pre-change behavior; record results in change notes.
- [ ] 8.4 Review the finished implementation against `docs/review-learnings.md` (property-group invalidation/NOTIFY, typed identifiers, no sentinel epochs, locale/persistence stability, clean-build catalog stability) and record any reusable findings.

## Workflow follow-up

- Archive this change after review/acceptance and sync the new/modified capability specs into `openspec/specs/`.
