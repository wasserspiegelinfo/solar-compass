// NOAA Solar Calculations, vendored subset of solunatus 0.2.0 (MIT).
// Based on NOAA's solar position algorithms:
// https://gml.noaa.gov/grad/solcalc/calcdetails.html
// See `core/THIRD_PARTY_NOTICES.md` for license and attribution.
// Patched in solar-core for clamping, pole/zenith guards, strict [0,360)
// normalization, and sub-second precision.

use super::{julian_century, julian_day, normalize_degrees, Location, DEG_TO_RAD, RAD_TO_DEG};
use chrono::{DateTime, Timelike};

/// Solar position: geometric elevation and azimuth clockwise from True North.
#[derive(Debug, Clone, Copy)]
pub struct SolarPosition {
    pub altitude: f64,
    pub azimuth: f64,
}

fn sun_geom_mean_long(t: f64) -> f64 {
    let l0 = 280.46646 + t * (36000.76983 + t * 0.0003032);
    normalize_degrees(l0)
}

fn sun_geom_mean_anom(t: f64) -> f64 {
    357.52911 + t * (35999.05029 - 0.0001537 * t)
}

fn earth_orbit_eccentricity(t: f64) -> f64 {
    0.016708634 - t * (0.000042037 + 0.0000001267 * t)
}

fn sun_eq_of_center(t: f64) -> f64 {
    let m = sun_geom_mean_anom(t) * DEG_TO_RAD;
    (1.914602 - t * (0.004817 + 0.000014 * t)) * m.sin()
        + (0.019993 - 0.000101 * t) * (2.0 * m).sin()
        + 0.000289 * (3.0 * m).sin()
}

fn sun_true_long(t: f64) -> f64 {
    sun_geom_mean_long(t) + sun_eq_of_center(t)
}

fn sun_apparent_long(t: f64) -> f64 {
    let o = sun_true_long(t);
    let omega = 125.04 - 1934.136 * t;
    o - 0.00569 - 0.00478 * (omega * DEG_TO_RAD).sin()
}

fn mean_obliquity_of_ecliptic(t: f64) -> f64 {
    let seconds = 21.448 - t * (46.8150 + t * (0.00059 - t * 0.001813));
    23.0 + (26.0 + (seconds / 60.0)) / 60.0
}

fn obliquity_correction(t: f64) -> f64 {
    let e0 = mean_obliquity_of_ecliptic(t);
    let omega = 125.04 - 1934.136 * t;
    e0 + 0.00256 * (omega * DEG_TO_RAD).cos()
}

fn sun_declination(t: f64) -> f64 {
    let e = obliquity_correction(t);
    let lambda = sun_apparent_long(t);
    let sint = ((e * DEG_TO_RAD).sin() * (lambda * DEG_TO_RAD).sin()).clamp(-1.0, 1.0);
    sint.asin() * RAD_TO_DEG
}

/// Equation of time in minutes.
pub fn equation_of_time(t: f64) -> f64 {
    let epsilon = obliquity_correction(t);
    let l0 = sun_geom_mean_long(t);
    let e = earth_orbit_eccentricity(t);
    let m = sun_geom_mean_anom(t);

    let y = (epsilon * DEG_TO_RAD / 2.0).tan().powi(2);

    let sin2l0 = (2.0 * l0 * DEG_TO_RAD).sin();
    let sinm = (m * DEG_TO_RAD).sin();
    let cos2l0 = (2.0 * l0 * DEG_TO_RAD).cos();
    let sin4l0 = (4.0 * l0 * DEG_TO_RAD).sin();
    let sin2m = (2.0 * m * DEG_TO_RAD).sin();

    let etime = y * sin2l0 - 2.0 * e * sinm + 4.0 * e * y * sinm * cos2l0
        - 0.5 * y * y * sin4l0
        - 1.25 * e * e * sin2m;

    4.0 * etime * RAD_TO_DEG
}

/// Geometric (unrefracted) sun position at a UTC instant.
pub fn solar_position(location: &Location, dt: &DateTime<chrono::Utc>) -> SolarPosition {
    let jd = julian_day(dt);
    let t = julian_century(jd);

    let dec = sun_declination(t);
    let eqtime = equation_of_time(t);

    let time_offset = eqtime + 4.0 * location.lon;
    let true_solar_time = dt.hour() as f64 * 60.0
        + dt.minute() as f64
        + dt.second() as f64 / 60.0
        + dt.nanosecond() as f64 / 60_000_000_000.0
        + time_offset;

    let ha = (true_solar_time / 4.0) - 180.0;

    let lat_rad = location.lat * DEG_TO_RAD;
    let dec_rad = dec * DEG_TO_RAD;
    let ha_rad = ha * DEG_TO_RAD;

    let sin_alt = lat_rad.sin() * dec_rad.sin() + lat_rad.cos() * dec_rad.cos() * ha_rad.cos();
    let altitude = sin_alt.clamp(-1.0, 1.0).asin() * RAD_TO_DEG;

    let azimuth = if location.lat.abs() >= 90.0 - 1e-10 || altitude.abs() >= 90.0 - 1e-10 {
        0.0
    } else {
        let altitude_rad = altitude * DEG_TO_RAD;
        let cos_lat = lat_rad.cos();
        let cos_alt = altitude_rad.cos();
        if cos_lat.abs() < 1e-12 || cos_alt.abs() < 1e-12 {
            0.0
        } else {
            let cos_az = (dec_rad.sin() - lat_rad.sin() * altitude_rad.sin()) / (cos_lat * cos_alt);
            let sin_az = -ha_rad.sin() * dec_rad.cos() / cos_alt;
            let mut az = sin_az.atan2(cos_az) * RAD_TO_DEG;
            az = az.rem_euclid(360.0);
            if az >= 360.0 {
                az = 0.0;
            }
            az
        }
    };

    SolarPosition { altitude, azimuth }
}

#[cfg(test)]
mod tests {
    use super::*;
    use chrono::{TimeZone, Utc};

    #[test]
    fn equation_of_time_jan_2000() {
        let dt = Utc.with_ymd_and_hms(2000, 1, 1, 12, 0, 0).unwrap();
        let t = julian_century(julian_day(&dt));
        let eqtime = equation_of_time(t);
        assert!((eqtime - (-3.0)).abs() < 1.0);
    }

    #[test]
    fn azimuth_is_always_in_half_open_range() {
        let loc = Location::new(48.0, 9.0).unwrap();
        let dt = Utc.with_ymd_and_hms(2026, 3, 20, 0, 0, 0).unwrap();
        let p = solar_position(&loc, &dt);
        assert!((0.0..360.0).contains(&p.azimuth));
        assert!(p.elevation_is_finite());
    }

    trait ElevationIsFinite {
        fn elevation_is_finite(&self) -> bool;
    }
    impl ElevationIsFinite for SolarPosition {
        fn elevation_is_finite(&self) -> bool {
            self.altitude.is_finite() && self.azimuth.is_finite()
        }
    }
}
