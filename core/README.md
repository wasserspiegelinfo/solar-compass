# solar-core

Platform-neutral Rust core for Solar Compass. No Sailfish/Qt/QML/cxx/FFI or
network dependencies. Intended to be linked by the Sailfish app now and by
future Android/iOS apps through their own thin FFI crates.

## Dependencies

`chrono`, `chrono-tz`, `serde`, `serde_json` only. Solar position formulas and
city data are a minimal MIT-attributed vendored subset of solunatus 0.2.0
(`src/vendor/solunatus/`, `data/urban_areas.json`); see
`THIRD_PARTY_NOTICES.md` and `LICENSE-SOLUNATUS`.

Vendored math patches: `asin` clamped to `[-1, 1]`, epsilon guards at exact
poles/zenith with `0°` azimuth convention, strict `[0, 360)` normalization
(`rem_euclid` + `>=360 -> 0`), and sub-second precision in Julian day / true
solar time.

## Astronomy

- `sun_position(location, instant_utc_ms) -> SunPosition`
  - Azimuth is degrees clockwise from **True North** in `[0, 360)`.
  - Elevation is **geometric (unrefracted)** degrees; fixtures compare against
    geometric elevation (`0.5°` circular tolerance, event times `2 min`).
  - Reference fixtures: Berlin/Tallinn 2026-06-21, 2026-12-21, 2026-03-20 in
    `tests/solar_fixtures.rs`, plus independent noon geometric-elevation checks,
    Berlin window time expectations, grazing midnight-peak, long-gap, skipped-date
    and out-of-range-date regressions; metadata records NOAA Solar Calculator
    source and tolerance (checked 2026-12-31).
  - At exact poles/zenith azimuth is `0°` by convention and finite; elevation is
    valid. No NaN/panic.
- `sun_position_at_local(location, date, minute_of_day)` returns position plus
  `ResolvedTime` (requested/resolved local time, instant/offset, resolution kind).
- `compute_day(location, date) -> DaySnapshot`
  - Local day bounds are the first valid instant of the date and the first
    instant whose local date is strictly greater than the date, searched in
    `[utc_midnight - 15h, utc_midnight + 39h]`. A skipped civil date (e.g.
    `Pacific/Apia` 2011-12-30) returns `ErrorKind::SkippedDate`; the day before
    it (`2011-12-29`) ends at the first instant of `2011-12-31`.
  - Solver samples elevation every 5 minutes, refines local extrema both at
    samples and strictly inside every sampling interval (including midnight
    boundary intervals), brackets rising/falling threshold crossings separately,
    and bisects to ~1 s.
  - Sunrise/sunset threshold `-0.833°` (standard refraction + solar radius);
    sunrise/sunset include azimuth at the event instant. Solar noon is the
    highest refined interior elevation maximum (earliest on tie); exact poles
    report `no_daily_extremum`.
  - Supported dates are `1900-01-01..2100-12-31`; outside that range core returns
    typed `InvalidInput` (pre-1900 LMT transitions are out of scope).
  - Photographic windows use geometric elevation thresholds: blue hour `-6°` to
    `-4°`, golden hour `-4°` to `+6°`. Partitioned at solar noon: morning uses
    rising chains before noon, evening uses falling chains after noon; earliest
    valid chain with duration ≥ `1 s`. Tangency means a touch within `1e-4°` or
    duration < `1 s`. Windows must be fully contained in the local day
    (`crosses_midnight` otherwise).
  - Unavailable reason values: `always_above`, `always_below`, `not_crossed`,
    `tangent`, `crosses_midnight`, `no_daily_extremum`.

## Time resolution

- `resolve_local_minute(tz, date, minute)` returns `requested_local`,
  `resolved_local`, `instant_utc_ms`, `offset_seconds`, and
  `TimeResolutionKind` (`exact`, `ambiguous_earliest`, `gap_shifted`).
  Ambiguous wall times choose the earliest occurrence; nonexistent times shift
  forward to the first valid local time after the transition gap (including long
  historical gaps such as Vostok 1994-11-01). A wholly skipped date returns
  `ErrorKind::SkippedDate` consistently from `resolve_local_minute`,
  `sun_position_at_local` and `compute_day`.
- `resolve_explicit_instant(tz, epoch_ms)` preserves the supplied instant
  (used by Jump to Now so a DST overlap's second occurrence is not re-resolved).
- Time zone validation accepts IANA zones including `UTC`/`Etc/UTC`; rejects
  empty, `Factory`, fixed-offset, and unrecognized IDs with
  `ErrorKind::InvalidTimezone`.

## Locations and city search

- `Location::new(name, lat, lon, tz)` trims/canonicalizes `name` and `tz`,
  validates finite coordinates in range and a parseable IANA zone.
- Saved locations: names are non-empty and unique case-insensitively after
  trim; versioned JSON payload `{"version":1,"locations":[...]}`; decode rejects
  invalid/corrupt/wrong-version payloads as a whole with `InvalidSavedData` (no
  partial lists). Rename updates an active matching saved location; delete
  leaves the active location valid as unsaved.
- `search_cities(query)` searches the embedded ~570-city offline gazetteer
  (major cities only, not worldwide coverage). Matching is deterministic
  case-insensitive fragment matching over formatted `Name, State, Country` /
  `Name, Country` text; case folding only, **no accent folding** (query `Zürich`
  matches, `Zurich` does not). Trimmed empty queries return no results. Sort:
  exact/prefix name first, then `(name, country, state)`. Duplicate names (e.g.
  Portland OR/ME) remain distinct by context.

## Verification

From repository root:

```sh
task deps
cargo test -p solar-core --locked --offline
cargo tree -p solar-core
```

All tests are offline and deterministic; no network is used at runtime.
