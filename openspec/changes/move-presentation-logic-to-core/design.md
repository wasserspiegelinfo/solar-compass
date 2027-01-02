# Design

## Context

See `proposal.md` for motivation and the capability deltas for the behavior contract.

Current state relevant to this change:
- `CompassDial.qml` computes day-arc state (polar day/night, full vs partial arc, noon-side sign flip, `90..270` clockwise heuristic), wedge shortest deltas, star exclusion from the day arc, and normalized sun/declination placement. Canvas paths, radii, colors, labels, and theme repaint logic are view concerns.
- `CompassPage.qml` computes declination rounding/near-zero/E-W text, needle heading rounding, sensor/calibration accessible strings, and resolution/occurrence wording selection. `SolarText.qml` holds translated label/duration/error mappings and localized text assembly.
- `SolarController` applies `QLocale` short time/date and decimal formatting (`formatLocalTimeFromIso`, `formatUtcOffset`, `formatCoordinates`, `formatDegrees`, `formatSignedDegrees`, `formatMinuteOfDay`).
- `apps/sailfish/src/solarstate.*` holds Qt-free C++ relative-status selection, schedule ordering, cover selection, live/startup state, and compass trust/filter state. `state_smoke.cpp` covers the relative-status and ordering behavior.
- `solar-core` currently contains astronomy, time resolution, location search/saved-location rules, declination, and typed errors/enums. Its dependency constraint is limited to `chrono`, `chrono-tz`, `serde`, and `serde_json`.
- `solarids.h/.cpp` maps FFI and C++ enums to stable tokens for QML; `scripts/check-i18n.py` validates translations, inline identifiers, colors, and `toFixed` usage offline. Qt target is 5.6.3/Silica.

## Goals / Non-Goals

**Goals:**
- Make `solar-core` the single implementation of dial geometry, display-rounding/sign rules, relative-status selection, schedule ordering, and canonical tokens for core-owned enums.
- Expose typed, value-only FFI results and keep QML limited to drawing/layout/colors/translation.
- Preserve existing visual output, selected-instance behavior, locale formatting, translations, permissions, and persisted data.
- Add offline Rust/C++ checks that catch behavior and token drift without the Sailfish SDK or network.

**Non-Goals:**
- Moving Sailfish sensor trust, live-session, startup, cover-window selection, settings persistence, or navigation state into core.
- Moving translated strings into Rust or generating QML translations from core.
- Changing the dial design, schedule wording, QML layout, or platform locale conventions.
- Adding new runtime dependencies (for example ICU or locale crates) to `solar-core`.

## Decisions

### 1. New core modules `dial`, `format`, `relative`, and token helpers

**Dial (`core/src/dial.rs`).** Compute geometry from typed day inputs (sunrise/sunset/solar-noon availability, reasons, azimuths, and window start/end azimuths):

```text
DialGeometry
  day_arc: none | full | Arc { start_azimuth_deg, sweep_deg }  // signed, + = clockwise
  wedges: map/list of WindowId -> { valid, start_azimuth_deg, delta_deg } // (-180, 180]
  sun_bearing_deg, declination_bearing_deg                      // normalized [0, 360)
  contains_azimuth(azimuth_deg) -> bool                         // day-arc membership
```

Rules are ported 1:1 from `CompassDial.qml`: polar day/night detection from both event reasons, both-events arc with noon-offset sign flip, partial arc with the solar-noon `90..270` clockwise heuristic, finite/availability filtering, and shortest signed wedge sweep in `(-180, 180]`. `DialGeometry` is computed once when a day snapshot is produced and returned in `FfiDaySnapshot` with typed FFI fields; the controller stores it and exposes it to QML. Sun/declination bearings are normalized helper results.

