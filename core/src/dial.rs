//! Day dial geometry derived from the solar day snapshot.
//!
//! Angles are degrees clockwise from True North; sweeps are signed with
//! positive meaning clockwise. Sun and declination marker bearings are NOT part
//! of day geometry because they update independently of the day snapshot.

use crate::astronomy::{AvailabilityReason, WindowId};
use crate::format::normalize_azimuth_deg;

#[derive(Debug, Clone, Copy, PartialEq)]
pub enum DayArc {
    None,
    Full,
    Arc {
        start_azimuth_deg: f64,
        sweep_deg: f64,
    },
}

impl DayArc {
    /// Preserves current CompassDial.qml star-exclusion behavior.
    pub fn contains_azimuth(self, azimuth_deg: f64) -> bool {
        if !azimuth_deg.is_finite() {
            return false;
        }
        match self {
            DayArc::None => false,
            DayArc::Full => true,
            DayArc::Arc {
                start_azimuth_deg,
                sweep_deg,
            } => {
                if !start_azimuth_deg.is_finite() || !sweep_deg.is_finite() {
                    return false;
                }
                let start = normalize_azimuth_deg(start_azimuth_deg);
                let offset = normalize_azimuth_deg(azimuth_deg - start);
                if sweep_deg > 0.0 {
                    offset <= sweep_deg
                } else {
                    offset >= 360.0 + sweep_deg
                }
            }
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq)]
pub struct DialWedge {
    pub id: WindowId,
    pub valid: bool,
    pub start_azimuth_deg: f64,
    pub delta_deg: f64,
}

#[derive(Debug, Clone, PartialEq)]
pub struct DayDialGeometry {
    pub day_arc: DayArc,
    pub wedges: Vec<DialWedge>,
}

#[derive(Debug, Clone, Copy, PartialEq)]
pub struct DialEventInput {
    pub available: bool,
    pub reason: Option<AvailabilityReason>,
    pub azimuth_deg: Option<f64>,
}

#[derive(Debug, Clone, Copy, PartialEq)]
pub struct DialWindowInput {
    pub id: WindowId,
    pub available: bool,
    pub start_azimuth_deg: Option<f64>,
    pub end_azimuth_deg: Option<f64>,
}

fn finite_azimuth(event: &DialEventInput) -> Option<f64> {
    if !event.available {
        return None;
    }
    event.azimuth_deg.filter(|v| v.is_finite())
}

fn shortest_signed_delta(start_deg: f64, end_deg: f64) -> f64 {
    let mut delta = normalize_azimuth_deg(end_deg) - normalize_azimuth_deg(start_deg);
    if delta > 180.0 {
        delta -= 360.0;
    } else if delta <= -180.0 {
        delta += 360.0;
    }
    delta
}

pub fn compute_day_dial(
    sunrise: &DialEventInput,
    sunset: &DialEventInput,
    solar_noon: &DialEventInput,
    windows: &[DialWindowInput],
) -> DayDialGeometry {
    let sunrise_az = finite_azimuth(sunrise);
    let sunset_az = finite_azimuth(sunset);
    let noon_az = finite_azimuth(solar_noon);

    let polar_day = !sunrise.available
        && !sunset.available
        && sunrise.reason == Some(AvailabilityReason::AlwaysAbove)
        && sunset.reason == Some(AvailabilityReason::AlwaysAbove);
    let polar_night = !sunrise.available
        && !sunset.available
        && sunrise.reason == Some(AvailabilityReason::AlwaysBelow)
        && sunset.reason == Some(AvailabilityReason::AlwaysBelow);

    let both_events = sunrise_az.is_some() && sunset_az.is_some();
    let partial_arc = !both_events
        && !polar_day
        && !polar_night
        && noon_az.is_some()
        && (sunrise_az.is_some() || sunset_az.is_some());

    let day_arc = if polar_day {
        DayArc::Full
    } else if both_events {
        let sunrise_deg = sunrise_az.expect("checked");
        let sunset_deg = sunset_az.expect("checked");
        let clockwise_sweep = normalize_azimuth_deg(sunset_deg - sunrise_deg);
        let mut arc_sweep = clockwise_sweep;
        if let Some(noon_deg) = noon_az {
            let noon_offset = normalize_azimuth_deg(noon_deg - sunrise_deg);
            if noon_offset > clockwise_sweep + 0.001 {
                arc_sweep = clockwise_sweep - 360.0;
            }
        }
        DayArc::Arc {
            start_azimuth_deg: sunrise_deg,
            sweep_deg: arc_sweep,
        }
    } else if partial_arc {
        let noon_deg = noon_az.expect("checked");
        let clockwise_path = (90.0..=270.0).contains(&noon_deg);
        if let Some(sunrise_deg) = sunrise_az {
            let sweep = if clockwise_path {
                normalize_azimuth_deg(noon_deg - sunrise_deg)
            } else {
                -normalize_azimuth_deg(sunrise_deg - noon_deg)
            };
            DayArc::Arc {
                start_azimuth_deg: sunrise_deg,
                sweep_deg: sweep,
            }
        } else if let Some(sunset_deg) = sunset_az {
            let sweep = if clockwise_path {
                normalize_azimuth_deg(sunset_deg - noon_deg)
            } else {
                -normalize_azimuth_deg(noon_deg - sunset_deg)
            };
            DayArc::Arc {
                start_azimuth_deg: noon_deg,
                sweep_deg: sweep,
            }
        } else {
            DayArc::None
        }
    } else {
        DayArc::None
    };

    let wedges = windows
        .iter()
        .map(|window| {
            let valid = window.available
                && window.start_azimuth_deg.is_some_and(f64::is_finite)
                && window.end_azimuth_deg.is_some_and(f64::is_finite);
            if valid {
                let start = window.start_azimuth_deg.expect("checked");
                let end = window.end_azimuth_deg.expect("checked");
                DialWedge {
                    id: window.id,
                    valid: true,
                    start_azimuth_deg: start,
                    delta_deg: shortest_signed_delta(start, end),
                }
            } else {
                DialWedge {
                    id: window.id,
                    valid: false,
                    start_azimuth_deg: 0.0,
                    delta_deg: 0.0,
                }
            }
        })
        .collect();

    DayDialGeometry { day_arc, wedges }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn event(
        available: bool,
        reason: Option<AvailabilityReason>,
        az: Option<f64>,
    ) -> DialEventInput {
        DialEventInput {
            available,
            reason,
            azimuth_deg: az,
        }
    }

    fn window(id: WindowId, start: Option<f64>, end: Option<f64>) -> DialWindowInput {
        DialWindowInput {
            id,
            available: start.is_some() && end.is_some(),
            start_azimuth_deg: start,
            end_azimuth_deg: end,
        }
    }

    #[test]
    fn full_day_and_partial_arcs() {
        let geo = compute_day_dial(
            &event(true, None, Some(100.0)),
            &event(true, None, Some(260.0)),
            &event(true, None, Some(180.0)),
            &[],
        );
        assert_eq!(
            geo.day_arc,
            DayArc::Arc {
                start_azimuth_deg: 100.0,
                sweep_deg: 160.0
            }
        );

        // Partial sunrise -> noon clockwise.
        let geo = compute_day_dial(
            &event(true, None, Some(100.0)),
            &event(false, Some(AvailabilityReason::NotCrossed), None),
            &event(true, None, Some(180.0)),
            &[],
        );
        assert_eq!(
            geo.day_arc,
            DayArc::Arc {
                start_azimuth_deg: 100.0,
                sweep_deg: 80.0
            }
        );

        // Partial noon -> sunset counterclockwise.
        let geo = compute_day_dial(
            &event(false, Some(AvailabilityReason::NotCrossed), None),
            &event(true, None, Some(200.0)),
            &event(true, None, Some(10.0)),
            &[],
        );
        assert_eq!(
            geo.day_arc,
            DayArc::Arc {
                start_azimuth_deg: 10.0,
                sweep_deg: -170.0
            }
        );
    }

    #[test]
    fn polar_day_night_and_no_arc() {
        let polar_day = compute_day_dial(
            &event(false, Some(AvailabilityReason::AlwaysAbove), None),
            &event(false, Some(AvailabilityReason::AlwaysAbove), None),
            &event(true, None, Some(180.0)),
            &[],
        );
        assert_eq!(polar_day.day_arc, DayArc::Full);

        let polar_night = compute_day_dial(
            &event(false, Some(AvailabilityReason::AlwaysBelow), None),
            &event(false, Some(AvailabilityReason::AlwaysBelow), None),
            &event(true, None, Some(180.0)),
            &[],
        );
        assert_eq!(polar_night.day_arc, DayArc::None);

        let no_data = compute_day_dial(
            &event(false, Some(AvailabilityReason::NoDailyExtremum), None),
            &event(false, Some(AvailabilityReason::NoDailyExtremum), None),
            &event(false, Some(AvailabilityReason::NoDailyExtremum), None),
            &[],
        );
        assert_eq!(no_data.day_arc, DayArc::None);
    }

    #[test]
    fn southern_hemisphere_counterclockwise_and_north_wrap() {
        // Sunrise ESE -> noon north -> sunset WSW is counterclockwise (wide arc).
        let southern = compute_day_dial(
            &event(true, None, Some(100.0)),
            &event(true, None, Some(260.0)),
            &event(true, None, Some(0.0)),
            &[],
        );
        assert_eq!(
            southern.day_arc,
            DayArc::Arc {
                start_azimuth_deg: 100.0,
                sweep_deg: -200.0
            }
        );

        // North wrap: sunrise 300 -> noon 0 -> sunset 60.
        let north = compute_day_dial(
            &event(true, None, Some(300.0)),
            &event(true, None, Some(60.0)),
            &event(true, None, Some(0.0)),
            &[],
        );
        assert_eq!(
            north.day_arc,
            DayArc::Arc {
                start_azimuth_deg: 300.0,
                sweep_deg: 120.0
            }
        );
    }

    #[test]
    fn zero_clockwise_sweep_with_noon_offset_pins_minus_360() {
        let geo = compute_day_dial(
            &event(true, None, Some(100.0)),
            &event(true, None, Some(100.0)),
            &event(true, None, Some(180.0)),
            &[],
        );
        assert_eq!(
            geo.day_arc,
            DayArc::Arc {
                start_azimuth_deg: 100.0,
                sweep_deg: -360.0
            }
        );
        // -360 sweep includes every finite bearing (all stars skipped).
        for az in [0.0, 90.0, 180.0, 270.0, 359.9, -10.0, 460.0] {
            assert!(geo.day_arc.contains_azimuth(az), "bearing {az}");
        }
    }

    #[test]
    fn wedge_shortest_signed_delta_and_invalid_inputs() {
        let geo = compute_day_dial(
            &event(false, None, None),
            &event(false, None, None),
            &event(false, None, None),
            &[
                window(WindowId::MorningBlue, Some(10.0), Some(20.0)),
                window(WindowId::MorningGolden, Some(350.0), Some(10.0)),
                window(WindowId::EveningGolden, Some(20.0), Some(10.0)),
                window(WindowId::EveningBlue, Some(0.0), Some(180.0)),
            ],
        );
        assert_eq!(geo.wedges[0].delta_deg, 10.0);
        assert_eq!(geo.wedges[1].delta_deg, 20.0);
        assert_eq!(geo.wedges[2].delta_deg, -10.0);
        assert_eq!(geo.wedges[3].delta_deg, 180.0);

        let invalid = compute_day_dial(
            &event(false, None, None),
            &event(false, None, None),
            &event(false, None, None),
            &[
                DialWindowInput {
                    id: WindowId::MorningBlue,
                    available: false,
                    start_azimuth_deg: Some(10.0),
                    end_azimuth_deg: Some(20.0),
                },
                window(WindowId::MorningGolden, Some(f64::NAN), Some(20.0)),
                window(WindowId::EveningGolden, Some(10.0), Some(f64::INFINITY)),
            ],
        );
        assert!(invalid.wedges.iter().all(|w| !w.valid));
    }

    #[test]
    fn arc_membership_endpoint_behavior() {
        let positive = DayArc::Arc {
            start_azimuth_deg: 100.0,
            sweep_deg: 40.0,
        };
        assert!(positive.contains_azimuth(100.0));
        assert!(positive.contains_azimuth(140.0));
        assert!(!positive.contains_azimuth(141.0));
        assert!(!positive.contains_azimuth(99.0));

        // Negative sweep: start is outside the day arc (star kept), end is inside (star skipped).
        let negative = DayArc::Arc {
            start_azimuth_deg: 100.0,
            sweep_deg: -40.0,
        };
        assert!(!negative.contains_azimuth(100.0));
        assert!(negative.contains_azimuth(60.0));
        assert!(negative.contains_azimuth(80.0));
        assert!(negative.contains_azimuth(61.0));
        assert!(!negative.contains_azimuth(59.0));

        assert!(!DayArc::None.contains_azimuth(0.0));
        assert!(DayArc::Full.contains_azimuth(0.0));
        assert!(!DayArc::Arc {
            start_azimuth_deg: 10.0,
            sweep_deg: 0.0
        }
        .contains_azimuth(10.0));
        assert!(!positive.contains_azimuth(f64::NAN));
        assert!(!positive.contains_azimuth(f64::INFINITY));
        // Unnormalized candidate bearings are normalized first.
        assert!(positive.contains_azimuth(460.0)); // 100
        assert!(positive.contains_azimuth(-220.0)); // 140
    }

    #[test]
    fn nonfinite_event_azimuths_are_filtered() {
        let geo = compute_day_dial(
            &event(true, None, Some(f64::NAN)),
            &event(true, None, Some(200.0)),
            &event(true, None, Some(180.0)),
            &[],
        );
        // Sunrise unreachable, sunset usable + noon -> partial arc from noon to sunset.
        assert!(matches!(geo.day_arc, DayArc::Arc { .. }));
        assert_eq!(
            geo.day_arc,
            DayArc::Arc {
                start_azimuth_deg: 180.0,
                sweep_deg: 20.0
            }
        );
    }
}
