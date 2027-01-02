use solar_core::{
    AvailabilityReason, DeclinationState, ErrorDetail, ErrorKind, LocalOccurrence,
    RelativeBoundaryKind, RelativeStatusKind, RelativeUnavailableReason, TimeResolutionKind,
    WindowId,
};

#[test]
fn canonical_core_enum_tokens_preserve_stable_values() {
    for (kind, expected) in [
        (ErrorKind::InvalidInput, "invalid_input"),
        (ErrorKind::InvalidTimezone, "invalid_timezone"),
        (ErrorKind::SkippedDate, "skipped_date"),
        (ErrorKind::InvalidSavedData, "invalid_saved_data"),
        (ErrorKind::NotFound, "not_found"),
        (ErrorKind::Internal, "internal"),
        (ErrorKind::Unavailable, "unavailable"),
    ] {
        assert_eq!(kind.as_str(), expected);
    }
    for (detail, expected) in [
        (ErrorDetail::Generic, "generic"),
        (ErrorDetail::EmptyName, "empty_name"),
        (ErrorDetail::DuplicateName, "duplicate_name"),
        (ErrorDetail::InvalidCoordinates, "invalid_coordinates"),
        (ErrorDetail::InvalidDate, "invalid_date"),
        (ErrorDetail::SkippedDate, "skipped_date"),
        (ErrorDetail::CorruptSavedData, "corrupt_saved_data"),
    ] {
        assert_eq!(detail.as_str(), expected);
    }
    for (reason, expected) in [
        (AvailabilityReason::AlwaysAbove, "always_above"),
        (AvailabilityReason::AlwaysBelow, "always_below"),
        (AvailabilityReason::NotCrossed, "not_crossed"),
        (AvailabilityReason::Tangent, "tangent"),
        (AvailabilityReason::CrossesMidnight, "crosses_midnight"),
        (AvailabilityReason::NoDailyExtremum, "no_daily_extremum"),
    ] {
        assert_eq!(reason.as_str(), expected);
    }
    for (kind, expected) in [
        (TimeResolutionKind::Exact, "exact"),
        (TimeResolutionKind::AmbiguousEarliest, "ambiguous_earliest"),
        (TimeResolutionKind::GapShifted, "gap_shifted"),
    ] {
        assert_eq!(kind.as_str(), expected);
    }
    for (occurrence, expected) in [
        (LocalOccurrence::Unique, "unique"),
        (LocalOccurrence::AmbiguousFirst, "ambiguous_first"),
        (LocalOccurrence::AmbiguousSecond, "ambiguous_second"),
    ] {
        assert_eq!(occurrence.as_str(), expected);
    }
    for (id, expected) in [
        (WindowId::MorningBlue, "morning_blue"),
        (WindowId::MorningGolden, "morning_golden"),
        (WindowId::EveningGolden, "evening_golden"),
        (WindowId::EveningBlue, "evening_blue"),
    ] {
        assert_eq!(id.as_str(), expected);
    }
    for (state, expected) in [
        (DeclinationState::Unavailable, "unavailable"),
        (DeclinationState::NearZero, "near_zero"),
        (DeclinationState::East, "east"),
        (DeclinationState::West, "west"),
    ] {
        assert_eq!(state.as_str(), expected);
    }
    for (kind, expected) in [
        (RelativeStatusKind::Loading, "loading"),
        (RelativeStatusKind::Current, "current"),
        (RelativeStatusKind::Upcoming, "upcoming"),
        (RelativeStatusKind::Past, "past"),
        (RelativeStatusKind::Unavailable, "unavailable"),
    ] {
        assert_eq!(kind.as_str(), expected);
    }
    for (kind, expected) in [
        (RelativeBoundaryKind::Sunrise, "sunrise"),
        (RelativeBoundaryKind::Sunset, "sunset"),
        (RelativeBoundaryKind::SolarNoon, "solar_noon"),
        (RelativeBoundaryKind::WindowStart, "window_start"),
        (RelativeBoundaryKind::WindowEnd, "window_end"),
    ] {
        assert_eq!(kind.as_str(), expected);
    }
    for (reason, expected) in [
        (RelativeUnavailableReason::None, ""),
        (RelativeUnavailableReason::PolarDay, "polar_day"),
        (RelativeUnavailableReason::PolarNight, "polar_night"),
        (
            RelativeUnavailableReason::CrossesMidnight,
            "crosses_midnight",
        ),
        (RelativeUnavailableReason::NoEvents, "no_events"),
        (RelativeUnavailableReason::SkippedDate, "skipped_date"),
        (RelativeUnavailableReason::ScheduleError, "schedule_error"),
    ] {
        assert_eq!(reason.as_str(), expected);
    }
}
