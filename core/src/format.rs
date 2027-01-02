//! Locale-independent display rules.
//!
//! Core owns rounding, signs, precision, classifications and UTC-offset text.
//! Platform adapters localize already-rounded values through their locale API
//! (digits, decimal separator, minus sign, 12h/24h clock, short dates) without
//! rounding again.

/// A fixed-place decimal already rounded by core.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct RoundedDecimal {
    /// Absolute magnitude in units of `10^-places`.
    pub units: i64,
    pub places: u8,
    /// Preserves negative zero / sign classification for the adapter.
    pub negative: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SignedDegreesDisplay {
    pub value: RoundedDecimal,
    pub leading_plus: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct CoordinatesDisplay {
    pub lat: RoundedDecimal,
    pub lon: RoundedDecimal,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum DeclinationState {
    Unavailable,
    NearZero,
    East,
    West,
}

impl DeclinationState {
    pub fn as_str(self) -> &'static str {
        match self {
            DeclinationState::Unavailable => "unavailable",
            DeclinationState::NearZero => "near_zero",
            DeclinationState::East => "east",
            DeclinationState::West => "west",
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct DeclinationDisplay {
    pub state: DeclinationState,
    pub magnitude: RoundedDecimal,
}

fn scale_factor(places: u8) -> f64 {
    let mut factor = 1.0_f64;
    for _ in 0..places {
        factor *= 10.0;
    }
    factor
}

/// JS `Math.round` parity: ties round toward `+infinity`, and negative results
/// that round to zero keep their negative sign (`-0.5 -> -0`).
pub fn round_js(value: f64, places: u8) -> RoundedDecimal {
    if !value.is_finite() {
        return RoundedDecimal {
            units: 0,
            places,
            negative: false,
        };
    }
    let scaled = value * scale_factor(places);
    if !scaled.is_finite() {
        return RoundedDecimal {
            units: 0,
            places,
            negative: false,
        };
    }
    let rounded = (scaled + 0.5).floor();
    if !rounded.is_finite() || rounded.abs() > i64::MAX as f64 {
        return RoundedDecimal {
            units: 0,
            places,
            negative: false,
        };
    }
    let negative = value.is_sign_negative() && rounded <= 0.0;
    RoundedDecimal {
        units: rounded.abs() as i64,
        places,
        negative,
    }
}

/// Qt/QLocale-style fixed formatting parity: ties round away from zero.
pub fn round_half_away(value: f64, places: u8) -> RoundedDecimal {
    if !value.is_finite() {
        return RoundedDecimal {
            units: 0,
            places,
            negative: false,
        };
    }
    let scaled = value * scale_factor(places);
    if !scaled.is_finite() {
        return RoundedDecimal {
            units: 0,
            places,
            negative: false,
        };
    }
    let rounded = scaled.round();
    if !rounded.is_finite() || rounded.abs() > i64::MAX as f64 {
        return RoundedDecimal {
            units: 0,
            places,
            negative: false,
        };
    }
    let negative = (value.is_sign_negative() && rounded == 0.0) || rounded < 0.0;
    RoundedDecimal {
        units: rounded.abs() as i64,
        places,
        negative,
    }
}

/// Normalize azimuth to `[0, 360)`; non-finite input falls back to `0.0`.
pub fn normalize_azimuth_deg(deg: f64) -> f64 {
    if !deg.is_finite() {
        return 0.0;
    }
    let mut r = deg % 360.0;
    if r < 0.0 {
        r += 360.0;
    }
    if r >= 360.0 {
        r = 0.0;
    }
    r
}

pub fn degrees_display(value: f64) -> RoundedDecimal {
    round_half_away(value, 1)
}

pub fn signed_degrees_display(value: f64) -> SignedDegreesDisplay {
    SignedDegreesDisplay {
        value: round_half_away(value, 1),
        leading_plus: value.is_finite() && !value.is_sign_negative(),
    }
}

pub fn coordinates_display(lat: f64, lon: f64) -> CoordinatesDisplay {
    CoordinatesDisplay {
        lat: round_half_away(lat, 4),
        lon: round_half_away(lon, 4),
    }
}

pub fn declination_display(declination_deg: f64, available: bool) -> DeclinationDisplay {
    if !available || !declination_deg.is_finite() {
        return DeclinationDisplay {
            state: DeclinationState::Unavailable,
            magnitude: RoundedDecimal {
                units: 0,
                places: 1,
                negative: false,
            },
        };
    }
    // Current QML rounds to tenths via Math.round(deg * 10) / 10.
    let rounded_tenths = (declination_deg * 10.0 + 0.5).floor() / 10.0;
    if rounded_tenths.abs() < 0.05 {
        return DeclinationDisplay {
            state: DeclinationState::NearZero,
            magnitude: RoundedDecimal {
                units: 0,
                places: 1,
                negative: false,
            },
        };
    }
    let state = if rounded_tenths > 0.0 {
        DeclinationState::East
    } else {
        DeclinationState::West
    };
    DeclinationDisplay {
        state,
        magnitude: round_js(rounded_tenths.abs(), 1),
    }
}

pub fn needle_heading_deg(rotation_deg: f64) -> u16 {
    if !rotation_deg.is_finite() {
        return 0;
    }
    let rounded = (rotation_deg + 0.5).floor() as i64;
    rounded.rem_euclid(360) as u16
}

pub fn clamp_minute_of_day(minute: i32) -> u16 {
    minute.clamp(0, 1439) as u16
}

pub fn utc_offset_text(offset_seconds: i32) -> String {
    if offset_seconds == 0 {
        return "UTC".to_string();
    }
    let sign = if offset_seconds < 0 { '-' } else { '+' };
    let abs_seconds = (offset_seconds as i64).abs();
    let hours = abs_seconds / 3600;
    let minutes = (abs_seconds % 3600) / 60;
    format!("UTC{sign}{hours:02}:{minutes:02}")
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn js_rounding_ties_and_negative_zero_match_baseline() {
        // Math.round(-0.5) is -0, Math.round(0.5) is 1, Math.round(-1.5) is -1.
        let neg_tie = round_js(-0.05 * 10.0, 0);
        assert_eq!(neg_tie.units, 0);
        assert!(neg_tie.negative);
        assert_eq!(round_js(0.05 * 10.0, 0).units, 1);
        let neg_1_5 = round_js(-1.5, 0);
        assert_eq!(neg_1_5.units, 1);
        assert!(neg_1_5.negative);
    }

    #[test]
    fn declination_baselines_match_current_qml() {
        let near = declination_display(-0.05, true);
        assert_eq!(near.state, DeclinationState::NearZero);
        assert_eq!(near.magnitude.units, 0);
        assert!(!near.magnitude.negative);

        let near_pos = declination_display(0.04, true);
        assert_eq!(near_pos.state, DeclinationState::NearZero);

        let east = declination_display(0.05, true);
        assert_eq!(east.state, DeclinationState::East);
        assert_eq!(east.magnitude.units, 1);

        let west = declination_display(-0.06, true);
        assert_eq!(west.state, DeclinationState::West);
        assert_eq!(west.magnitude.units, 1);

        let unavailable = declination_display(10.0, false);
        assert_eq!(unavailable.state, DeclinationState::Unavailable);
    }

    #[test]
    fn signed_degrees_negative_zero_and_leading_plus() {
        let neg = signed_degrees_display(-0.04);
        assert_eq!(neg.value.units, 0);
        assert!(neg.value.negative);
        assert!(!neg.leading_plus);

        let pos = signed_degrees_display(12.34);
        assert_eq!(pos.value.units, 123);
        assert!(!pos.value.negative);
        assert!(pos.leading_plus);
    }

    #[test]
    fn coordinate_precision_is_four_places() {
        let coords = coordinates_display(52.52, 13.405);
        assert_eq!(coords.lat.units, 525200);
        assert_eq!(coords.lat.places, 4);
        assert_eq!(coords.lon.units, 134050);
        assert_eq!(coords.lon.places, 4);
    }

    #[test]
    fn needle_heading_and_normalization() {
        assert_eq!(needle_heading_deg(359.6), 0);
        assert_eq!(needle_heading_deg(12.5), 13);
        assert_eq!(needle_heading_deg(-1.5), 359);
        assert_eq!(needle_heading_deg(f64::NAN), 0);
        assert_eq!(normalize_azimuth_deg(-10.0), 350.0);
        assert_eq!(normalize_azimuth_deg(360.0), 0.0);
        assert_eq!(normalize_azimuth_deg(f64::INFINITY), 0.0);
    }

    #[test]
    fn utc_offsets_match_current_baseline() {
        assert_eq!(utc_offset_text(0), "UTC");
        assert_eq!(utc_offset_text(7200), "UTC+02:00");
        assert_eq!(utc_offset_text(-12240), "UTC-03:24");
        assert_eq!(utc_offset_text(1234), "UTC+00:20");
        assert_eq!(utc_offset_text(-1800), "UTC-00:30");
    }

    #[test]
    fn minute_of_day_is_clamped() {
        assert_eq!(clamp_minute_of_day(-5), 0);
        assert_eq!(clamp_minute_of_day(0), 0);
        assert_eq!(clamp_minute_of_day(1439), 1439);
        assert_eq!(clamp_minute_of_day(5000), 1439);
    }

    #[test]
    fn locale_separation_core_returns_structured_values_only() {
        // Core never applies locale-specific decimal separators or 12h text.
        let degrees = degrees_display(12.34);
        assert_eq!(degrees.units, 123);
        assert_eq!(degrees.places, 1);
        assert_eq!(utc_offset_text(7200), "UTC+02:00");
    }
}
