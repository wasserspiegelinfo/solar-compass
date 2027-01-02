use chrono::{DateTime, Duration, LocalResult, NaiveDate, NaiveDateTime, Offset, TimeZone, Utc};
use chrono_tz::Tz;
use serde::{Deserialize, Serialize};

use crate::error::{CoreError, CoreResult, ErrorDetail};

#[derive(Debug, Clone, Copy, PartialEq, Eq, Serialize, Deserialize)]
#[serde(rename_all = "snake_case")]
pub enum TimeResolutionKind {
    Exact,
    AmbiguousEarliest,
    GapShifted,
}

impl TimeResolutionKind {
    pub fn as_str(self) -> &'static str {
        match self {
            TimeResolutionKind::Exact => "exact",
            TimeResolutionKind::AmbiguousEarliest => "ambiguous_earliest",
            TimeResolutionKind::GapShifted => "gap_shifted",
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Serialize, Deserialize)]
#[serde(rename_all = "snake_case")]
pub enum LocalOccurrence {
    Unique,
    AmbiguousFirst,
    AmbiguousSecond,
}

impl LocalOccurrence {
    pub fn as_str(self) -> &'static str {
        match self {
            LocalOccurrence::Unique => "unique",
            LocalOccurrence::AmbiguousFirst => "ambiguous_first",
            LocalOccurrence::AmbiguousSecond => "ambiguous_second",
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ResolvedTime {
    pub requested_local: NaiveDateTime,
    pub resolved_local: NaiveDateTime,
    pub instant_utc_ms: i64,
    pub offset_seconds: i32,
    pub kind: TimeResolutionKind,
    pub occurrence: LocalOccurrence,
}

pub fn parse_tz(tz: &str) -> CoreResult<Tz> {
    let trimmed = tz.trim();
    if trimmed.is_empty() {
        return Err(CoreError::invalid_timezone("empty time zone"));
    }
    if trimmed.eq_ignore_ascii_case("Factory") {
        return Err(CoreError::invalid_timezone(
            "Factory time zone is not allowed",
        ));
    }
    trimmed
        .parse::<Tz>()
        .map_err(|_| CoreError::invalid_timezone(format!("unrecognized IANA time zone: {trimmed}")))
}

fn supported_date_bounds() -> (NaiveDate, NaiveDate) {
    (
        NaiveDate::from_ymd_opt(1900, 1, 1).expect("valid min date"),
        NaiveDate::from_ymd_opt(2100, 12, 31).expect("valid max date"),
    )
}

fn validate_supported_date(date: NaiveDate) -> CoreResult<()> {
    let (min, max) = supported_date_bounds();
    if date < min || date > max {
        return Err(CoreError::invalid_input_detail(
            ErrorDetail::InvalidDate,
            format!("date {date} is outside supported range 1900-01-01..2100-12-31"),
        ));
    }
    Ok(())
}

pub fn parse_date(date: &str) -> CoreResult<NaiveDate> {
    let parsed = NaiveDate::parse_from_str(date.trim(), "%Y-%m-%d").map_err(|_| {
        CoreError::invalid_input_detail(
            ErrorDetail::InvalidDate,
            format!("invalid date (expected YYYY-MM-DD): {date}"),
        )
    })?;
    validate_supported_date(parsed)?;
    Ok(parsed)
}

fn date_has_valid_local_time(tz: &Tz, date: NaiveDate) -> bool {
    let Some(midnight) = date.and_hms_opt(0, 0, 0) else {
        return false;
    };
    for minute in 0..1440 {
        let candidate = midnight + Duration::minutes(minute);
        if !matches!(tz.from_local_datetime(&candidate), LocalResult::None) {
            return true;
        }
    }
    false
}

fn offset_seconds(dt: &DateTime<Tz>) -> i32 {
    dt.offset().fix().local_minus_utc()
}

pub fn resolve_local_minute(
    tz_str: &str,
    date: NaiveDate,
    minute_of_day: u16,
) -> CoreResult<ResolvedTime> {
    if minute_of_day >= 1440 {
        return Err(CoreError::invalid_input(format!(
            "minute of day out of range: {minute_of_day}"
        )));
    }
    validate_supported_date(date)?;
    let tz = parse_tz(tz_str)?;
    let midnight = date
        .and_hms_opt(0, 0, 0)
        .ok_or_else(|| CoreError::invalid_input_detail(ErrorDetail::InvalidDate, "invalid date"))?;
    let requested_local = midnight + Duration::minutes(minute_of_day as i64);

    match tz.from_local_datetime(&requested_local) {
        LocalResult::Single(dt) => Ok(ResolvedTime {
            requested_local,
            resolved_local: requested_local,
            instant_utc_ms: dt.timestamp_millis(),
            offset_seconds: offset_seconds(&dt),
            kind: TimeResolutionKind::Exact,
            occurrence: LocalOccurrence::Unique,
        }),
        LocalResult::Ambiguous(earliest, _latest) => Ok(ResolvedTime {
            requested_local,
            resolved_local: earliest.naive_local(),
            instant_utc_ms: earliest.timestamp_millis(),
            offset_seconds: offset_seconds(&earliest),
            kind: TimeResolutionKind::AmbiguousEarliest,
            occurrence: LocalOccurrence::AmbiguousFirst,
        }),
        LocalResult::None => {
            if !date_has_valid_local_time(&tz, date) {
                return Err(CoreError::skipped_date(format!(
                    "date {date} does not exist in time zone {tz_str}"
                )));
            }
            let mut candidate = requested_local;
            for _ in 0..(48 * 60) {
                candidate += Duration::minutes(1);
                let resolved_dt = match tz.from_local_datetime(&candidate) {
                    LocalResult::Single(dt) => Some(dt),
                    LocalResult::Ambiguous(earliest, _) => Some(earliest),
                    LocalResult::None => None,
                };
                if let Some(dt) = resolved_dt {
                    return Ok(ResolvedTime {
                        requested_local,
                        resolved_local: candidate,
                        instant_utc_ms: dt.timestamp_millis(),
                        offset_seconds: offset_seconds(&dt),
                        kind: TimeResolutionKind::GapShifted,
                        occurrence: LocalOccurrence::Unique,
                    });
                }
            }
            Err(CoreError::internal(
                "could not resolve local time across DST gap",
            ))
        }
    }
}

pub fn resolve_explicit_instant(tz_str: &str, epoch_ms: i64) -> CoreResult<ResolvedTime> {
    let tz = parse_tz(tz_str)?;
    let utc = Utc.timestamp_millis_opt(epoch_ms).single().ok_or_else(|| {
        CoreError::invalid_input(format!("invalid epoch milliseconds: {epoch_ms}"))
    })?;
    let local = utc.with_timezone(&tz);
    let local_naive = local.naive_local();
    let occurrence = match tz.from_local_datetime(&local_naive) {
        LocalResult::Ambiguous(earliest, latest) => {
            let ms = local.timestamp_millis();
            if ms == earliest.timestamp_millis() {
                LocalOccurrence::AmbiguousFirst
            } else if ms == latest.timestamp_millis() {
                LocalOccurrence::AmbiguousSecond
            } else {
                LocalOccurrence::Unique
            }
        }
        _ => LocalOccurrence::Unique,
    };
    Ok(ResolvedTime {
        requested_local: local_naive,
        resolved_local: local_naive,
        instant_utc_ms: epoch_ms,
        offset_seconds: offset_seconds(&local),
        kind: TimeResolutionKind::Exact,
        occurrence,
    })
}

fn find_first_utc_ms<F>(tz: &Tz, start_ms: i64, end_ms: i64, mut predicate: F) -> CoreResult<i64>
where
    F: FnMut(NaiveDate) -> bool,
{
    let mut prev = start_ms;
    let mut cur = start_ms;
    let mut found = None;
    while cur <= end_ms {
        let dt = Utc
            .timestamp_millis_opt(cur)
            .single()
            .ok_or_else(|| CoreError::internal("timestamp out of range"))?;
        if predicate(dt.with_timezone(tz).date_naive()) {
            found = Some(cur);
            break;
        }
        prev = cur;
        cur += 60_000;
    }
    let Some(mut hi) = found else {
        return Err(CoreError::internal("local day search bracket exhausted"));
    };
    let mut lo = prev;
    while hi - lo > 1 {
        let mid = lo + (hi - lo) / 2;
        let dt = Utc
            .timestamp_millis_opt(mid)
            .single()
            .ok_or_else(|| CoreError::internal("timestamp out of range"))?;
        if predicate(dt.with_timezone(tz).date_naive()) {
            hi = mid;
        } else {
            lo = mid;
        }
    }
    Ok(hi)
}

/// First UTC instant of `date` and first instant whose local date is > `date`.
pub fn local_day_bounds(tz_str: &str, date: NaiveDate) -> CoreResult<(i64, i64)> {
    validate_supported_date(date)?;
    let tz = parse_tz(tz_str)?;
    let midnight_utc = Utc
        .from_utc_datetime(&date.and_hms_opt(0, 0, 0).ok_or_else(|| {
            CoreError::invalid_input_detail(ErrorDetail::InvalidDate, "invalid date")
        })?)
        .timestamp_millis();
    let bracket_start = midnight_utc - Duration::hours(15).num_milliseconds();
    let bracket_end = midnight_utc + Duration::hours(39).num_milliseconds();

    let start_ms = find_first_utc_ms(&tz, bracket_start, bracket_end, |local_date| {
        local_date >= date
    })?;
    let start_local_date = Utc
        .timestamp_millis_opt(start_ms)
        .single()
        .ok_or_else(|| CoreError::internal("timestamp out of range"))?
        .with_timezone(&tz)
        .date_naive();
    if start_local_date != date {
        return Err(CoreError::skipped_date(format!(
            "date {date} does not exist in time zone {tz_str}"
        )));
    }

    let end_ms = find_first_utc_ms(&tz, start_ms, bracket_end, |local_date| local_date > date)?;
    Ok((start_ms, end_ms))
}

pub fn local_minute_of_day(local: NaiveDateTime) -> u16 {
    use chrono::Timelike;
    (local.hour() * 60 + local.minute()) as u16
}
