use chrono::{DateTime, NaiveDate, NaiveDateTime, Offset, TimeZone, Utc};
use chrono_tz::Tz;
use serde::{Deserialize, Serialize};

use crate::error::{CoreError, CoreResult};
use crate::location::Location;
use crate::time::{local_day_bounds, parse_tz, resolve_local_minute, ResolvedTime};
use crate::vendor::solunatus::sun::solar_position as vendor_solar_position;
use crate::vendor::solunatus::Location as VendorLocation;

pub const ELEV_EPS_DEG: f64 = 1e-4;
pub const MIN_WINDOW_MS: i64 = 1_000;
const SAMPLE_STEP_MS: i64 = 300_000;

#[derive(Debug, Clone, Copy, PartialEq, Eq, Serialize, Deserialize)]
#[serde(rename_all = "snake_case")]
pub enum AvailabilityReason {
    AlwaysAbove,
    AlwaysBelow,
    NotCrossed,
    Tangent,
    CrossesMidnight,
    NoDailyExtremum,
}

impl AvailabilityReason {
    pub fn as_str(self) -> &'static str {
        match self {
            AvailabilityReason::AlwaysAbove => "always_above",
            AvailabilityReason::AlwaysBelow => "always_below",
            AvailabilityReason::NotCrossed => "not_crossed",
            AvailabilityReason::Tangent => "tangent",
            AvailabilityReason::CrossesMidnight => "crosses_midnight",
            AvailabilityReason::NoDailyExtremum => "no_daily_extremum",
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Serialize, Deserialize)]
#[serde(rename_all = "snake_case")]
pub enum WindowId {
    MorningBlue,
    MorningGolden,
    EveningGolden,
    EveningBlue,
}

impl WindowId {
    pub fn as_str(self) -> &'static str {
        match self {
            WindowId::MorningBlue => "morning_blue",
            WindowId::MorningGolden => "morning_golden",
            WindowId::EveningGolden => "evening_golden",
            WindowId::EveningBlue => "evening_blue",
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq)]
pub struct SunPosition {
    pub azimuth_deg: f64,
    pub elevation_deg: f64,
}

#[derive(Debug, Clone, PartialEq)]
pub struct EventTime {
    pub available: bool,
    pub reason: Option<AvailabilityReason>,
    pub instant_utc_ms: Option<i64>,
    pub local_datetime: Option<NaiveDateTime>,
    pub offset_seconds: Option<i32>,
    pub azimuth_deg: Option<f64>,
}

impl EventTime {
    fn unavailable(reason: AvailabilityReason) -> Self {
        Self {
            available: false,
            reason: Some(reason),
            instant_utc_ms: None,
            local_datetime: None,
            offset_seconds: None,
            azimuth_deg: None,
        }
    }

    fn from_boundary(boundary: WindowBoundary) -> Self {
        Self {
            available: true,
            reason: None,
            instant_utc_ms: Some(boundary.instant_utc_ms),
            local_datetime: Some(boundary.local_datetime),
            offset_seconds: Some(boundary.offset_seconds),
            azimuth_deg: Some(boundary.azimuth_deg),
        }
    }
}

#[derive(Debug, Clone, PartialEq)]
pub struct WindowBoundary {
    pub instant_utc_ms: i64,
    pub local_datetime: NaiveDateTime,
    pub offset_seconds: i32,
    pub azimuth_deg: f64,
}

#[derive(Debug, Clone, PartialEq)]
pub struct Window {
    pub id: WindowId,
    pub available: bool,
    pub reason: Option<AvailabilityReason>,
    pub start: Option<WindowBoundary>,
    pub end: Option<WindowBoundary>,
}

impl Window {
    fn unavailable(id: WindowId, reason: AvailabilityReason) -> Self {
        Self {
            id,
            available: false,
            reason: Some(reason),
            start: None,
            end: None,
        }
    }
}

#[derive(Debug, Clone, PartialEq)]
pub struct DaySnapshot {
    pub date: NaiveDate,
    pub day_start_utc_ms: i64,
    pub day_end_utc_ms: i64,
    pub sunrise: EventTime,
    pub sunset: EventTime,
    pub solar_noon: EventTime,
    pub windows: Vec<Window>,
}

fn vendor_location(location: &Location) -> VendorLocation {
    VendorLocation {
        lat: location.lat,
        lon: location.lon,
    }
}

