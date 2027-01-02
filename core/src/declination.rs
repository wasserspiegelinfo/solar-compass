//! Offline geomagnetic declination from the World Magnetic Model 2025.
//!
//! References: NOAA NCEI/BGS WMM2025 technical report and `WMM2025.COF`.
//! Valid for UTC instants in `[2025-01-01T00:00:00Z, 2030-01-01T00:00:00Z)`
//! at height 0 m above the WGS84 ellipsoid.

use chrono::{Datelike, NaiveDate, TimeZone, Utc};

use crate::error::{CoreError, CoreResult};

mod wmm2025;

const MAX_ORDER: usize = 12;
const SIZE: usize = MAX_ORDER + 1;
const VALID_START_MS: i64 = 1_735_689_600_000; // 2025-01-01T00:00:00Z
const VALID_END_MS: i64 = 1_893_456_000_000; // 2030-01-01T00:00:00Z
const BLACKOUT_H_NT: f64 = 2_000.0;
const CAUTION_H_NT: f64 = 6_000.0;

/// Declination for a geographic position and UTC instant.
#[derive(Debug, Clone, Copy, PartialEq)]
pub struct MagneticDeclination {
    /// Degrees east-positive: magnetic north relative to True North.
    pub declination_deg: f64,
    /// Model horizontal field strength in nT.
    pub horizontal_intensity_nt: f64,
    /// True in NOAA's caution zone (`2,000 <= H < 6,000 nT`).
    pub caution: bool,
}

fn idx(n: usize, m: usize) -> usize {
    n + m * SIZE
}

fn decimal_year(epoch_ms: i64) -> CoreResult<f64> {
    let dt = Utc
        .timestamp_millis_opt(epoch_ms)
        .single()
        .ok_or_else(|| CoreError::invalid_input("invalid UTC instant"))?;
    let year = dt.year();
    let start_date = NaiveDate::from_ymd_opt(year, 1, 1)
        .ok_or_else(|| CoreError::internal("failed to compute year start"))?;
    let next_date = NaiveDate::from_ymd_opt(year + 1, 1, 1)
        .ok_or_else(|| CoreError::internal("failed to compute next year start"))?;
    let start = Utc.from_utc_datetime(
        &start_date
            .and_hms_opt(0, 0, 0)
            .ok_or_else(|| CoreError::internal("failed to compute year start time"))?,
    );
    let next = Utc.from_utc_datetime(
        &next_date
            .and_hms_opt(0, 0, 0)
            .ok_or_else(|| CoreError::internal("failed to compute next year start time"))?,
    );
    let year_ms = (next.timestamp_millis() - start.timestamp_millis()) as f64;
    Ok(year as f64 + (epoch_ms - start.timestamp_millis()) as f64 / year_ms)
}

