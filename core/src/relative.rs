//! Relative solar status selection and chronological schedule ordering.
//!
//! Uses resolved UTC instants only so DST gaps/overlaps behave identically
//! across platforms.

use crate::astronomy::{AvailabilityReason, WindowId};

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum RelativeStatusKind {
    Loading,
    Current,
    Upcoming,
    Past,
    Unavailable,
}

impl RelativeStatusKind {
    pub fn as_str(self) -> &'static str {
        match self {
            RelativeStatusKind::Loading => "loading",
            RelativeStatusKind::Current => "current",
            RelativeStatusKind::Upcoming => "upcoming",
            RelativeStatusKind::Past => "past",
            RelativeStatusKind::Unavailable => "unavailable",
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum RelativeBoundaryKind {
    Sunrise,
    Sunset,
    SolarNoon,
    WindowStart,
    WindowEnd,
}

impl RelativeBoundaryKind {
    pub fn as_str(self) -> &'static str {
        match self {
            RelativeBoundaryKind::Sunrise => "sunrise",
            RelativeBoundaryKind::Sunset => "sunset",
            RelativeBoundaryKind::SolarNoon => "solar_noon",
            RelativeBoundaryKind::WindowStart => "window_start",
            RelativeBoundaryKind::WindowEnd => "window_end",
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum RelativeUnavailableReason {
    None,
    PolarDay,
    PolarNight,
    CrossesMidnight,
    NoEvents,
    SkippedDate,
    ScheduleError,
}

impl RelativeUnavailableReason {
    pub fn as_str(self) -> &'static str {
        match self {
            RelativeUnavailableReason::None => "",
            RelativeUnavailableReason::PolarDay => "polar_day",
            RelativeUnavailableReason::PolarNight => "polar_night",
            RelativeUnavailableReason::CrossesMidnight => "crosses_midnight",
            RelativeUnavailableReason::NoEvents => "no_events",
            RelativeUnavailableReason::SkippedDate => "skipped_date",
            RelativeUnavailableReason::ScheduleError => "schedule_error",
        }
    }
}

#[derive(Debug, Clone, PartialEq)]
pub struct RelativeStatusSelection {
    pub kind: RelativeStatusKind,
    pub boundary_kind: RelativeBoundaryKind,
    pub window_id: Option<WindowId>,
    pub boundary_epoch_ms: i64,
    pub hours: i32,
    pub minutes: i32,
    pub less_than_minute: bool,
    pub just_now: bool,
    pub reason: RelativeUnavailableReason,
}

impl RelativeStatusSelection {
    pub fn window_id_token(&self) -> String {
        self.window_id
            .map(window_id_token)
            .unwrap_or_default()
            .to_string()
    }
}

fn window_id_token(id: WindowId) -> &'static str {
    match id {
        WindowId::MorningBlue => "morning_blue",
        WindowId::MorningGolden => "morning_golden",
        WindowId::EveningGolden => "evening_golden",
        WindowId::EveningBlue => "evening_blue",
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Default)]
pub struct RelativeEventInput {
    pub available: bool,
    pub has_time: bool,
    pub epoch_ms: i64,
    pub reason: Option<AvailabilityReason>,
}

#[derive(Debug, Clone, Copy, PartialEq)]
pub struct RelativeWindowInput {
    pub id: WindowId,
    pub available: bool,
    pub has_start: bool,
    pub has_end: bool,
    pub start_epoch_ms: i64,
    pub end_epoch_ms: i64,
    pub reason: Option<AvailabilityReason>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ScheduleEventOrderInput {
    pub has_time: bool,
    pub epoch_ms: i64,
    pub canonical_rank: i32,
}

fn valid_relative_window(window: &RelativeWindowInput) -> bool {
    window.available
        && window.has_start
        && window.has_end
        && window.end_epoch_ms > window.start_epoch_ms
}

fn relative_boundary_rank(kind: RelativeBoundaryKind) -> i32 {
    match kind {
        RelativeBoundaryKind::WindowStart => 0,
        RelativeBoundaryKind::WindowEnd => 1,
        RelativeBoundaryKind::Sunrise => 2,
        RelativeBoundaryKind::Sunset => 3,
        RelativeBoundaryKind::SolarNoon => 4,
    }
}

fn unavailable_relative_status(reason: RelativeUnavailableReason) -> RelativeStatusSelection {
    RelativeStatusSelection {
        kind: RelativeStatusKind::Unavailable,
        boundary_kind: RelativeBoundaryKind::Sunrise,
        window_id: None,
        boundary_epoch_ms: 0,
        hours: 0,
        minutes: 0,
        less_than_minute: false,
        just_now: false,
        reason,
    }
}

fn set_relative_duration(delta_ms: i64, out: &mut RelativeStatusSelection) {
    let delta_ms = delta_ms.max(0);
    if out.kind == RelativeStatusKind::Past && delta_ms == 0 {
        out.just_now = true;
        return;
    }
    let whole_minutes = delta_ms / 60_000;
    let remainder = delta_ms % 60_000;
    let rounded_minutes = whole_minutes + if remainder >= 30_000 { 1 } else { 0 };
    if rounded_minutes <= 0 {
        out.less_than_minute = true;
        return;
    }
    out.hours = (rounded_minutes / 60) as i32;
    out.minutes = (rounded_minutes % 60) as i32;
}

pub fn select_relative_status(
    selected_epoch_ms: i64,
    sunrise: &RelativeEventInput,
    sunset: &RelativeEventInput,
    solar_noon: &RelativeEventInput,
    windows: &[RelativeWindowInput],
) -> RelativeStatusSelection {
    let has_usable_window = windows.iter().any(valid_relative_window);
    if !has_usable_window && !sunrise.available && !sunset.available {
        if sunrise.reason == Some(AvailabilityReason::AlwaysAbove)
            && sunset.reason == Some(AvailabilityReason::AlwaysAbove)
        {
            return unavailable_relative_status(RelativeUnavailableReason::PolarDay);
        }
        if sunrise.reason == Some(AvailabilityReason::AlwaysBelow)
            && sunset.reason == Some(AvailabilityReason::AlwaysBelow)
        {
            return unavailable_relative_status(RelativeUnavailableReason::PolarNight);
        }
    }

    for window in windows {
        if valid_relative_window(window)
            && selected_epoch_ms >= window.start_epoch_ms
            && selected_epoch_ms < window.end_epoch_ms
        {
            let mut out = RelativeStatusSelection {
                kind: RelativeStatusKind::Current,
                boundary_kind: RelativeBoundaryKind::WindowEnd,
                window_id: Some(window.id),
                boundary_epoch_ms: window.end_epoch_ms,
                hours: 0,
                minutes: 0,
                less_than_minute: false,
                just_now: false,
                reason: RelativeUnavailableReason::None,
            };
            set_relative_duration(window.end_epoch_ms - selected_epoch_ms, &mut out);
            return out;
        }
    }

    let mut boundaries: Vec<(RelativeBoundaryKind, Option<WindowId>, i64, i32)> = Vec::new();
    let add_event =
        |event: &RelativeEventInput,
         kind: RelativeBoundaryKind,
         boundaries: &mut Vec<(RelativeBoundaryKind, Option<WindowId>, i64, i32)>| {
            if event.available && event.has_time {
                boundaries.push((kind, None, event.epoch_ms, relative_boundary_rank(kind)));
            }
        };
    add_event(sunrise, RelativeBoundaryKind::Sunrise, &mut boundaries);
    add_event(sunset, RelativeBoundaryKind::Sunset, &mut boundaries);
    add_event(solar_noon, RelativeBoundaryKind::SolarNoon, &mut boundaries);
    for window in windows {
        if !valid_relative_window(window) {
            continue;
        }
        boundaries.push((
            RelativeBoundaryKind::WindowStart,
            Some(window.id),
            window.start_epoch_ms,
            relative_boundary_rank(RelativeBoundaryKind::WindowStart),
        ));
        boundaries.push((
            RelativeBoundaryKind::WindowEnd,
            Some(window.id),
            window.end_epoch_ms,
            relative_boundary_rank(RelativeBoundaryKind::WindowEnd),
        ));
    }

    if boundaries.is_empty() {
        let crosses_midnight = windows
            .iter()
            .any(|w| w.reason == Some(AvailabilityReason::CrossesMidnight));
        return unavailable_relative_status(if crosses_midnight {
            RelativeUnavailableReason::CrossesMidnight
        } else {
            RelativeUnavailableReason::NoEvents
        });
    }

    let mut exact: Option<&(RelativeBoundaryKind, Option<WindowId>, i64, i32)> = None;
    let mut upcoming: Option<&(RelativeBoundaryKind, Option<WindowId>, i64, i32)> = None;
    let mut past: Option<&(RelativeBoundaryKind, Option<WindowId>, i64, i32)> = None;
    for boundary in &boundaries {
        if boundary.2 == selected_epoch_ms {
            if exact.is_none_or(|cur| boundary.3 < cur.3) {
                exact = Some(boundary);
            }
        } else if boundary.2 > selected_epoch_ms {
            if upcoming
                .is_none_or(|cur| boundary.2 < cur.2 || (boundary.2 == cur.2 && boundary.3 < cur.3))
            {
                upcoming = Some(boundary);
            }
        } else if past
            .is_none_or(|cur| boundary.2 > cur.2 || (boundary.2 == cur.2 && boundary.3 < cur.3))
        {
            past = Some(boundary);
        }
    }
    if let Some(boundary) = exact {
        let mut out = RelativeStatusSelection {
            kind: RelativeStatusKind::Past,
            boundary_kind: boundary.0,
            window_id: boundary.1,
            boundary_epoch_ms: boundary.2,
            hours: 0,
            minutes: 0,
            less_than_minute: false,
            just_now: false,
            reason: RelativeUnavailableReason::None,
        };
        set_relative_duration(0, &mut out);
        return out;
    }

    let chosen = upcoming.or(past).expect("boundaries non-empty");
    let mut out = RelativeStatusSelection {
        kind: if upcoming.is_some() {
            RelativeStatusKind::Upcoming
        } else {
            RelativeStatusKind::Past
        },
        boundary_kind: chosen.0,
        window_id: chosen.1,
        boundary_epoch_ms: chosen.2,
        hours: 0,
        minutes: 0,
        less_than_minute: false,
        just_now: false,
        reason: RelativeUnavailableReason::None,
    };
    let delta_ms = if chosen.2 >= selected_epoch_ms {
        chosen.2 - selected_epoch_ms
    } else {
        selected_epoch_ms - chosen.2
    };
    set_relative_duration(delta_ms, &mut out);
    out
}

pub fn order_schedule_events(events: &[ScheduleEventOrderInput]) -> Vec<usize> {
    let mut order: Vec<usize> = (0..events.len()).collect();
    order.sort_by(|&a, &b| {
        let ea = &events[a];
        let eb = &events[b];
        if ea.has_time != eb.has_time {
            return if ea.has_time {
                std::cmp::Ordering::Less
            } else {
                std::cmp::Ordering::Greater
            };
        }
        if ea.has_time && ea.epoch_ms != eb.epoch_ms {
            return ea.epoch_ms.cmp(&eb.epoch_ms);
        }
        ea.canonical_rank.cmp(&eb.canonical_rank)
    });
    order
}

#[cfg(test)]
mod tests {
    use super::*;

    const MINUTE: i64 = 60_000;

    fn event_at(minute: i64) -> RelativeEventInput {
        RelativeEventInput {
            available: true,
            has_time: true,
            epoch_ms: minute * MINUTE,
            reason: None,
        }
    }

    fn unavailable_event(reason: AvailabilityReason) -> RelativeEventInput {
        RelativeEventInput {
            available: false,
            has_time: false,
            epoch_ms: 0,
            reason: Some(reason),
        }
    }

    fn window_at(id: WindowId, start_minute: i64, end_minute: i64) -> RelativeWindowInput {
        RelativeWindowInput {
            id,
            available: true,
            has_start: true,
            has_end: true,
            start_epoch_ms: start_minute * MINUTE,
            end_epoch_ms: end_minute * MINUTE,
            reason: None,
        }
    }

    #[test]
    fn current_and_upcoming_window_selection() {
        let blue = vec![window_at(WindowId::MorningBlue, 10, 20)];
        let missing = RelativeEventInput::default();

        let s = select_relative_status(15 * MINUTE, &missing, &missing, &missing, &blue);
        assert_eq!(s.kind, RelativeStatusKind::Current);
        assert_eq!(s.window_id, Some(WindowId::MorningBlue));
        assert_eq!(s.hours, 0);
        assert_eq!(s.minutes, 5);
        assert!(!s.less_than_minute && !s.just_now);

        let s = select_relative_status(10 * MINUTE, &missing, &missing, &missing, &blue);
        assert_eq!(s.kind, RelativeStatusKind::Current);
        assert_eq!(s.minutes, 10);

        let s = select_relative_status(20 * MINUTE - 10_000, &missing, &missing, &missing, &blue);
        assert_eq!(s.kind, RelativeStatusKind::Current);
        assert!(s.less_than_minute);
        assert_eq!(s.minutes, 0);

        let s = select_relative_status(20 * MINUTE, &missing, &missing, &missing, &blue);
        assert_eq!(s.kind, RelativeStatusKind::Past);
        assert_eq!(s.boundary_kind, RelativeBoundaryKind::WindowEnd);
        assert_eq!(s.window_id, Some(WindowId::MorningBlue));
        assert!(s.just_now && s.hours == 0 && s.minutes == 0);

        let adjacent = vec![
            window_at(WindowId::MorningBlue, 10, 20),
            window_at(WindowId::MorningGolden, 20, 30),
        ];
        let s = select_relative_status(20 * MINUTE, &missing, &missing, &missing, &adjacent);
        assert_eq!(s.kind, RelativeStatusKind::Current);
        assert_eq!(s.window_id, Some(WindowId::MorningGolden));
        assert_eq!(s.minutes, 10);

        let s = select_relative_status(0, &missing, &missing, &missing, &blue);
        assert_eq!(s.kind, RelativeStatusKind::Upcoming);
        assert_eq!(s.boundary_kind, RelativeBoundaryKind::WindowStart);
        assert_eq!(s.minutes, 10);
    }

    #[test]
    fn event_boundaries_and_exact_precedence() {
        let missing = RelativeEventInput::default();
        let s = select_relative_status(0, &event_at(5), &event_at(25), &event_at(15), &[]);
        assert_eq!(s.kind, RelativeStatusKind::Upcoming);
        assert_eq!(s.boundary_kind, RelativeBoundaryKind::Sunrise);
        assert_eq!(s.minutes, 5);

        let s = select_relative_status(6 * MINUTE, &event_at(5), &event_at(25), &event_at(15), &[]);
        assert_eq!(s.boundary_kind, RelativeBoundaryKind::SolarNoon);
        assert_eq!(s.minutes, 9);

        let s =
            select_relative_status(20 * MINUTE, &event_at(5), &event_at(25), &event_at(15), &[]);
        assert_eq!(s.boundary_kind, RelativeBoundaryKind::Sunset);
        assert_eq!(s.minutes, 5);

        // Exact noon wins over later sunset (just-happened).
        let s =
            select_relative_status(15 * MINUTE, &event_at(5), &event_at(25), &event_at(15), &[]);
        assert_eq!(s.kind, RelativeStatusKind::Past);
        assert_eq!(s.boundary_kind, RelativeBoundaryKind::SolarNoon);
        assert!(s.just_now);

        // Exact sunrise wins over later noon.
        let s = select_relative_status(5 * MINUTE, &event_at(5), &event_at(25), &event_at(15), &[]);
        assert_eq!(s.boundary_kind, RelativeBoundaryKind::Sunrise);
        assert!(s.just_now);

        let s = select_relative_status(
            25 * MINUTE,
            &missing,
            &missing,
            &missing,
            &[window_at(WindowId::MorningBlue, 10, 20)],
        );
        assert_eq!(s.kind, RelativeStatusKind::Past);
        assert_eq!(s.boundary_kind, RelativeBoundaryKind::WindowEnd);
        assert_eq!(s.window_id, Some(WindowId::MorningBlue));
        assert_eq!(s.minutes, 5);
        assert!(!s.just_now);
    }

    #[test]
    fn duration_rounding_and_split() {
        let missing = RelativeEventInput::default();
        assert_eq!(
            select_relative_status(0, &missing, &missing, &event_at(45), &[]).minutes,
            45
        );
        let s = select_relative_status(0, &missing, &missing, &event_at(135), &[]);
        assert_eq!((s.hours, s.minutes), (2, 15));
        let s = select_relative_status(0, &missing, &missing, &event_at(60), &[]);
        assert_eq!((s.hours, s.minutes), (1, 0));
        let s =
            select_relative_status(10 * MINUTE - 10_000, &missing, &missing, &event_at(10), &[]);
        assert!(s.less_than_minute && s.hours == 0 && s.minutes == 0);
        let s =
            select_relative_status(10 * MINUTE - 30_000, &missing, &missing, &event_at(10), &[]);
        assert!(!s.less_than_minute && s.minutes == 1);
    }

    #[test]
    fn tie_order_invalid_windows_and_pre_1970() {
        let missing = RelativeEventInput::default();
        let s = select_relative_status(
            0,
            &event_at(10),
            &missing,
            &missing,
            &[window_at(WindowId::MorningBlue, 10, 20)],
        );
        assert_eq!(s.kind, RelativeStatusKind::Upcoming);
        assert_eq!(s.boundary_kind, RelativeBoundaryKind::WindowStart);

        let s = select_relative_status(
            30 * MINUTE,
            &event_at(20),
            &missing,
            &missing,
            &[window_at(WindowId::MorningBlue, 10, 20)],
        );
        assert_eq!(s.kind, RelativeStatusKind::Past);
        assert_eq!(s.boundary_kind, RelativeBoundaryKind::WindowEnd);

        let mut invalid = window_at(WindowId::MorningBlue, 10, 10);
        let s = select_relative_status(15 * MINUTE, &missing, &missing, &missing, &[invalid]);
        assert_eq!(s.kind, RelativeStatusKind::Unavailable);
        assert_eq!(s.reason, RelativeUnavailableReason::NoEvents);

        invalid = window_at(WindowId::MorningBlue, 10, 20);
        invalid.available = false;
        let s = select_relative_status(15 * MINUTE, &missing, &missing, &missing, &[invalid]);
        assert_eq!(s.reason, RelativeUnavailableReason::NoEvents);

        invalid = window_at(WindowId::MorningBlue, 10, 20);
        invalid.has_start = false;
        let s = select_relative_status(15 * MINUTE, &missing, &missing, &missing, &[invalid]);
        assert_eq!(s.reason, RelativeUnavailableReason::NoEvents);

        let s = select_relative_status(-10 * MINUTE, &missing, &missing, &event_at(-1), &[]);
        assert_eq!(s.kind, RelativeStatusKind::Upcoming);
        assert_eq!(s.minutes, 9);

        let s = select_relative_status(
            -15 * MINUTE,
            &missing,
            &missing,
            &missing,
            &[window_at(WindowId::MorningBlue, -20, -10)],
        );
        assert_eq!(s.kind, RelativeStatusKind::Current);
        assert_eq!(s.minutes, 5);
    }

    #[test]
    fn dst_utc_instants() {
        let spring_start = 1_774_746_000_000_i64;
        let spring_end = 1_774_749_600_000_i64;
        let fall_start = 1_792_888_200_000_i64;
        let fall_end = 1_792_891_800_000_i64;
        let missing = RelativeEventInput::default();
        let spring = RelativeWindowInput {
            id: WindowId::MorningBlue,
            available: true,
            has_start: true,
            has_end: true,
            start_epoch_ms: spring_start,
            end_epoch_ms: spring_end,
            reason: None,
        };
        let s = select_relative_status(
            spring_start - MINUTE,
            &missing,
            &missing,
            &missing,
            &[spring],
        );
        assert_eq!(s.kind, RelativeStatusKind::Upcoming);
        assert_eq!(s.minutes, 1);
        let s =
            select_relative_status(spring_end - MINUTE, &missing, &missing, &missing, &[spring]);
        assert_eq!(s.kind, RelativeStatusKind::Current);
        assert_eq!(s.minutes, 1);

        let fall = RelativeWindowInput {
            id: WindowId::EveningGolden,
            available: true,
            has_start: true,
            has_end: true,
            start_epoch_ms: fall_start,
            end_epoch_ms: fall_end,
            reason: None,
        };
        let s = select_relative_status(fall_start + MINUTE, &missing, &missing, &missing, &[fall]);
        assert_eq!(s.kind, RelativeStatusKind::Current);
        assert_eq!(s.minutes, 59);
    }

    #[test]
    fn polar_and_unavailable_reasons() {
        let missing = RelativeEventInput::default();
        let blue = [window_at(WindowId::MorningBlue, 10, 20)];
        let s = select_relative_status(
            0,
            &unavailable_event(AvailabilityReason::AlwaysAbove),
            &unavailable_event(AvailabilityReason::AlwaysAbove),
            &event_at(720),
            &[],
        );
        assert_eq!(s.kind, RelativeStatusKind::Unavailable);
        assert_eq!(s.reason, RelativeUnavailableReason::PolarDay);

        let s = select_relative_status(
            0,
            &unavailable_event(AvailabilityReason::AlwaysBelow),
            &unavailable_event(AvailabilityReason::AlwaysBelow),
            &event_at(720),
            &[],
        );
        assert_eq!(s.reason, RelativeUnavailableReason::PolarNight);

        let s = select_relative_status(
            0,
            &unavailable_event(AvailabilityReason::AlwaysBelow),
            &unavailable_event(AvailabilityReason::AlwaysBelow),
            &event_at(720),
            &blue,
        );
        assert_eq!(s.kind, RelativeStatusKind::Upcoming);
        assert_eq!(s.boundary_kind, RelativeBoundaryKind::WindowStart);
        assert_eq!(s.minutes, 10);

        let mut crossing = RelativeWindowInput {
            id: WindowId::EveningBlue,
            available: false,
            has_start: false,
            has_end: false,
            start_epoch_ms: 0,
            end_epoch_ms: 0,
            reason: Some(AvailabilityReason::CrossesMidnight),
        };
        let not_crossed = unavailable_event(AvailabilityReason::NotCrossed);
        let no_noon = unavailable_event(AvailabilityReason::NoDailyExtremum);
        let s = select_relative_status(0, &not_crossed, &not_crossed, &no_noon, &[crossing]);
        assert_eq!(s.reason, RelativeUnavailableReason::CrossesMidnight);

        crossing.reason = Some(AvailabilityReason::NotCrossed);
        let s = select_relative_status(0, &not_crossed, &not_crossed, &no_noon, &[crossing]);
        assert_eq!(s.reason, RelativeUnavailableReason::NoEvents);

        let s = select_relative_status(0, &missing, &missing, &missing, &[]);
        assert_eq!(s.kind, RelativeStatusKind::Unavailable);
        assert_eq!(s.reason, RelativeUnavailableReason::NoEvents);
    }

    #[test]
    fn schedule_event_order_is_chronological_with_untimed_last() {
        let events = [
            ScheduleEventOrderInput {
                has_time: true,
                epoch_ms: 79_200_000,
                canonical_rank: 0,
            },
            ScheduleEventOrderInput {
                has_time: true,
                epoch_ms: 14_400_000,
                canonical_rank: 1,
            },
            ScheduleEventOrderInput {
                has_time: true,
                epoch_ms: 36_000_000,
                canonical_rank: 2,
            },
        ];
        assert_eq!(order_schedule_events(&events), vec![1, 2, 0]);

        let polar = [
            ScheduleEventOrderInput {
                has_time: false,
                epoch_ms: 0,
                canonical_rank: 0,
            },
            ScheduleEventOrderInput {
                has_time: true,
                epoch_ms: 43_200_000,
                canonical_rank: 1,
            },
            ScheduleEventOrderInput {
                has_time: false,
                epoch_ms: 0,
                canonical_rank: 2,
            },
        ];
        assert_eq!(order_schedule_events(&polar), vec![1, 0, 2]);
    }

    #[test]
    fn token_methods_preserve_existing_values() {
        assert_eq!(RelativeStatusKind::Loading.as_str(), "loading");
        assert_eq!(RelativeStatusKind::Current.as_str(), "current");
        assert_eq!(RelativeStatusKind::Upcoming.as_str(), "upcoming");
        assert_eq!(RelativeStatusKind::Past.as_str(), "past");
        assert_eq!(RelativeStatusKind::Unavailable.as_str(), "unavailable");
        assert_eq!(RelativeBoundaryKind::Sunrise.as_str(), "sunrise");
        assert_eq!(RelativeBoundaryKind::Sunset.as_str(), "sunset");
        assert_eq!(RelativeBoundaryKind::SolarNoon.as_str(), "solar_noon");
        assert_eq!(RelativeBoundaryKind::WindowStart.as_str(), "window_start");
        assert_eq!(RelativeBoundaryKind::WindowEnd.as_str(), "window_end");
        assert_eq!(RelativeUnavailableReason::None.as_str(), "");
        assert_eq!(RelativeUnavailableReason::PolarDay.as_str(), "polar_day");
        assert_eq!(
            RelativeUnavailableReason::PolarNight.as_str(),
            "polar_night"
        );
        assert_eq!(
            RelativeUnavailableReason::CrossesMidnight.as_str(),
            "crosses_midnight"
        );
        assert_eq!(RelativeUnavailableReason::NoEvents.as_str(), "no_events");
        assert_eq!(
            RelativeUnavailableReason::SkippedDate.as_str(),
            "skipped_date"
        );
        assert_eq!(
            RelativeUnavailableReason::ScheduleError.as_str(),
            "schedule_error"
        );
    }
}
