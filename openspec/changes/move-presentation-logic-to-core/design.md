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

**Dial (`core/src/dial.rs`).** Separate day geometry from live marker bearings because sun and declination update independently of the day snapshot:

```text
DayDialGeometry
  day_arc: DayArc = none | full | Arc { start_azimuth_deg, sweep_deg } // signed, + = clockwise
  wedges: map/list of WindowId -> { valid, start_azimuth_deg, delta_deg } // (-180, 180]
  contains_azimuth(day_arc, azimuth_deg) -> bool                          // typed arc membership
```

Day arc/wedge rules are ported 1:1 from `CompassDial.qml`: polar day/night detection from both event reasons, both-events arc with noon-offset sign flip, partial arc with the solar-noon `90..270` clockwise heuristic, finite/availability filtering, and shortest signed wedge sweep in `(-180, 180]`. `DayDialGeometry` is computed once when a day snapshot is produced and returned in `FfiDaySnapshot` with typed FFI fields; the controller stores it and exposes it to QML on `dayChanged`.

Sun and declination markers are NOT day-snapshot fields: the sun bearing is normalized from each sun result on `sunChanged` (same-day scrubs/live ticks must move the sun without recomputing the day), and the declination marker bearing is normalized from the live declination refresh on `declinationChanged` (the MN tick can move independently while scrubbed). The controller exposes these as separate marker fields with their existing NOTIFY groups, and QML repaints the relevant Canvas on each change.

Angles are degrees clockwise from True North because that is the domain convention. QML keeps only the Canvas convention conversion `(azimuthDeg - 90) * π / 180`, `sweep < 0` as the Canvas anticlockwise flag, and `cos`/`sin` radial placement. **Alternative considered:** return Canvas radians/flags from core—rejected because it leaks one platform's drawing convention into the platform-neutral API.

**Star exclusion.** Stars stay drawing-layer deterministic art, but QML cannot test arc membership without modular angle normalization. Expose an FFI helper `dial_day_arc_contains(day_arc, azimuth_deg)` taking the typed `DayArc` (not three loose numbers) and a controller `Q_INVOKABLE` wrapper; QML calls it per candidate star during background repaint. The contract preserves current `CompassDial.qml` endpoint behavior: `None` returns false, `Full` returns true, a positive sweep includes normalized offsets in `[0, sweep]`, a negative sweep accepts offsets `>= 360 + sweep` (start kept, end skipped), and a zero sweep returns false. Fixtures pin start/end endpoints, zero sweep, full-day, and no-arc. Repaints happen on data/theme/size changes rather than every compass sample, so call cost is negligible. **Alternative considered:** move star position/hash generation into core and return a filtered star list—rejected because star art belongs to the view; **alternative:** precomputed visibility mask—rejected as coupling core to view star count.

**Formatting (`core/src/format.rs`).** Core returns already-rounded structured rule results, not localized strings, and the adapter MUST NOT round again:
- rounded values for degrees (1 decimal), coordinates (4 decimals), signed degrees, and declination magnitude, plus sign/zero metadata; platform adapters format the already-rounded result through `QLocale` so locale digits, decimal separators, and minus signs are preserved rather than string-replaced;
- declination classification (`Unavailable`, `NearZero`, `East`, `West`) and rounded magnitude; QML composes localized `E`/`W` and symbols;
- normalized rounded needle heading (`round() % 360`) and normalized azimuth helper;
- UTC-offset text (`UTC`, `UTC+02:00`, `UTC-09:30`) matching current behavior, including truncating historical second offsets to whole minutes;
- validated minute-of-day/local time parts reusing `time::local_minute_of_day`. Add typed local-minute fields to FFI event/boundary/resolved-time DTOs (keeping `local_datetime` ISO string stable) so C++ builds locale short times without substring parsing; `formatMinuteOfDay` clamps/validates through core parts and renders with `QLocale`. Typed minutes distinguish absent time (empty display) from valid minute `0` (midnight).

