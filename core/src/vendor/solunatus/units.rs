//! Vendored subset of solunatus 0.2.0 units (MIT).
//! See `core/THIRD_PARTY_NOTICES.md` for license and attribution.

use std::f64::consts::PI;

pub const DEG_TO_RAD: f64 = PI / 180.0;
pub const RAD_TO_DEG: f64 = 180.0 / PI;

/// Normalize an angle in degrees to the half-open range [0, 360).
pub fn normalize_degrees(angle: f64) -> f64 {
    let mut result = angle.rem_euclid(360.0);
    if result >= 360.0 {
        result = 0.0;
    }
    result
}
