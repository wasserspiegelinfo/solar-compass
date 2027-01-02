#include "solarids.h"

using namespace solarcompass;

namespace solarids {

const char *errorKindToken(ErrorKind kind) {
    switch (kind) {
    case ErrorKind::InvalidInput:
        return "invalid_input";
    case ErrorKind::InvalidTimezone:
        return "invalid_timezone";
    case ErrorKind::SkippedDate:
        return "skipped_date";
    case ErrorKind::InvalidSavedData:
        return "invalid_saved_data";
    case ErrorKind::NotFound:
        return "not_found";
    case ErrorKind::Internal:
        return "internal";
    case ErrorKind::Unavailable:
        return "unavailable";
    default:
        return "internal";
    }
}

const char *errorDetailToken(ErrorDetail detail) {
    switch (detail) {
    case ErrorDetail::Generic:
        return "generic";
    case ErrorDetail::EmptyName:
        return "empty_name";
    case ErrorDetail::DuplicateName:
        return "duplicate_name";
    case ErrorDetail::InvalidCoordinates:
        return "invalid_coordinates";
    case ErrorDetail::InvalidDate:
        return "invalid_date";
    case ErrorDetail::SkippedDate:
        return "skipped_date";
    case ErrorDetail::CorruptSavedData:
        return "corrupt_saved_data";
    default:
        return "generic";
    }
}

const char *availabilityReasonToken(AvailabilityReason reason) {
    switch (reason) {
    case AvailabilityReason::AlwaysAbove:
        return "always_above";
    case AvailabilityReason::AlwaysBelow:
        return "always_below";
    case AvailabilityReason::NotCrossed:
        return "not_crossed";
    case AvailabilityReason::Tangent:
        return "tangent";
    case AvailabilityReason::CrossesMidnight:
        return "crosses_midnight";
    case AvailabilityReason::NoDailyExtremum:
        return "no_daily_extremum";
    default:
        return "not_crossed";
    }
}

const char *resolutionKindToken(TimeResolutionKind kind) {
    switch (kind) {
    case TimeResolutionKind::Exact:
        return "exact";
    case TimeResolutionKind::AmbiguousEarliest:
        return "ambiguous_earliest";
    case TimeResolutionKind::GapShifted:
        return "gap_shifted";
    default:
        return "exact";
    }
}

const char *occurrenceToken(LocalOccurrence occurrence) {
    switch (occurrence) {
    case LocalOccurrence::Unique:
        return "unique";
    case LocalOccurrence::AmbiguousFirst:
        return "ambiguous_first";
    case LocalOccurrence::AmbiguousSecond:
        return "ambiguous_second";
    default:
        return "unique";
    }
}

const char *windowIdToken(WindowId id) {
    switch (id) {
    case WindowId::MorningBlue:
        return "morning_blue";
    case WindowId::MorningGolden:
        return "morning_golden";
    case WindowId::EveningGolden:
        return "evening_golden";
    case WindowId::EveningBlue:
        return "evening_blue";
    default:
        return "morning_blue";
    }
}

const char *trustIndicatorToken(TrustIndicator indicator) {
    switch (indicator) {
    case TrustIndicator::Pending:
        return "pending";
    case TrustIndicator::Good:
        return "good";
    case TrustIndicator::Bad:
        return "bad";
    case TrustIndicator::NotApplicable:
        return "not_applicable";
    default:
        return "pending";
    }
}

const char *sensorReasonToken(CompassSensorReason reason) {
    switch (reason) {
    case CompassSensorReason::Warmup:
        return "warmup";
    case CompassSensorReason::Ready:
        return "ready";
    case CompassSensorReason::NoSensor:
        return "no_sensor";
    case CompassSensorReason::Stale:
        return "stale";
    case CompassSensorReason::Invalid:
        return "invalid";
    default:
        return "warmup";
    }
}

const char *warningToken(CompassWarning warning) {
    switch (warning) {
    case CompassWarning::None:
        return "";
    case CompassWarning::HoldFlat:
        return "hold_flat";
    case CompassWarning::TiltUnavailable:
        return "tilt_unavailable";
    case CompassWarning::DeclinationUnavailable:
        return "declination_unavailable";
    case CompassWarning::WeakFieldCaution:
        return "weak_field_caution";
    default:
        return "";
    }
}

const char *relativeStatusKindToken(RelativeStatusKind kind) {
    switch (kind) {
    case RelativeStatusKind::Loading:
        return "loading";
    case RelativeStatusKind::Current:
        return "current";
    case RelativeStatusKind::Upcoming:
        return "upcoming";
    case RelativeStatusKind::Past:
        return "past";
    case RelativeStatusKind::Unavailable:
        return "unavailable";
    default:
        return "loading";
    }
}

const char *relativeBoundaryKindToken(RelativeBoundaryKind kind) {
    switch (kind) {
    case RelativeBoundaryKind::Sunrise:
        return "sunrise";
    case RelativeBoundaryKind::Sunset:
        return "sunset";
    case RelativeBoundaryKind::SolarNoon:
        return "solar_noon";
    case RelativeBoundaryKind::WindowStart:
        return "window_start";
    case RelativeBoundaryKind::WindowEnd:
        return "window_end";
    default:
        return "sunrise";
    }
}

const char *relativeUnavailableReasonToken(RelativeUnavailableReason reason) {
    switch (reason) {
    case RelativeUnavailableReason::None:
        return "";
    case RelativeUnavailableReason::PolarDay:
        return "polar_day";
    case RelativeUnavailableReason::PolarNight:
        return "polar_night";
    case RelativeUnavailableReason::CrossesMidnight:
        return "crosses_midnight";
    case RelativeUnavailableReason::NoEvents:
        return "no_events";
    case RelativeUnavailableReason::SkippedDate:
        return "skipped_date";
    case RelativeUnavailableReason::ScheduleError:
        return "schedule_error";
    default:
        return "no_events";
    }
}

RelativeReason relativeReasonFromAvailability(AvailabilityReason reason) {
    switch (reason) {
    case AvailabilityReason::AlwaysAbove:
        return RelativeReason::AlwaysAbove;
    case AvailabilityReason::AlwaysBelow:
        return RelativeReason::AlwaysBelow;
    case AvailabilityReason::NotCrossed:
        return RelativeReason::NotCrossed;
    case AvailabilityReason::Tangent:
        return RelativeReason::Tangent;
    case AvailabilityReason::CrossesMidnight:
        return RelativeReason::CrossesMidnight;
    case AvailabilityReason::NoDailyExtremum:
        return RelativeReason::NoDailyExtremum;
    default:
        return RelativeReason::None;
    }
}

} // namespace solarids
