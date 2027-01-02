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
    highest refined interior elevation maximum (earliest on tie) and also
    includes its True North azimuth; exact poles report `no_daily_extremum`.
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

## Geomagnetic declination

- `magnetic_declination(lat_deg, lon_deg, epoch_ms) -> MagneticDeclination`
  returns east-positive declination degrees (`+` means magnetic north east of
  True North), model horizontal intensity in nT, and a `caution` flag.
- Uses the WMM2025 degree/order-12 coefficients at `h = 0 m` above the WGS84
  ellipsoid (NOAA `WMM2025.COF`, public domain; see `THIRD_PARTY_NOTICES.md`).
- Valid UTC instants are `[2025-01-01T00:00:00Z, 2030-01-01T00:00:00Z)`;
  outside that window returns typed `ErrorKind::Unavailable`. Non-finite or
  out-of-range coordinates return `InvalidInput`; exact ±90° latitude and
  low-field/pole cases return `Unavailable` instead of NaN or a fabricated
  `0.0°`.
- NOAA blackout (`H < 2,000 nT`) returns `Unavailable`; caution zone
  (`2,000 <= H < 6,000 nT`) returns the computed declination with
  `caution = true` so callers can hide the compass needle while showing the
  declination as a weak-field estimate.
- Reference fixtures use pinned NOAA WMM2025 test rows at 2025.0 and 2027.5,
  `h = 0 km`, e.g. `(80°, 0°)` declinaton `1.28°` / `2.59°`, `(0°, 120°)`
  `-0.16°` / `-0.24°`, `(-80°, -120°)` `68.78°` / `68.49°`; tolerance `0.05°`.
- Declination depends only on the active location and real UTC instant (never
  the scrubbed planning date/time). Physical True North alignment requires the
  active location to be the phone's actual location; remote saved locations are
  estimates only. The moving compass needle remains phone-relative and is never
  rotated by a remote location's declination.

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

## Presentation rules (dial, formatting, relative status)

- `compute_day_dial(sunrise, sunset, solar_noon, windows) -> DayDialGeometry`
  returns the immutable per-day dial geometry: signed day sky arc (`none`, `full`, or
  `Arc { start_azimuth_deg, sweep_deg }` with positive clockwise sweep), ordered window
  wedges with shortest signed delta in `(-180, 180]`, and typed day-arc membership
  (`DayArc::contains_azimuth`). Endpoint/zero/full/none/-360-sweep behavior preserves the
  Sailfish dial baseline. Sun and declination marker bearings are intentionally separate
  from day geometry because they update on selection/live/declination refreshes without
  recomputing the day.
- `format::{degrees_display, signed_degrees_display, coordinates_display,
  declination_display, needle_heading_deg, normalize_azimuth_deg, utc_offset_text,
  clamp_minute_of_day}` owns locale-independent rounding/sign/classification/precision
  rules and already-rounded `RoundedDecimal` values. Rounding parity is pinned to the
  existing QML/QLocale behavior (`Math.round` ties toward `+∞` for declination/needle,
  half-away for fixed display values, negative zero preserved). Platform adapters apply
  locale digits/separators/signs/12h-24h/short dates without re-rounding.
- `select_relative_status(...)` and `order_schedule_events(...)` own relative status
  selection and chronological schedule ordering from resolved UTC instants, including
  half-open windows, exact-boundary precedence, polar day/night precedence, DST instants,
  and nearest-minute duration decomposition. Localized wording and plural assembly stay
  in platform views.
- Core-owned enums expose canonical stable `as_str()` tokens (errors/details, availability
  reasons, time resolution/occurrence, window IDs, declination states, relative status/
  boundary/unavailable reasons). Tokens are locale-independent and separate from
  translated labels.

## Verification

From repository root:

```sh
task deps
cargo test -p solar-core --locked --offline
cargo tree -p solar-core
```

All tests are offline and deterministic; no network is used at runtime.
