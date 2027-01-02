use chrono::{NaiveDate, NaiveDateTime, TimeZone, Timelike, Utc};
use solar_core::*;

fn loc(name: &str, lat: f64, lon: f64, tz: &str) -> Location {
    Location::new(name, lat, lon, tz).unwrap()
}

fn date(s: &str) -> NaiveDate {
    NaiveDate::parse_from_str(s, "%Y-%m-%d").unwrap()
}

fn circular_diff(a: f64, b: f64) -> f64 {
    let d = (a - b).abs() % 360.0;
    d.min(360.0 - d)
}

fn minutes_local(t: NaiveDateTime) -> f64 {
    t.hour() as f64 * 60.0 + t.minute() as f64 + t.second() as f64 / 60.0
}

struct FixtureCase {
    name: &'static str,
    lat: f64,
    lon: f64,
    tz: &'static str,
    date: &'static str,
    sunrise_local: (u32, u32),
    sunset_local: (u32, u32),
    sunrise_azimuth: f64,
    sunset_azimuth: f64,
    source: &'static str,
    tolerance_min: f64,
    tolerance_deg: f64,
}

const FIXTURES: &[FixtureCase] = &[
    FixtureCase {
        name: "Berlin",
        lat: 52.52,
        lon: 13.405,
        tz: "Europe/Berlin",
        date: "2026-06-21",
        sunrise_local: (4, 43),
        sunset_local: (21, 33),
        sunrise_azimuth: 47.72,
        sunset_azimuth: 312.28,
        source: "NOAA Solar Calculator (geometric elevation convention), checked 2026-12-31",
        tolerance_min: 2.0,
        tolerance_deg: 0.5,
    },
    FixtureCase {
        name: "Berlin",
        lat: 52.52,
        lon: 13.405,
        tz: "Europe/Berlin",
        date: "2026-12-21",
        sunrise_local: (8, 15),
        sunset_local: (15, 54),
        sunrise_azimuth: 129.40,
        sunset_azimuth: 230.60,
        source: "NOAA Solar Calculator (geometric elevation convention), checked 2026-12-31",
        tolerance_min: 2.0,
        tolerance_deg: 0.5,
    },
    FixtureCase {
        name: "Berlin",
        lat: 52.52,
        lon: 13.405,
        tz: "Europe/Berlin",
        date: "2026-03-20",
        sunrise_local: (6, 9),
        sunset_local: (18, 19),
        sunrise_azimuth: 89.17,
        sunset_azimuth: 271.16,
        source: "NOAA Solar Calculator (geometric elevation convention), checked 2026-12-31",
        tolerance_min: 2.0,
        tolerance_deg: 0.5,
    },
    FixtureCase {
        name: "Tallinn",
        lat: 59.437,
        lon: 24.7536,
        tz: "Europe/Tallinn",
        date: "2026-06-21",
        sunrise_local: (4, 3),
        sunset_local: (22, 43),
        sunrise_azimuth: 36.20,
        sunset_azimuth: 323.80,
        source: "NOAA Solar Calculator (geometric elevation convention), checked 2026-12-31",
        tolerance_min: 2.0,
        tolerance_deg: 0.5,
    },
    FixtureCase {
        name: "Tallinn",
        lat: 59.437,
        lon: 24.7536,
        tz: "Europe/Tallinn",
        date: "2026-12-21",
        sunrise_local: (9, 18),
        sunset_local: (15, 20),
        sunrise_azimuth: 139.26,
        sunset_azimuth: 220.74,
        source: "NOAA Solar Calculator (geometric elevation convention), checked 2026-12-31",
        tolerance_min: 2.0,
        tolerance_deg: 0.5,
    },
];

