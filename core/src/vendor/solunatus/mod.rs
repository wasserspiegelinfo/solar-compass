//! Minimal vendored subset of solunatus 0.2.0 (MIT).
//! See `core/THIRD_PARTY_NOTICES.md` for license and attribution.

pub mod sun;
pub mod units;

pub use units::{normalize_degrees, DEG_TO_RAD, RAD_TO_DEG};

use chrono::{DateTime, Datelike, TimeZone, Timelike};

/// Location on Earth, degrees; positive North/East.
#[derive(Debug, Clone, Copy, PartialEq)]
pub struct Location {
    pub lat: f64,
    pub lon: f64,
}

impl Location {
    pub fn new(lat: f64, lon: f64) -> Result<Self, String> {
        if !(-90.0..=90.0).contains(&lat) {
            return Err(format!("Invalid latitude: {lat} (must be -90 to 90)"));
        }
        if !(-180.0..=180.0).contains(&lon) {
            return Err(format!("Invalid longitude: {lon} (must be -180 to 180)"));
        }
        Ok(Self { lat, lon })
    }
}

/// Julian Day in UTC, retaining sub-second precision.
pub fn julian_day<T: TimeZone>(dt: &DateTime<T>) -> f64 {
    let utc_dt = dt.with_timezone(&chrono::Utc);
    let year = utc_dt.year() as f64;
    let month = utc_dt.month() as f64;
    let seconds_of_day = utc_dt.hour() as f64 * 3600.0
        + utc_dt.minute() as f64 * 60.0
        + utc_dt.second() as f64
        + utc_dt.nanosecond() as f64 / 1_000_000_000.0;
    let day = utc_dt.day() as f64 + seconds_of_day / 86_400.0;

    let mut y = year;
    let mut m = month;
    if month <= 2.0 {
        y -= 1.0;
        m += 12.0;
    }
    let a = (y / 100.0).floor();
    let b = 2.0 - a + (a / 4.0).floor();

    (365.25 * (y + 4716.0)).floor() + (30.6001 * (m + 1.0)).floor() + day + b - 1524.5
}

pub fn julian_century(jd: f64) -> f64 {
    (jd - 2451545.0) / 36525.0
}