fn elevation_at(vloc: &VendorLocation, ms: i64) -> f64 {
    let dt = Utc
        .timestamp_millis_opt(ms)
        .single()
        .unwrap_or_else(|| Utc.timestamp_opt(0, 0).single().expect("epoch valid"));
    vendor_solar_position(vloc, &dt).altitude
}

fn sun_at_ms(location: &Location, ms: i64) -> CoreResult<SunPosition> {
    let dt: DateTime<Utc> = Utc
        .timestamp_millis_opt(ms)
        .single()
        .ok_or_else(|| CoreError::invalid_input(format!("invalid epoch milliseconds: {ms}")))?;
    let vloc = vendor_location(location);
    let p = vendor_solar_position(&vloc, &dt);
    Ok(SunPosition {
        azimuth_deg: p.azimuth,
        elevation_deg: p.altitude,
    })
}

pub fn sun_position(location: &Location, instant_utc_ms: i64) -> CoreResult<SunPosition> {
    location.validate()?;
    sun_at_ms(location, instant_utc_ms)
}

pub fn sun_position_at_local(
    location: &Location,
    date: NaiveDate,
    minute_of_day: u16,
) -> CoreResult<(SunPosition, ResolvedTime)> {
    location.validate()?;
    let resolved = resolve_local_minute(&location.tz, date, minute_of_day)?;
    let pos = sun_at_ms(location, resolved.instant_utc_ms)?;
    Ok((pos, resolved))
}

fn boundary_at(location: &Location, tz: &Tz, ms: i64) -> CoreResult<WindowBoundary> {
    let dt = Utc
        .timestamp_millis_opt(ms)
        .single()
        .ok_or_else(|| CoreError::invalid_input(format!("invalid epoch milliseconds: {ms}")))?;
    let local = dt.with_timezone(tz);
    let pos = sun_at_ms(location, ms)?;
    Ok(WindowBoundary {
        instant_utc_ms: ms,
        local_datetime: local.naive_local(),
        offset_seconds: local.offset().fix().local_minus_utc(),
        azimuth_deg: pos.azimuth_deg,
    })
}

fn refine_extremum(vloc: &VendorLocation, a: i64, b: i64, maximize: bool) -> (i64, f64) {
    let mut lo = a as f64;
    let mut hi = b as f64;
    let phi = (5.0_f64.sqrt() - 1.0) / 2.0;
    let mut c = hi - phi * (hi - lo);
    let mut d = lo + phi * (hi - lo);
    let mut fc = elevation_at(vloc, c.round() as i64);
    let mut fd = elevation_at(vloc, d.round() as i64);
    for _ in 0..20 {
        let move_left = if maximize { fc > fd } else { fc < fd };
        if move_left {
            hi = d;
            d = c;
            fd = fc;
            c = hi - phi * (hi - lo);
            fc = elevation_at(vloc, c.round() as i64);
        } else {
            lo = c;
            c = d;
            fc = fd;
            d = lo + phi * (hi - lo);
            fd = elevation_at(vloc, d.round() as i64);
        }
    }
    let t = ((lo + hi) / 2.0).round() as i64;
    (t, elevation_at(vloc, t))
}

fn build_points(vloc: &VendorLocation, start_ms: i64, end_ms: i64) -> Vec<(i64, f64)> {
    let mut samples: Vec<(i64, f64)> = Vec::new();
    let mut t = start_ms;
    while t < end_ms {
        samples.push((t, elevation_at(vloc, t)));
        t += SAMPLE_STEP_MS;
    }
    let last = (end_ms - 1).max(start_ms);
    if samples.last().map(|p| p.0) != Some(last) {
        samples.push((last, elevation_at(vloc, last)));
    }

    let mut extrema: Vec<(i64, f64)> = Vec::new();
    if samples.len() >= 3 {
        for i in 1..samples.len() - 1 {
            let (tprev, eprev) = samples[i - 1];
            let (_, ei) = samples[i];
            let (tnext, enext) = samples[i + 1];
            if ei >= eprev && ei >= enext && (ei > eprev || ei > enext) {
                extrema.push(refine_extremum(vloc, tprev, tnext, true));
            }
            if ei <= eprev && ei <= enext && (ei < eprev || ei < enext) {
                extrema.push(refine_extremum(vloc, tprev, tnext, false));
            }
        }
    }
    // Also catch extrema lying strictly inside a sampling interval (including
    // the first/last intervals near local midnight) where no sample is local max/min.
    for w in samples.windows(2) {
        let (ta, ea) = w[0];
        let (tb, eb) = w[1];
        if tb - ta <= 2_000 {
            continue;
        }
        let (tmax, emax) = refine_extremum(vloc, ta, tb, true);
        if tmax > ta + 1_000 && tmax < tb - 1_000 && emax > ea + 1e-9 && emax > eb + 1e-9 {
            extrema.push((tmax, emax));
        }
        let (tmin, emin) = refine_extremum(vloc, ta, tb, false);
        if tmin > ta + 1_000 && tmin < tb - 1_000 && emin < ea - 1e-9 && emin < eb - 1e-9 {
            extrema.push((tmin, emin));
        }
    }

    let mut all = samples;
    all.extend(extrema);
    all.sort_by_key(|p| p.0);
    all.dedup_by(|a, b| (a.0 - b.0).abs() < 500);
    all
}