#[test]
fn reference_fixtures_cover_geometric_elevation_and_local_times() {
    for case in FIXTURES {
        let location = loc(case.name, case.lat, case.lon, case.tz);
        let snapshot = compute_day(&location, date(case.date)).unwrap();

        let sunrise = snapshot.sunrise;
        assert!(
            sunrise.available,
            "{} {} sunrise unavailable",
            case.name, case.date
        );
        let sunrise_local = sunrise.local_datetime.unwrap();
        let expected_sunrise = NaiveDateTime::new(
            date(case.date),
            chrono::NaiveTime::from_hms_opt(0, 0, 0).unwrap(),
        ) + chrono::Duration::minutes(
            (case.sunrise_local.0 * 60 + case.sunrise_local.1) as i64,
        );
        assert!(
            (minutes_local(sunrise_local) - minutes_local(expected_sunrise)).abs()
                <= case.tolerance_min,
            "{} {} sunrise {} vs expected {:?} ({})",
            case.name,
            case.date,
            sunrise_local,
            case.sunrise_local,
            case.source
        );
        assert!(
            circular_diff(sunrise.azimuth_deg.unwrap(), case.sunrise_azimuth) <= case.tolerance_deg
        );

        let sunset = snapshot.sunset;
        assert!(sunset.available);
        let sunset_local = sunset.local_datetime.unwrap();
        let expected_sunset =
            NaiveDateTime::new(
                date(case.date),
                chrono::NaiveTime::from_hms_opt(0, 0, 0).unwrap(),
            ) + chrono::Duration::minutes((case.sunset_local.0 * 60 + case.sunset_local.1) as i64);
        assert!(
            (minutes_local(sunset_local) - minutes_local(expected_sunset)).abs()
                <= case.tolerance_min,
            "{} {} sunset {} vs expected {:?}",
            case.name,
            case.date,
            sunset_local,
            case.sunset_local
        );
        assert!(
            circular_diff(sunset.azimuth_deg.unwrap(), case.sunset_azimuth) <= case.tolerance_deg
        );

        let noon = snapshot.solar_noon;
        assert!(noon.available);
        let noon_ms = noon.instant_utc_ms.unwrap();
        assert!(sunrise.instant_utc_ms.unwrap() < noon_ms);
        assert!(noon_ms < sunset.instant_utc_ms.unwrap());
    }
}

#[test]
fn sun_position_is_clockwise_from_true_north_and_matches_boundary_azimuths() {
    let location = loc("Berlin", 52.52, 13.405, "Europe/Berlin");
    let snapshot = compute_day(&location, date("2026-03-20")).unwrap();
    let sun = sun_position(&location, snapshot.sunrise.instant_utc_ms.unwrap()).unwrap();
    assert!((0.0..360.0).contains(&sun.azimuth_deg));
    assert!(circular_diff(sun.azimuth_deg, snapshot.sunrise.azimuth_deg.unwrap()) < 0.001);
    assert!(sun.elevation_deg.is_finite());

    let noon_sun = sun_position(&location, snapshot.solar_noon.instant_utc_ms.unwrap()).unwrap();
    // Sun is due south at solar noon in the northern mid-latitudes.
    assert!(circular_diff(noon_sun.azimuth_deg, 180.0) < 1.0);
    assert!(noon_sun.elevation_deg > 35.0);
    assert!(
        circular_diff(
            noon_sun.azimuth_deg,
            snapshot.solar_noon.azimuth_deg.unwrap()
        ) < 0.001
    );

    // Northern hemisphere summer sunrise is north-east, sunset north-west.
    let summer = compute_day(&location, date("2026-06-21")).unwrap();
    assert!(summer.sunrise.azimuth_deg.unwrap() > 0.0);
    assert!(summer.sunrise.azimuth_deg.unwrap() < 90.0);
    assert!(summer.sunset.azimuth_deg.unwrap() > 270.0);
    assert!(summer.sunset.azimuth_deg.unwrap() < 360.0);
}