Angles are degrees clockwise from True North because that is the domain convention. QML keeps only the Canvas convention conversion `(azimuthDeg - 90) * π / 180`, `sweep < 0` as the Canvas anticlockwise flag, and `cos`/`sin` radial placement. **Alternative considered:** return Canvas radians/flags from core—rejected because it leaks one platform's drawing convention into the platform-neutral API.

**Star exclusion.** Stars stay drawing-layer deterministic art, but QML cannot test arc membership without modular angle normalization. Expose an FFI helper `dial_day_arc_contains(start_deg, sweep_deg, azimuth_deg)` and a controller `Q_INVOKABLE` wrapper; QML calls it per candidate star during background repaint. Repaints happen on data/theme/size changes rather than every compass sample, so call cost is negligible. **Alternative considered:** move star position/hash generation into core and return a filtered star list—rejected because star art belongs to the view; **alternative:** precomputed visibility mask—rejected as coupling core to view star count.

**Formatting (`core/src/format.rs`).** Core returns deterministic rules, not localized strings:
- canonical decimal text (ASCII digits, optional sign metadata, `.` separator, fixed decimal places) plus rounding for degrees (1 decimal), coordinates (4 decimals), signed degrees, and declination magnitude; platform adapters replace the decimal separator/sign presentation using `QLocale`;
- declination classification (`Unavailable`, `NearZero`, `East`, `West`) and magnitude; QML composes localized `E`/`W` and symbols;
- normalized rounded needle heading (`round() % 360`) and normalized azimuth helper;
- UTC-offset text (`UTC`, `UTC+02:00`, `UTC-09:30`, including historical second offsets rounded/represented consistently with current behavior);
- validated minute-of-day/local time parts. Add typed local-minute fields to FFI event/boundary/resolved-time DTOs (keeping `local_datetime` ISO string stable) so C++ builds locale short times without substring parsing; `formatMinuteOfDay` clamps/validates through core parts and renders with `QLocale`.

`Q_INVOKABLE` controller formatters remain as thin adapters (`QLocale` decimal separator/12h/24h/short date); QML keeps calling controller properties/methods. `dateText` stays platform `QLocale` formatting because date order/abbrev is locale-specific. **Alternative considered:** canonical strings everywhere—rejected because it would change English 12h and decimal-comma locale UX; **alternative:** locale options passed into core—rejected because it reimplements locale conventions in core.

**Relative selection/order (`core/src/relative.rs`).** Port `RelativeStatusKind`, `RelativeBoundaryKind`, `RelativeUnavailableReason`, selection, duration rounding `(delta_ms + 30_000) / 60_000`, half-open window priority, exact-boundary `justNow`, tie ranks, polar precedence, unavailable reason derivation, and `order_schedule_events` from `solarstate.*` into Rust with typed FFI input/output DTOs. `RelativeReason` in C++ is replaced by core `AvailabilityReason` or typed optional reasons in the FFI input. The controller builds inputs from existing day/sun data and refreshes its `QVariantMap` from the FFI result; the C++ selection/order implementation and related smoke code are removed after Rust/FFI parity is proven. **Alternative considered:** leave relative logic in C++—rejected per scope decision to make it reusable across platforms.

### 2. Canonical tokens with offline drift checks

Add canonical token methods in core for core-owned enums (errors/details, availability reasons, time resolution/occurrence, window IDs, relative kinds/boundaries/reasons, formatting classifications where applicable). Expose token lookup through FFI and:
- update `identifiers_smoke.cpp` to compare every C++ `solarids` token switch result against the Rust FFI token, failing offline on any mismatch;
- keep `solarids.cpp` returning stable `const char *` values for Qt-free C++/QML constant setup (runtime hot paths stay allocation-free), with Rust authoritative and the exhaustive check preventing drift;
- leave Sailfish-only compass sensor/trust, GPS, settings, trace, schema, icon, and color tokens in `solarids` with existing values;
- keep localized text in QML `qsTr` helpers; no translated strings move to core.