Rounding parity is pinned by baseline tests before replacing implementations: current output for ties and negative zero (for example declination `-0.05°` in `CompassPage.qml` rounds to near-zero `MN 0.0°`, not `0.1° W`) and historical UTC offsets must remain identical. Add explicit `en_US` and `de_DE` checks for short dates, slider endpoints, schedule/DST times, saved coordinates on both location pages, and cover output. Host smoke does not compile the Qt adapter, so those assertions belong in a named Qt-backed SDK/device verification step.

`Q_INVOKABLE` controller formatters remain as thin adapters (`QLocale` decimal separator/digits/12h/24h/short date); QML keeps calling controller properties/methods. `dateText` stays platform `QLocale` formatting because date order/abbrev is locale-specific. **Alternative considered:** canonical strings everywhere—rejected because it would change English 12h and decimal-comma locale UX; **alternative:** locale options passed into core—rejected because it reimplements locale conventions in core.

**Relative selection/order (`core/src/relative.rs`).** Port `RelativeStatusKind`, `RelativeBoundaryKind`, `RelativeUnavailableReason`, selection, duration rounding `(delta_ms + 30_000) / 60_000`, half-open window priority, exact-boundary `justNow`, tie ranks, polar precedence, unavailable reason derivation, and `order_schedule_events` from `solarstate.*` into Rust with typed FFI input/output DTOs. `RelativeReason` in C++ is replaced by core `AvailabilityReason` or typed optional reasons in the FFI input. The controller builds inputs from existing day/sun data and refreshes its `QVariantMap` from the FFI result; the C++ selection/order implementation and related smoke code are removed after Rust/FFI parity is proven. **Alternative considered:** leave relative logic in C++—rejected per scope decision to make it reusable across platforms.

### 2. Canonical tokens with offline drift checks

Add canonical token methods in core for core-owned enums (errors/details, availability reasons, time resolution/occurrence, window IDs, relative kinds/boundaries/reasons, formatting classifications where applicable). Expose token lookup through FFI and:
- land the token FFI functions together with the relative/formatting bridge types in one compiling step so Rust exports and generated C++ headers exist together;
- extend the identifier smoke target to link the FFI static library (as `bridge_smoke` does) and compare every C++ `solarids` token switch result against the Rust FFI token, failing offline on any mismatch;
- keep `solarids.cpp` returning stable `const char *` values as a **checked mirror** of Rust (runtime hot paths stay allocation-free), with Rust authoritative and the exhaustive comparison preventing drift;
- move `main.cpp`'s `appConstants` token-map population into a Qt-free C++ table helper tested by `identifiers_smoke`, asserting every QML constant key maps to its expected canonical token (catching swapped entries such as `boundaryKind.sunrise` bound to the sunset token), and add a swapped-entry negative fixture to the check self-tests; `main.cpp` only wraps that table into `QVariantMap`;
- remove `relativeReasonFromAvailability` and other obsolete mapped helpers during the controller cutover;
- leave Sailfish-only compass sensor/trust, GPS, settings, trace, schema, icon, and color tokens in `solarids` with existing values;
- keep localized text in QML `qsTr` helpers; no translated strings move to core.

**Alternative considered:** runtime FFI token calls for every mapping—rejected for allocation/lifetime complexity with `const char *`; exhaustive FFI/map verification meets the single-source requirement.

### 3. Controller and QML integration