#[test]
fn invalid_coordinates_and_dates_are_typed_errors() {
    let err = Location::new("X", 91.0, 0.0, "UTC").unwrap_err();
    assert_eq!(err.kind, ErrorKind::InvalidInput);
    assert_eq!(err.detail, ErrorDetail::InvalidCoordinates);
    let err = Location::new("X", 0.0, -181.0, "UTC").unwrap_err();
    assert_eq!(err.kind, ErrorKind::InvalidInput);
    assert_eq!(err.detail, ErrorDetail::InvalidCoordinates);
    assert_eq!(
        Location::new("X", 0.0, 0.0, "Factory").unwrap_err().kind,
        ErrorKind::InvalidTimezone
    );
    assert_eq!(
        Location::new("X", 0.0, 0.0, "+02:00").unwrap_err().kind,
        ErrorKind::InvalidTimezone
    );
    let err = Location::new(" ", 0.0, 0.0, "UTC").unwrap_err();
    assert_eq!(err.kind, ErrorKind::InvalidInput);
    assert_eq!(err.detail, ErrorDetail::EmptyName);
    assert_eq!(
        Location::new("X", 0.0, 0.0, "Etc/UTC").unwrap().tz,
        "Etc/UTC"
    );
    let err = parse_date("2026-02-30").unwrap_err();
    assert_eq!(err.kind, ErrorKind::InvalidInput);
    assert_eq!(err.detail, ErrorDetail::InvalidDate);
}

#[test]
fn poles_and_zenith_are_finite_with_zero_azimuth_convention() {
    let north = loc("North Pole", 90.0, 0.0, "UTC");
    let pos = sun_position(&north, 1_782_000_000_000).unwrap();
    assert_eq!(pos.azimuth_deg, 0.0);
    assert!(pos.elevation_deg.is_finite());

    let equator = loc("Equator", 0.0, 0.0, "UTC");
    let noon_utc = Utc
        .with_ymd_and_hms(2026, 3, 20, 12, 7, 0)
        .unwrap()
        .timestamp_millis();
    let pos = sun_position(&equator, noon_utc).unwrap();
    assert!((0.0..360.0).contains(&pos.azimuth_deg));
    assert!(pos.elevation_deg.is_finite());
    assert!((0.0..360.0).contains(&pos.azimuth_deg));

    let south = loc("South Pole", -90.0, 0.0, "UTC");
    let snapshot = compute_day(&south, date("2026-06-21")).unwrap();
    assert_eq!(
        snapshot.solar_noon.reason,
        Some(AvailabilityReason::NoDailyExtremum)
    );
    assert!(snapshot.windows.iter().all(|w| !w.available));
}

#[test]
fn polar_day_and_night_are_unavailable_with_reasons() {
    let longyearbyen = loc("Longyearbyen", 78.2232, 15.6267, "Arctic/Longyearbyen");
    let summer = compute_day(&longyearbyen, date("2026-06-21")).unwrap();
    assert!(!summer.sunrise.available);
    assert_eq!(summer.sunrise.reason, Some(AvailabilityReason::AlwaysAbove));
    assert_eq!(summer.sunset.reason, Some(AvailabilityReason::AlwaysAbove));
    assert!(summer.windows.iter().all(|w| !w.available));
    assert_eq!(
        summer.windows[0].reason,
        Some(AvailabilityReason::AlwaysAbove)
    );

    let winter = compute_day(&longyearbyen, date("2026-12-21")).unwrap();
    assert_eq!(winter.sunrise.reason, Some(AvailabilityReason::AlwaysBelow));
    assert_eq!(winter.sunset.reason, Some(AvailabilityReason::AlwaysBelow));
    assert_eq!(
        winter.windows[0].reason,
        Some(AvailabilityReason::AlwaysBelow)
    );
}

#[test]
fn windows_are_chronological_consistent_and_handle_midnight() {
    let berlin = loc("Berlin", 52.52, 13.405, "Europe/Berlin");
    let snapshot = compute_day(&berlin, date("2026-06-21")).unwrap();
    assert_eq!(
        snapshot.windows.iter().map(|w| w.id).collect::<Vec<_>>(),
        vec![
            WindowId::MorningBlue,
            WindowId::MorningGolden,
            WindowId::EveningGolden,
            WindowId::EveningBlue
        ]
    );
    for window in &snapshot.windows {
        assert!(window.available, "{window:?}");
        let start = window.start.as_ref().unwrap();
        let end = window.end.as_ref().unwrap();
        assert!(end.instant_utc_ms - start.instant_utc_ms >= MIN_WINDOW_MS);
        for b in [start, end] {
            let pos = sun_position(&berlin, b.instant_utc_ms).unwrap();
            assert!(circular_diff(pos.azimuth_deg, b.azimuth_deg) < 0.001);
        }
    }

    let tallinn = loc("Tallinn", 59.437, 24.7536, "Europe/Tallinn");
    let tallinn_summer = compute_day(&tallinn, date("2026-06-21")).unwrap();
    let evening_blue = tallinn_summer
        .windows
        .iter()
        .find(|w| w.id == WindowId::EveningBlue)
        .unwrap();
    assert!(!evening_blue.available);
    assert_eq!(
        evening_blue.reason,
        Some(AvailabilityReason::CrossesMidnight)
    );
}