#[derive(Debug, Clone, Copy)]
struct Crossing {
    t: i64,
    rising: bool,
}

fn bisect_crossing(vloc: &VendorLocation, lo: i64, hi: i64, threshold: f64) -> i64 {
    let mut a = lo;
    let mut b = hi;
    let fa = elevation_at(vloc, a) - threshold;
    while b - a > 1_000 {
        let mid = a + (b - a) / 2;
        let fm = elevation_at(vloc, mid) - threshold;
        if (fa < 0.0 && fm < 0.0) || (fa > 0.0 && fm > 0.0) {
            a = mid;
        } else {
            b = mid;
        }
    }
    a + (b - a) / 2
}

fn crossings_for(points: &[(i64, f64)], vloc: &VendorLocation, threshold: f64) -> Vec<Crossing> {
    let mut out = Vec::new();
    for w in points.windows(2) {
        let (t1, e1) = w[0];
        let (t2, e2) = w[1];
        let f1 = e1 - threshold;
        let f2 = e2 - threshold;
        if f1 < 0.0 && f2 > 0.0 {
            out.push(Crossing {
                t: bisect_crossing(vloc, t1, t2, threshold),
                rising: true,
            });
        } else if f1 > 0.0 && f2 < 0.0 {
            out.push(Crossing {
                t: bisect_crossing(vloc, t1, t2, threshold),
                rising: false,
            });
        }
    }
    out.sort_by_key(|c| c.t);
    out.dedup_by(|a, b| (a.t - b.t).abs() <= 1_000 && a.rising == b.rising);
    out
}

fn event_missing_reason(
    day_min: f64,
    day_max: f64,
    threshold: f64,
    any_crossing: bool,
) -> AvailabilityReason {
    if any_crossing {
        AvailabilityReason::NotCrossed
    } else if day_max < threshold - ELEV_EPS_DEG {
        AvailabilityReason::AlwaysBelow
    } else if day_min > threshold + ELEV_EPS_DEG {
        AvailabilityReason::AlwaysAbove
    } else if (day_max - threshold).abs() <= ELEV_EPS_DEG
        || (day_min - threshold).abs() <= ELEV_EPS_DEG
    {
        AvailabilityReason::Tangent
    } else {
        AvailabilityReason::NotCrossed
    }
}

fn window_reason(
    day_min: f64,
    day_max: f64,
    low: f64,
    high: f64,
    crosses_boundary: bool,
) -> AvailabilityReason {
    if day_min > high + ELEV_EPS_DEG {
        AvailabilityReason::AlwaysAbove
    } else if day_max < low - ELEV_EPS_DEG {
        AvailabilityReason::AlwaysBelow
    } else if (day_max - low).abs() <= ELEV_EPS_DEG
        || (day_max - high).abs() <= ELEV_EPS_DEG
        || (day_min - low).abs() <= ELEV_EPS_DEG
        || (day_min - high).abs() <= ELEV_EPS_DEG
    {
        AvailabilityReason::Tangent
    } else if crosses_boundary {
        AvailabilityReason::CrossesMidnight
    } else {
        AvailabilityReason::NotCrossed
    }
}