**Alternative considered:** runtime FFI token calls for every mapping—rejected for allocation/lifetime complexity with `const char *`; verification plus exhaustive FFI tests meets the single-source requirement.

### 3. Controller and QML integration

- Extend `FfiDaySnapshot`/`DayUiData` with typed dial geometry; expose `dialGeometry` (QVariantMap/fields) with day-change notifications. `CompassDial.qml` binds precomputed arc/wedges/bearings and calls the day-arc membership helper for stars; it no longer imports reason constants for polar detection or computes signed sweeps.
- Expose formatted/classified declination and needle-heading fields from the controller/core result; `CompassPage.qml` removes rounding/sign logic and keeps localized composition and accessibility sentences.
- Keep `relativeStatus` map shape and `NOTIFY relativeStatusChanged`; only its computation source changes to core/FFI. Keep `SolarText.qml` wording/plural/accessibility helpers.
- Ensure every invalidation path (day request/error/clear, sun update, location/date/startup/live refresh) refreshes derived geometry/status and emits the existing property groups; review against `docs/review-learnings.md`.
- Update `check-i18n.py` (with self-tests) to reject known QML domain helpers/patterns (`normalizeDegrees`, signed sweep/noon-offset/wedge-delta logic, polar reason branching, newly moved rounding helpers) while allowing `degToRad`, `cos`/`sin`, Canvas paths, and layout math. Use targeted patterns/name checks rather than broad arithmetic bans to avoid false positives on slider/UI math.

### 4. Specs, docs, and verification

Update `AGENTS.md`/`core/README.md` boundary notes and specs as described in the deltas. Add Rust unit tests for dial geometry (signed/counterclockwise, southern hemisphere, north wrap, partial/polar arcs, wedge clamping, membership), formatting rules (negative zero/rounding ties, near-zero declination, UTC half-hour/zero/negative/historical offsets, coordinate precision), and relative selection/ordering ported from `state_smoke.cpp` plus DST/pre-1970/missing-window cases. Extend `bridge_smoke.cpp` for new DTO/round-trip behavior and `identifiers_smoke.cpp` for token parity. Run full offline suite (`task test`, `task lint`, `task smoke`, `task i18n`, strict OpenSpec validation) and device visual/locale verification for dial arcs/stars/wedges, declination/needle readouts, relative status, and German/English formatting.

## Risks / Trade-offs

- [Per-star FFI predicate calls during dial repaint] → background repaint is infrequent (not per compass sample); verify on device and keep helper pure/tiny; fall back to a precomputed visibility mask only if profiling shows jank.
- [Porting relative selection could subtly change behavior] → port existing smoke cases 1:1 to Rust before deleting C++, add FFI smoke parity cases, and keep half-open/tie/rounding/DST/polar scenarios explicit.
- [Locale adapter could drift from current UX] → keep formatting rules separated from `QLocale` rendering, verify English 12h and German 24h/decimal-comma output and existing short-time/date behavior, and test negative zero/sign classification.
- [QML check false positives or missed domain math] → add self-tests for banned/allowed examples in `check-i18n.py`; rely on targeted helper names/patterns plus code review for unusual rewrites.
- [FFI/generated header ABI churn] → rebuild generated headers through the existing `task smoke`/`task build` flow; add fields/DTOs compatibly and keep existing settings/wire keys unchanged.
- [Behaviour change from moving token source] → keep all existing stable token strings unchanged; only source of truth changes, verified by exhaustive comparisons.
- [Translation catalog drift] → no planned user-visible wording changes; run `task i18n` and confirm catalogs remain stable after a clean build.

## Migration Plan

No persisted data, settings keys, FFI wire keys, permissions, or network behavior change. Implement core modules and tests first, add FFI DTOs/functions and smoke checks, wire the controller/QML while keeping existing behavior, remove ported C++/QML logic only after parity tests pass, then run the offline suite, strict validation, clean Sailfish build, and device verification. Rollback is installing the previous RPM; no data migration is required.