#[test]
fn local_day_bounds_cover_dst_offsets_and_skipped_dates() {
    // Berlin DST: 23-hour spring day and 25-hour fall day.
    let (start, end) = local_day_bounds("Europe/Berlin", date("2026-03-29")).unwrap();
    assert_eq!(end - start, 23 * 3_600_000);
    let (start, end) = local_day_bounds("Europe/Berlin", date("2026-10-25")).unwrap();
    assert_eq!(end - start, 25 * 3_600_000);

    // Sub-hour DST transition (Lord Howe, 30 minutes).
    let (start, end) = local_day_bounds("Australia/Lord_Howe", date("2026-04-05")).unwrap();
    assert_eq!(end - start, 24 * 3_600_000 + 30 * 60_000);

    // Midnight DST transition (Havana, 23-hour day).
    let (start, end) = local_day_bounds("America/Havana", date("2026-03-08")).unwrap();
    assert_eq!(end - start, 23 * 3_600_000);

    // Extreme UTC offsets still select by local civil date.
    let (start, end) = local_day_bounds("Pacific/Kiritimati", date("2026-06-21")).unwrap();
    assert_eq!(end - start, 24 * 3_600_000);
    let start_local = Utc
        .timestamp_millis_opt(start)
        .single()
        .unwrap()
        .with_timezone(&parse_tz("Pacific/Kiritimati").unwrap());
    assert_eq!(start_local.date_naive(), date("2026-06-21"));
    let (start, end) = local_day_bounds("Pacific/Pago_Pago", date("2026-06-21")).unwrap();
    assert_eq!(end - start, 24 * 3_600_000);
    let start_local = Utc
        .timestamp_millis_opt(start)
        .single()
        .unwrap()
        .with_timezone(&parse_tz("Pacific/Pago_Pago").unwrap());
    assert_eq!(start_local.date_naive(), date("2026-06-21"));

    // Nepal 45-minute offset.
    let (start, end) = local_day_bounds("Asia/Kathmandu", date("2026-06-21")).unwrap();
    assert_eq!(end - start, 24 * 3_600_000);
    let local_offset = Utc
        .timestamp_millis_opt(start)
        .single()
        .unwrap()
        .with_timezone(&parse_tz("Asia/Kathmandu").unwrap());
    assert_eq!(local_offset.hour(), 0);
    assert_eq!(local_offset.minute(), 0);

    // Skipped civil date and the day before it.
    let apia = loc("Apia", -13.8333, -171.7667, "Pacific/Apia");
    let err = compute_day(&apia, date("2011-12-30")).unwrap_err();
    assert_eq!(err.kind, ErrorKind::SkippedDate);
    assert_eq!(err.detail, ErrorDetail::SkippedDate);
    let day_before = compute_day(&apia, date("2011-12-29")).unwrap();
    assert_eq!(
        day_before.day_end_utc_ms - day_before.day_start_utc_ms,
        24 * 3_600_000
    );
    let end_local = Utc
        .timestamp_millis_opt(day_before.day_end_utc_ms)
        .single()
        .unwrap()
        .with_timezone(&parse_tz("Pacific/Apia").unwrap());
    assert_eq!(end_local.date_naive(), date("2011-12-31"));
}