#[allow(clippy::too_many_arguments)]
fn make_window(
    id: WindowId,
    morning: bool,
    start_threshold: f64,
    start_rising: bool,
    end_threshold: f64,
    end_rising: bool,
    noon_ms: i64,
    vloc: &VendorLocation,
    points: &[(i64, f64)],
    day_min: f64,
    day_max: f64,
    location: &Location,
    tz: &Tz,
) -> CoreResult<Window> {
    let start_crossings = crossings_for(points, vloc, start_threshold);
    let end_crossings = crossings_for(points, vloc, end_threshold);
    let in_half = |t: i64| if morning { t <= noon_ms } else { t > noon_ms };

    let start_candidates: Vec<&Crossing> = start_crossings
        .iter()
        .filter(|c| c.rising == start_rising && in_half(c.t))
        .collect();
    let end_candidates: Vec<&Crossing> = end_crossings
        .iter()
        .filter(|c| c.rising == end_rising && in_half(c.t))
        .collect();

    for s in &start_candidates {
        if let Some(e) = end_candidates.iter().find(|e| e.t > s.t) {
            if e.t - s.t < MIN_WINDOW_MS {
                return Ok(Window::unavailable(id, AvailabilityReason::Tangent));
            }
            let start_boundary = boundary_at(location, tz, s.t)?;
            let end_boundary = boundary_at(location, tz, e.t)?;
            return Ok(Window {
                id,
                available: true,
                reason: None,
                start: Some(start_boundary),
                end: Some(end_boundary),
            });
        }
    }

    let low = start_threshold.min(end_threshold);
    let high = start_threshold.max(end_threshold);
    let first_elev = points.first().map(|p| p.1).unwrap_or(0.0);
    let last_elev = points.last().map(|p| p.1).unwrap_or(0.0);
    let crosses_boundary = if morning {
        // Window started before local day start while sun was inside the band.
        first_elev > low + ELEV_EPS_DEG && first_elev < high - ELEV_EPS_DEG
    } else {
        // Evening window started before day end but has not finished crossing the lower threshold.
        !start_candidates.is_empty() && last_elev > low + ELEV_EPS_DEG
    };
    Ok(Window::unavailable(
        id,
        window_reason(day_min, day_max, low, high, crosses_boundary),
    ))
}