- Extend `FfiDaySnapshot`/`DayUiData` with `DayDialGeometry` (arc, wedges, membership helper) and expose it on `dayChanged`. Sun and declination marker bearings stay separate fields driven by `sunChanged`/`declinationChanged`; verify same-day scrubbing moves the sun without requesting the day and a declination refresh moves the MN tick independently.
- Use typed local-minute fields in both `updateSunForCurrentState` and `applyLiveCurrentEpoch` (the latter must stop slicing `resolved_local`); DST/occurrence notices use the resolved minute, missing times render empty, and valid minute `0` renders midnight.
- Expose formatted/classified declination and needle-heading fields from the controller/core result; `CompassPage.qml` removes rounding/sign logic and keeps localized composition and accessibility sentences.
- Keep `relativeStatus` map shape and `NOTIFY relativeStatusChanged`; only its computation source changes to core/FFI. Keep `SolarText.qml` wording/plural/accessibility helpers. Preserve the controller's explicit `m_dayDataReady` and selected-epoch gates: cleared/pending data shows loading, skipped dates show their typed error, and a successful but empty schedule shows unavailable. Add location/date rollover scenarios for those transitions.
- Ensure every invalidation path (day request/error/clear, sun update, location/date/startup/live refresh) refreshes derived geometry/status and emits the existing property groups; review against `docs/review-learnings.md`.
- Update `check-i18n.py` (with self-tests) to catch named QML domain-logic regressions (`normalizeDegrees`, signed sweep/noon-offset/wedge-delta logic, polar reason branching, moved rounding helpers) while explicitly allowing `degToRad`, `cos`/`sin`, Canvas paths, radii/layout math, slider `Math.round` input handling, and `SolarText` plural assembly as positive fixtures. Use targeted patterns/name checks rather than broad arithmetic bans; the architectural boundary itself stays enforced by spec/review, and the checker documents named regressions.

### 4. Specs, docs, and verification

Update `AGENTS.md`/`core/README.md` boundary notes and specs as described in the deltas. Add Rust unit tests for dial geometry (signed/counterclockwise, southern hemisphere, north wrap, partial/polar arcs, wedge clamping, membership), formatting rules (negative zero/rounding ties, near-zero declination, UTC half-hour/zero/negative/historical offsets, coordinate precision), and relative selection/ordering ported from `state_smoke.cpp` plus DST/pre-1970/missing-window cases. Extend `bridge_smoke.cpp` for new DTO/round-trip behavior and `identifiers_smoke.cpp` for token parity. Run full offline suite (`task test`, `task lint`, `task smoke`, `task i18n`, strict OpenSpec validation) and device visual/locale verification for dial arcs/stars/wedges, declination/needle readouts, relative status, and German/English formatting.

## Risks / Trade-offs

- [Per-star FFI predicate calls during dial repaint] → background repaint is infrequent (not per compass sample); verify on device and keep helper pure/tiny; fall back to a precomputed visibility mask only if profiling shows jank. Endpoint semantics are pinned against the current typed arc fixtures.
- [Porting relative selection could subtly change behavior] → port existing smoke cases 1:1 to Rust before deleting C++, add FFI smoke parity cases for half-open/tie/rounding/DST/polar and exact-boundary precedence, and verify controller cleared/error/empty-schedule rollover gates separately.
- [Locale adapter could drift from current UX] → pin baseline outputs first (ties, negative zero/`-0.05°`, historical offset truncation), reuse already-rounded core values without re-rounding, preserve locale digits/separators/signs via `QLocale`, and run `en_US`/`de_DE` checks in the Qt-backed SDK/device step.
- [QML check false positives or missed domain math] → add self-tests for banned/allowed examples (including slider rounding and `SolarText` plural assembly) in `check-i18n.py`; rely on targeted helper names/patterns plus code review for unusual rewrites.
- [FFI/generated header ABI churn] → land token functions with relative/formatting bridge types in one compiling step, rebuild generated headers through the existing `task smoke`/`task build` flow, and keep existing settings/wire keys unchanged.
- [Behaviour change from moving token source or QML map wiring] → keep all existing stable token strings unchanged; verify both `solarids` switches and the Qt-free `appConstants` table against Rust, with a swapped-entry negative fixture.
- [Translation catalog drift] → no planned user-visible wording changes; run `task i18n` and confirm catalogs remain stable after a clean build.

## Migration Plan

No persisted data, settings keys, FFI wire keys, permissions, or network behavior change. Implement core modules and tests first, add FFI DTOs/functions and smoke checks, wire the controller/QML while keeping existing behavior, remove ported C++/QML logic only after parity tests pass, then run the offline suite, strict validation, clean Sailfish build, and device verification. Rollback is installing the previous RPM; no data migration is required.