#[test]
fn dst_wall_clock_resolution_is_deterministic_and_preserves_explicit_instant() {
    let ambiguous = resolve_local_minute("Europe/Berlin", date("2026-10-25"), 150).unwrap();
    assert_eq!(ambiguous.kind, TimeResolutionKind::AmbiguousEarliest);
    assert_eq!(ambiguous.occurrence, LocalOccurrence::AmbiguousFirst);
    assert_eq!(
        ambiguous.resolved_local,
        NaiveDateTime::parse_from_str("2026-10-25T02:30:00", "%Y-%m-%dT%H:%M:%S").unwrap()
    );
    assert_eq!(ambiguous.offset_seconds, 7200);

    let gap = resolve_local_minute("Europe/Berlin", date("2026-03-29"), 150).unwrap();
    assert_eq!(gap.kind, TimeResolutionKind::GapShifted);
    assert_eq!(gap.occurrence, LocalOccurrence::Unique);
    assert_eq!(
        gap.requested_local,
        NaiveDateTime::parse_from_str("2026-03-29T02:30:00", "%Y-%m-%dT%H:%M:%S").unwrap()
    );
    assert_eq!(
        gap.resolved_local,
        NaiveDateTime::parse_from_str("2026-03-29T03:00:00", "%Y-%m-%dT%H:%M:%S").unwrap()
    );

    // The second occurrence of 02:30 (offset +01:00) must stay distinct.
    let second_occurrence_ms = Utc
        .with_ymd_and_hms(2026, 10, 25, 1, 30, 0)
        .unwrap()
        .timestamp_millis();
    let explicit = resolve_explicit_instant("Europe/Berlin", second_occurrence_ms).unwrap();
    assert_eq!(explicit.kind, TimeResolutionKind::Exact);
    assert_eq!(explicit.occurrence, LocalOccurrence::AmbiguousSecond);
    assert_eq!(explicit.offset_seconds, 3600);
    assert_eq!(explicit.instant_utc_ms, second_occurrence_ms);
    assert_eq!(explicit.resolved_local.hour(), 2);
    assert_eq!(explicit.resolved_local.minute(), 30);

    let first_occurrence_ms = Utc
        .with_ymd_and_hms(2026, 10, 25, 0, 30, 0)
        .unwrap()
        .timestamp_millis();
    let first_explicit = resolve_explicit_instant("Europe/Berlin", first_occurrence_ms).unwrap();
    assert_eq!(first_explicit.kind, TimeResolutionKind::Exact);
    assert_eq!(first_explicit.occurrence, LocalOccurrence::AmbiguousFirst);
    assert_eq!(first_explicit.offset_seconds, 7200);

    let ordinary_ms = Utc
        .with_ymd_and_hms(2026, 6, 21, 10, 0, 0)
        .unwrap()
        .timestamp_millis();
    assert_eq!(
        resolve_explicit_instant("Europe/Berlin", ordinary_ms)
            .unwrap()
            .occurrence,
        LocalOccurrence::Unique
    );
}

#[test]
fn subsecond_precision_is_retained_in_julian_day() {
    use solar_core::vendor::solunatus::julian_day;
    let a = Utc.with_ymd_and_hms(2026, 3, 20, 12, 0, 0).unwrap();
    let b = a + chrono::Duration::milliseconds(500);
    let diff_days = julian_day(&b) - julian_day(&a);
    let expected = 0.5 / 86_400.0;
    assert!((diff_days - expected).abs() < 1e-9, "diff_days={diff_days}");
}

#[test]
fn strict_azimuth_normalization_never_returns_360() {
    use solar_core::vendor::solunatus::normalize_degrees;
    assert_eq!(normalize_degrees(-1e-16), 0.0);
    assert_eq!(normalize_degrees(360.0), 0.0);
    assert_eq!(normalize_degrees(-360.0), 0.0);
    assert!(normalize_degrees(-1e-16) < 360.0);
}