/// Compute WMM2025 declination at `lat_deg`, `lon_deg`, and `epoch_ms`, at 0 m
/// above the WGS84 ellipsoid.
pub fn magnetic_declination(
    lat_deg: f64,
    lon_deg: f64,
    epoch_ms: i64,
) -> CoreResult<MagneticDeclination> {
    if !lat_deg.is_finite()
        || !lon_deg.is_finite()
        || !(-90.0..=90.0).contains(&lat_deg)
        || !(-180.0..=180.0).contains(&lon_deg)
    {
        return Err(CoreError::invalid_input(
            "latitude/longitude must be finite and in range",
        ));
    }
    if lat_deg.abs() >= 90.0 {
        return Err(CoreError::unavailable(
            "geographic pole is guarded by the declination model",
        ));
    }
    if !(VALID_START_MS..VALID_END_MS).contains(&epoch_ms) {
        return Err(CoreError::unavailable(
            "instant is outside the WMM2025 validity window",
        ));
    }

    let time = decimal_year(epoch_ms)?;
    let dt = time - wmm2025::EPOCH_YEAR;

    let mut c = [[0.0_f64; SIZE]; SIZE];
    let mut cd = [[0.0_f64; SIZE]; SIZE];
    for &(n, m, g, h, dg, dh) in &wmm2025::COEFFICIENTS {
        let n = n as usize;
        let m = m as usize;
        c[m][n] = g;
        cd[m][n] = dg;
        if m != 0 {
            c[n][m - 1] = h;
            cd[n][m - 1] = dh;
        }
    }

    // Convert Schmidt-normalized Gauss coefficients to the unnormalized form
    // used by the recursion below.
    let mut snorm = [0.0_f64; SIZE * SIZE];
    let mut fn_ = [0.0_f64; SIZE];
    let mut fm = [0.0_f64; SIZE];
    let mut k = [[0.0_f64; SIZE]; SIZE];
    snorm[0] = 1.0;
    for n in 1..=MAX_ORDER {
        snorm[n] = snorm[n - 1] * (2 * n - 1) as f64 / n as f64;
        let mut j = 2.0_f64;
        for m in 0..=n {
            let n_i = n as i64;
            let m_i = m as i64;
            let k_num = (n_i - 1) * (n_i - 1) - m_i * m_i;
            k[m][n] = k_num as f64 / ((2 * n_i - 1) * (2 * n_i - 3)) as f64;
            if m > 0 {
                let flnmj = ((n - m + 1) as f64 * j) / (n + m) as f64;
                snorm[idx(n, m)] = snorm[idx(n, m - 1)] * flnmj.sqrt();
                j = 1.0;
                c[n][m - 1] *= snorm[idx(n, m)];
                cd[n][m - 1] *= snorm[idx(n, m)];
            }
            c[m][n] *= snorm[idx(n, m)];
            cd[m][n] *= snorm[idx(n, m)];
        }
        fn_[n] = (n + 1) as f64;
        fm[n] = n as f64;
    }
    k[1][1] = 0.0;

    let a = 6378.137_f64;
    let b = 6356.7523142_f64;
    let re = 6371.2_f64;
    let a2 = a * a;
    let b2 = b * b;
    let c2 = a2 - b2;
    let a4 = a2 * a2;
    let b4 = b2 * b2;
    let c4 = a4 - b4;

    let rlon = lon_deg.to_radians();
    let rlat = lat_deg.to_radians();
    let srlon = rlon.sin();
    let srlat = rlat.sin();
    let crlon = rlon.cos();
    let crlat = rlat.cos();
    let srlat2 = srlat * srlat;
    let crlat2 = crlat * crlat;

    let q = (a2 - c2 * srlat2).sqrt();
    let q1 = 0.0_f64;
    let q2 = ((q1 + a2) / (q1 + b2)) * ((q1 + a2) / (q1 + b2));
    let ct = srlat / (q2 * crlat2 + srlat2).sqrt();
    let st = (1.0 - ct * ct).max(0.0).sqrt();
    if st < 1e-12 {
        return Err(CoreError::unavailable(
            "geographic pole is guarded by the declination model",
        ));
    }
    let r2 = (a4 - c4 * srlat2) / (q * q);
    let r = r2.sqrt();
    let d = (a2 * crlat2 + b2 * srlat2).sqrt();
    let ca = d / r;
    let sa = c2 * crlat * srlat / (r * d);

    let mut sp = [0.0_f64; SIZE];
    let mut cp = [0.0_f64; SIZE];
    let mut pp = [0.0_f64; SIZE];
    sp[0] = 0.0;
    cp[0] = 1.0;
    pp[0] = 1.0;
    sp[1] = srlon;
    cp[1] = crlon;
    for m in 2..=MAX_ORDER {
        sp[m] = sp[1] * cp[m - 1] + cp[1] * sp[m - 1];
        cp[m] = cp[1] * cp[m - 1] - sp[1] * sp[m - 1];
    }

    let mut p = [0.0_f64; SIZE * SIZE];
    p[0] = 1.0;
    let mut dp = [[0.0_f64; SIZE]; SIZE];
    let mut br = 0.0_f64;
    let mut bt = 0.0_f64;
    let mut bp = 0.0_f64;
    let mut bpp = 0.0_f64;
    let aor = re / r;
    let mut ar = aor * aor;

    for n in 1..=MAX_ORDER {
        ar *= aor;
        for m in 0..=n {
            if n == m {
                p[idx(n, m)] = st * p[idx(n - 1, m - 1)];
                dp[m][n] = st * dp[m - 1][n - 1] + ct * p[idx(n - 1, m - 1)];
            } else if n == 1 && m == 0 {
                p[idx(n, m)] = ct * p[idx(n - 1, m)];
                dp[m][n] = ct * dp[m][n - 1] - st * p[idx(n - 1, m)];
            } else {
                if m > n - 2 {
                    p[idx(n - 2, m)] = 0.0;
                    dp[m][n - 2] = 0.0;
                }
                p[idx(n, m)] = ct * p[idx(n - 1, m)] - k[m][n] * p[idx(n - 2, m)];
                dp[m][n] = ct * dp[m][n - 1] - st * p[idx(n - 1, m)] - k[m][n] * dp[m][n - 2];
            }

            let g = c[m][n] + dt * cd[m][n];
            let h = if m == 0 {
                0.0
            } else {
                c[n][m - 1] + dt * cd[n][m - 1]
            };
            let par = ar * p[idx(n, m)];
            let (temp1, temp2) = if m == 0 {
                (g * cp[m], g * sp[m])
            } else {
                (g * cp[m] + h * sp[m], g * sp[m] - h * cp[m])
            };
            bt -= ar * temp1 * dp[m][n];
            bp += fm[m] * temp2 * par;
            br += fn_[n] * temp1 * par;

            if st == 0.0 && n == m {
                pp[n] = if n == 1 {
                    pp[n - 1]
                } else {
                    ct * pp[n - 1] - k[m][n] * pp[n - 2]
                };
                let parp = ar * pp[n];
                bpp += fm[m] * temp2 * parp;
            }
        }
    }

    if st == 0.0 {
        bp = bpp;
    } else {
        bp /= st;
    }

    let bx = -bt * ca - br * sa;
    let by = bp;
    let bh = (bx * bx + by * by).sqrt();
    if !bh.is_finite() {
        return Err(CoreError::unavailable(
            "declination field is not finite at this location",
        ));
    }
    let declination_deg = by.atan2(bx).to_degrees();
    if bh < BLACKOUT_H_NT {
        return Err(CoreError::unavailable(format!(
            "NOAA blackout zone: horizontal field {bh:.1} nT"
        )));
    }
    Ok(MagneticDeclination {
        declination_deg,
        horizontal_intensity_nt: bh,
        caution: bh < CAUTION_H_NT,
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    fn epoch_ms(iso: &str) -> i64 {
        chrono::DateTime::parse_from_rfc3339(iso)
            .expect("valid ISO instant")
            .timestamp_millis()
    }

    #[test]
    fn matches_pinned_wmm2025_reference_rows() {
        let cases = [
            ("2025-01-01T00:00:00Z", 80.0, 0.0, 1.28),
            ("2025-01-01T00:00:00Z", 0.0, 120.0, -0.16),
            ("2025-01-01T00:00:00Z", -80.0, -120.0, 68.78),
            ("2027-07-02T12:00:00Z", 80.0, 0.0, 2.59),
            ("2027-07-02T12:00:00Z", 0.0, 120.0, -0.24),
            ("2027-07-02T12:00:00Z", -80.0, -120.0, 68.49),
        ];
        for (iso, lat, lon, expected) in cases {
            let got = magnetic_declination(lat, lon, epoch_ms(iso)).expect("row computes");
            assert!(
                (got.declination_deg - expected).abs() <= 0.05,
                "{iso} {lat},{lon}: got {}, expected {expected}",
                got.declination_deg
            );
        }
    }

    #[test]
    fn validity_endpoints_are_exact() {
        let before = epoch_ms("2024-12-31T23:59:59Z");
        let start = epoch_ms("2025-01-01T00:00:00Z");
        let end = epoch_ms("2030-01-01T00:00:00Z");
        assert_eq!(
            magnetic_declination(52.52, 13.405, before)
                .unwrap_err()
                .kind,
            crate::ErrorKind::Unavailable
        );
        assert!(magnetic_declination(52.52, 13.405, start).is_ok());
        assert_eq!(
            magnetic_declination(52.52, 13.405, end).unwrap_err().kind,
            crate::ErrorKind::Unavailable
        );
    }

    #[test]
    fn blackout_and_caution_zones_and_longitude_wrap() {
        let valid = epoch_ms("2025-01-01T00:00:00Z");
        assert_eq!(
            magnetic_declination(89.0, -121.0, valid).unwrap_err().kind,
            crate::ErrorKind::Unavailable
        );
        let caution = magnetic_declination(82.0, 87.0, valid).expect("caution zone computes");
        assert!(caution.caution);
        assert!(caution.horizontal_intensity_nt >= BLACKOUT_H_NT);
        assert!(caution.horizontal_intensity_nt < CAUTION_H_NT);
        let east = magnetic_declination(0.0, 180.0, valid).expect("east edge");
        let west = magnetic_declination(0.0, -180.0, valid).expect("west edge");
        assert!((east.declination_deg - west.declination_deg).abs() <= 1e-9);
    }

    #[test]
    fn rejects_invalid_and_pole_inputs() {
        let valid = epoch_ms("2025-01-01T00:00:00Z");
        for (lat, lon) in [
            (f64::NAN, 0.0),
            (91.0, 0.0),
            (0.0, 181.0),
            (90.0, 0.0),
            (-90.0, 0.0),
        ] {
            assert!(magnetic_declination(lat, lon, valid).is_err());
        }
    }
}