pub fn compute_day(location: &Location, date: NaiveDate) -> CoreResult<DaySnapshot> {
    location.validate()?;
    let tz = parse_tz(&location.tz)?;
    let (start_ms, end_ms) = local_day_bounds(&location.tz, date)?;
    let vloc = vendor_location(location);
    let points = build_points(&vloc, start_ms, end_ms);
    if points.is_empty() {
        return Err(CoreError::internal("no elevation samples"));
    }
    let day_min = points.iter().map(|p| p.1).fold(f64::INFINITY, f64::min);
    let day_max = points.iter().map(|p| p.1).fold(f64::NEG_INFINITY, f64::max);

    let crossings_threshold = |threshold: f64| crossings_for(&points, &vloc, threshold);
    let sunrise_crossings = crossings_threshold(-0.833);
    let sunrise_crossing = sunrise_crossings.iter().find(|c| c.rising);
    let sunset_crossing = sunrise_crossings.iter().rev().find(|c| !c.rising);

    let sunrise = match sunrise_crossing {
        Some(c) => EventTime::from_boundary(boundary_at(location, &tz, c.t)?),
        None => EventTime::unavailable(event_missing_reason(
            day_min,
            day_max,
            -0.833,
            !sunrise_crossings.is_empty(),
        )),
    };
    let sunset = match sunset_crossing {
        Some(c) => EventTime::from_boundary(boundary_at(location, &tz, c.t)?),
        None => EventTime::unavailable(event_missing_reason(
            day_min,
            day_max,
            -0.833,
            !sunrise_crossings.is_empty(),
        )),
    };

    let (solar_noon, noon_ms_opt) = if location.lat.abs() >= 90.0 - 1e-9 {
        (
            EventTime::unavailable(AvailabilityReason::NoDailyExtremum),
            None,
        )
    } else {
        let mut maxima: Vec<(i64, f64)> = Vec::new();
        if points.len() >= 3 {
            for i in 1..points.len() - 1 {
                let (_, eprev) = points[i - 1];
                let (t, ei) = points[i];
                let (_, enext) = points[i + 1];
                if ei >= eprev && ei >= enext && t > start_ms && t < end_ms {
                    maxima.push((t, ei));
                }
            }
        }
        // Deduplicate refined/sample maxima at the same instant.
        maxima.sort_by_key(|m| m.0);
        maxima.dedup_by(|a, b| (a.0 - b.0).abs() < 1_000);
        let best = maxima
            .into_iter()
            .fold(None::<(i64, f64)>, |acc, m| match acc {
                None => Some(m),
                Some(cur) => {
                    if m.1 > cur.1 + ELEV_EPS_DEG
                        || ((m.1 - cur.1).abs() <= ELEV_EPS_DEG && m.0 < cur.0)
                    {
                        Some(m)
                    } else {
                        Some(cur)
                    }
                }
            });
        match best {
            Some((t, _)) => {
                let boundary = boundary_at(location, &tz, t)?;
                (
                    EventTime {
                        available: true,
                        reason: None,
                        instant_utc_ms: Some(t),
                        local_datetime: Some(boundary.local_datetime),
                        offset_seconds: Some(boundary.offset_seconds),
                        azimuth_deg: Some(boundary.azimuth_deg),
                    },
                    Some(t),
                )
            }
            None => (
                EventTime::unavailable(AvailabilityReason::NoDailyExtremum),
                None,
            ),
        }
    };

    let windows = match noon_ms_opt {
        None => vec![
            Window::unavailable(WindowId::MorningBlue, AvailabilityReason::NoDailyExtremum),
            Window::unavailable(WindowId::MorningGolden, AvailabilityReason::NoDailyExtremum),
            Window::unavailable(WindowId::EveningGolden, AvailabilityReason::NoDailyExtremum),
            Window::unavailable(WindowId::EveningBlue, AvailabilityReason::NoDailyExtremum),
        ],
        Some(noon_ms) => vec![
            make_window(
                WindowId::MorningBlue,
                true,
                -6.0,
                true,
                -4.0,
                true,
                noon_ms,
                &vloc,
                &points,
                day_min,
                day_max,
                location,
                &tz,
            )?,
            make_window(
                WindowId::MorningGolden,
                true,
                -4.0,
                true,
                6.0,
                true,
                noon_ms,
                &vloc,
                &points,
                day_min,
                day_max,
                location,
                &tz,
            )?,
            make_window(
                WindowId::EveningGolden,
                false,
                6.0,
                false,
                -4.0,
                false,
                noon_ms,
                &vloc,
                &points,
                day_min,
                day_max,
                location,
                &tz,
            )?,
            make_window(
                WindowId::EveningBlue,
                false,
                -4.0,
                false,
                -6.0,
                false,
                noon_ms,
                &vloc,
                &points,
                day_min,
                day_max,
                location,
                &tz,
            )?,
        ],
    };

    Ok(DaySnapshot {
        date,
        day_start_utc_ms: start_ms,
        day_end_utc_ms: end_ms,
        sunrise,
        sunset,
        solar_noon,
        windows,
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn availability_reason_helpers_cover_all_cases() {
        assert_eq!(
            event_missing_reason(10.0, 20.0, -0.833, false),
            AvailabilityReason::AlwaysAbove
        );
        assert_eq!(
            event_missing_reason(-30.0, -10.0, -0.833, false),
            AvailabilityReason::AlwaysBelow
        );
        assert_eq!(
            event_missing_reason(-1.0, -0.8331, -0.833, false),
            AvailabilityReason::Tangent
        );
        assert_eq!(
            event_missing_reason(-5.0, 5.0, -0.833, true),
            AvailabilityReason::NotCrossed
        );
        assert_eq!(
            window_reason(10.0, 20.0, -6.0, -4.0, false),
            AvailabilityReason::AlwaysAbove
        );
        assert_eq!(
            window_reason(-30.0, -10.0, -6.0, -4.0, false),
            AvailabilityReason::AlwaysBelow
        );
        assert_eq!(
            window_reason(-8.0, -4.0 + 1e-5, -6.0, -4.0, false),
            AvailabilityReason::Tangent
        );
        assert_eq!(
            window_reason(-8.0, -2.0, -6.0, -4.0, true),
            AvailabilityReason::CrossesMidnight
        );
        assert_eq!(
            window_reason(-8.0, -2.0, -6.0, -4.0, false),
            AvailabilityReason::NotCrossed
        );
        for reason in [
            AvailabilityReason::AlwaysAbove,
            AvailabilityReason::AlwaysBelow,
            AvailabilityReason::NotCrossed,
            AvailabilityReason::Tangent,
            AvailabilityReason::CrossesMidnight,
            AvailabilityReason::NoDailyExtremum,
        ] {
            assert!(!reason.as_str().is_empty());
        }
    }
}