#[test]
fn dst_transition_day_events_use_correct_offsets() {
    let berlin = loc("Berlin", 52.52, 13.405, "Europe/Berlin");
    let snapshot = compute_day(&berlin, date("2026-10-25")).unwrap();
    assert_eq!(
        snapshot.day_end_utc_ms - snapshot.day_start_utc_ms,
        25 * 3_600_000
    );
    assert!(snapshot.sunrise.available && snapshot.sunset.available);
    assert_eq!(snapshot.sunrise.offset_seconds, Some(3600));
    assert_eq!(snapshot.sunset.offset_seconds, Some(3600));
    assert_eq!(
        snapshot.sunrise.local_datetime.unwrap().date(),
        date("2026-10-25")
    );
}

#[test]
fn event_crossing_matches_fine_independent_scan() {
    use solar_core::vendor::solunatus::sun::solar_position as vendor_position;
    use solar_core::vendor::solunatus::Location as VendorLocation;

    let berlin = loc("Berlin", 52.52, 13.405, "Europe/Berlin");
    let snapshot = compute_day(&berlin, date("2026-03-20")).unwrap();
    let event_ms = snapshot.sunrise.instant_utc_ms.unwrap();
    let vloc = VendorLocation {
        lat: berlin.lat,
        lon: berlin.lon,
    };
    let start = event_ms - 120_000;
    let end = event_ms + 120_000;
    let threshold = -0.833;
    let mut prev_t = start;
    let mut prev_f = vendor_position(&vloc, &Utc.timestamp_millis_opt(prev_t).single().unwrap())
        .altitude
        - threshold;
    let mut crossing_ms = None;
    let mut t = start + 10_000;
    while t <= end {
        let f = vendor_position(&vloc, &Utc.timestamp_millis_opt(t).single().unwrap()).altitude
            - threshold;
        if prev_f < 0.0 && f >= 0.0 {
            let frac = -prev_f / (f - prev_f);
            crossing_ms = Some(prev_t + ((t - prev_t) as f64 * frac) as i64);
            break;
        }
        prev_t = t;
        prev_f = f;
        t += 10_000;
    }
    let crossing_ms = crossing_ms.expect("fine scan found sunrise crossing");
    assert!(
        (crossing_ms - event_ms).abs() <= 15_000,
        "event_ms={event_ms} fine_scan={crossing_ms}"
    );
}

#[test]
fn polar_twilight_has_blue_window_without_sunrise() {
    let longyearbyen = loc("Longyearbyen", 78.2232, 15.6267, "Arctic/Longyearbyen");
    let snapshot = compute_day(&longyearbyen, date("2026-02-10")).unwrap();
    assert!(!snapshot.sunrise.available);
    assert_eq!(
        snapshot.sunrise.reason,
        Some(AvailabilityReason::AlwaysBelow)
    );
    assert!(snapshot
        .windows
        .iter()
        .any(|w| w.id == WindowId::MorningBlue && w.available));
}

#[test]
fn independent_berlin_window_and_geometric_elevation_fixtures() {
    let berlin = loc("Berlin", 52.52, 13.405, "Europe/Berlin");
    let snapshot = compute_day(&berlin, date("2026-06-21")).unwrap();
    let expected = [
        (WindowId::MorningBlue, (3, 53), (4, 13)),
        (WindowId::MorningGolden, (4, 13), (5, 39)),
        (WindowId::EveningGolden, (20, 37), (22, 3)),
        (WindowId::EveningBlue, (22, 3), (22, 23)),
    ];
    for (id, (sh, sm), (eh, em)) in expected {
        let window = snapshot.windows.iter().find(|w| w.id == id).unwrap();
        assert!(window.available, "{id:?} should be available");
        let start = window.start.as_ref().unwrap().local_datetime;
        let end = window.end.as_ref().unwrap().local_datetime;
        let start_min = start.hour() as f64 * 60.0 + start.minute() as f64;
        let end_min = end.hour() as f64 * 60.0 + end.minute() as f64;
        let exp_start = (sh * 60 + sm) as f64;
        let exp_end = (eh * 60 + em) as f64;
        assert!(
            (start_min - exp_start).abs() <= 2.0,
            "{id:?} start {start} expected {:02}:{:02}",
            sh,
            sm
        );
        assert!(
            (end_min - exp_end).abs() <= 2.0,
            "{id:?} end {end} expected {:02}:{:02}",
            eh,
            em
        );
    }

    // Independent geometric-elevation checks at solar noon:
    // equinox Berlin ~90 - 52.52 = ~37.48 deg, solstice Tallinn ~90 - 59.437 + 23.44 = ~54.0 deg.
    let equinox = compute_day(&berlin, date("2026-03-20")).unwrap();
    let equinox_noon = equinox.solar_noon.instant_utc_ms.unwrap();
    let pos = sun_position(&berlin, equinox_noon).unwrap();
    assert!(
        (pos.elevation_deg - 37.5).abs() < 0.6,
        "elevation={}",
        pos.elevation_deg
    );
    assert!(circular_diff(pos.azimuth_deg, 180.0) < 1.0);

    let tallinn = loc("Tallinn", 59.437, 24.7536, "Europe/Tallinn");
    let tallinn_summer = compute_day(&tallinn, date("2026-06-21")).unwrap();
    let tallinn_noon_pos =
        sun_position(&tallinn, tallinn_summer.solar_noon.instant_utc_ms.unwrap()).unwrap();
    assert!(
        (tallinn_noon_pos.elevation_deg - 54.0).abs() < 0.6,
        "elevation={}",
        tallinn_noon_pos.elevation_deg
    );
}

#[test]
fn grazing_peak_between_midnight_samples_is_found() {
    let loc = loc("Graze", -67.3950812384, 180.0, "UTC");
    let snapshot = compute_day(&loc, date("2026-06-21")).unwrap();
    assert!(snapshot.solar_noon.available);
    assert!(snapshot.sunrise.available);
    assert!(snapshot.sunset.available);
    let sunrise = snapshot.sunrise.instant_utc_ms.unwrap();
    let sunset = snapshot.sunset.instant_utc_ms.unwrap();
    let noon = snapshot.solar_noon.instant_utc_ms.unwrap();
    assert!(sunrise < noon && noon < sunset);
    assert!(sunset - sunrise < 5 * 60_000);
}

#[test]
fn skipped_dates_and_long_gaps_are_resolved_consistently() {
    let apia = loc("Apia", -13.8333, -171.7667, "Pacific/Apia");
    let err = resolve_local_minute("Pacific/Apia", date("2011-12-30"), 23 * 60).unwrap_err();
    assert_eq!(err.kind, ErrorKind::SkippedDate);
    assert_eq!(err.detail, ErrorDetail::SkippedDate);
    let err = sun_position_at_local(&apia, date("2011-12-30"), 12 * 60).unwrap_err();
    assert_eq!(err.kind, ErrorKind::SkippedDate);
    assert_eq!(err.detail, ErrorDetail::SkippedDate);

    // Antarctica/Vostok 1994-11-01 starts at 07:00 local after a long clock jump.
    let v = resolve_local_minute("Antarctica/Vostok", date("1994-11-01"), 0).unwrap();
    assert_eq!(v.kind, TimeResolutionKind::GapShifted);
    assert_eq!(v.resolved_local.hour(), 7);
    assert_eq!(v.resolved_local.date(), date("1994-11-01"));

    // Dates outside the supported 1900..2100 range are typed InvalidInput, not Internal.
    assert_eq!(
        local_day_bounds("Asia/Manila", date("1844-12-29"))
            .unwrap_err()
            .kind,
        ErrorKind::InvalidInput
    );
}

#[test]
fn crosses_midnight_reason_is_not_used_for_late_but_contained_chains() {
    let loc = loc("Zero120", 0.0, 120.0, "UTC");
    let snapshot = compute_day(&loc, date("2026-03-20")).unwrap();
    assert!(snapshot
        .windows
        .iter()
        .all(|w| w.reason != Some(AvailabilityReason::CrossesMidnight)));
    assert!(snapshot
        .windows
        .iter()
        .any(|w| w.id == WindowId::EveningGolden && w.available));
    assert!(snapshot.windows.iter().any(
        |w| w.id == WindowId::MorningGolden && w.reason == Some(AvailabilityReason::NotCrossed)
    ));
}
