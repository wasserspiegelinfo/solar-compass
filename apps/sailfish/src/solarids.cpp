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

const char *declinationStateToken(DeclinationState state) {
    switch (state) {
    case DeclinationState::Unavailable:
        return "unavailable";
    case DeclinationState::NearZero:
        return "near_zero";
    case DeclinationState::East:
        return "east";
    case DeclinationState::West:
        return "west";
    default:
        return "unavailable";
    }
}

const char *relativeStatusKindToken(FfiRelativeStatusKind kind) {
    switch (kind) {
    case FfiRelativeStatusKind::Loading:
        return "loading";
    case FfiRelativeStatusKind::Current:
        return "current";
    case FfiRelativeStatusKind::Upcoming:
        return "upcoming";
    case FfiRelativeStatusKind::Past:
        return "past";
    case FfiRelativeStatusKind::Unavailable:
        return "unavailable";
    default:
        return "loading";
    }
}

const char *relativeBoundaryKindToken(FfiRelativeBoundaryKind kind) {
    switch (kind) {
    case FfiRelativeBoundaryKind::Sunrise:
        return "sunrise";
    case FfiRelativeBoundaryKind::Sunset:
        return "sunset";
    case FfiRelativeBoundaryKind::SolarNoon:
        return "solar_noon";
    case FfiRelativeBoundaryKind::WindowStart:
        return "window_start";
    case FfiRelativeBoundaryKind::WindowEnd:
        return "window_end";
    default:
        return "sunrise";
    }
}

const char *relativeUnavailableReasonToken(FfiRelativeUnavailableReason reason) {
    switch (reason) {
    case FfiRelativeUnavailableReason::None:
        return "";
    case FfiRelativeUnavailableReason::PolarDay:
        return "polar_day";
    case FfiRelativeUnavailableReason::PolarNight:
        return "polar_night";
    case FfiRelativeUnavailableReason::CrossesMidnight:
        return "crosses_midnight";
    case FfiRelativeUnavailableReason::NoEvents:
        return "no_events";
    case FfiRelativeUnavailableReason::SkippedDate:
        return "skipped_date";
    case FfiRelativeUnavailableReason::ScheduleError:
        return "schedule_error";
    default:
        return "no_events";
    }
}

std::vector<AppConstantEntry> appConstantsEntries() {
    std::vector<AppConstantEntry> e;
    e.reserve(96);
    const auto add = [&](const char *group, const char *key, const char *token) {
        e.push_back(AppConstantEntry{group, key, token});
    };
    add(nullptr, "currentLocationName", kCurrentLocationName);

    add("resolution", "exact", resolutionKindToken(TimeResolutionKind::Exact));
    add("resolution", "ambiguousEarliest",
        resolutionKindToken(TimeResolutionKind::AmbiguousEarliest));
    add("resolution", "gapShifted", resolutionKindToken(TimeResolutionKind::GapShifted));

    add("occurrence", "unique", occurrenceToken(LocalOccurrence::Unique));
    add("occurrence", "ambiguousFirst", occurrenceToken(LocalOccurrence::AmbiguousFirst));
    add("occurrence", "ambiguousSecond", occurrenceToken(LocalOccurrence::AmbiguousSecond));

    add("reason", "alwaysAbove", availabilityReasonToken(AvailabilityReason::AlwaysAbove));
    add("reason", "alwaysBelow", availabilityReasonToken(AvailabilityReason::AlwaysBelow));
    add("reason", "notCrossed", availabilityReasonToken(AvailabilityReason::NotCrossed));
    add("reason", "tangent", availabilityReasonToken(AvailabilityReason::Tangent));
    add("reason", "crossesMidnight",
        availabilityReasonToken(AvailabilityReason::CrossesMidnight));
    add("reason", "noDailyExtremum",
        availabilityReasonToken(AvailabilityReason::NoDailyExtremum));

    add("window", "morningBlue", windowIdToken(WindowId::MorningBlue));
    add("window", "morningGolden", windowIdToken(WindowId::MorningGolden));
    add("window", "eveningGolden", windowIdToken(WindowId::EveningGolden));
    add("window", "eveningBlue", windowIdToken(WindowId::EveningBlue));

    add("indicator", "pending", trustIndicatorToken(TrustIndicator::Pending));
    add("indicator", "good", trustIndicatorToken(TrustIndicator::Good));
    add("indicator", "bad", trustIndicatorToken(TrustIndicator::Bad));
    add("indicator", "notApplicable", trustIndicatorToken(TrustIndicator::NotApplicable));

    add("sensorReason", "warmup", sensorReasonToken(CompassSensorReason::Warmup));
    add("sensorReason", "ready", sensorReasonToken(CompassSensorReason::Ready));
    add("sensorReason", "noSensor", sensorReasonToken(CompassSensorReason::NoSensor));
    add("sensorReason", "stale", sensorReasonToken(CompassSensorReason::Stale));
    add("sensorReason", "invalid", sensorReasonToken(CompassSensorReason::Invalid));

    add("warning", "none", warningToken(CompassWarning::None));
    add("warning", "holdFlat", warningToken(CompassWarning::HoldFlat));
    add("warning", "tiltUnavailable", warningToken(CompassWarning::TiltUnavailable));
    add("warning", "declinationUnavailable",
        warningToken(CompassWarning::DeclinationUnavailable));
    add("warning", "weakFieldCaution", warningToken(CompassWarning::WeakFieldCaution));

    add("errorKind", "invalidInput", errorKindToken(ErrorKind::InvalidInput));
    add("errorKind", "invalidTimezone", errorKindToken(ErrorKind::InvalidTimezone));
    add("errorKind", "skippedDate", errorKindToken(ErrorKind::SkippedDate));
    add("errorKind", "invalidSavedData", errorKindToken(ErrorKind::InvalidSavedData));
    add("errorKind", "notFound", errorKindToken(ErrorKind::NotFound));
    add("errorKind", "internal", errorKindToken(ErrorKind::Internal));
    add("errorKind", "unavailable", errorKindToken(ErrorKind::Unavailable));

    add("errorDetail", "generic", errorDetailToken(ErrorDetail::Generic));
    add("errorDetail", "emptyName", errorDetailToken(ErrorDetail::EmptyName));
    add("errorDetail", "duplicateName", errorDetailToken(ErrorDetail::DuplicateName));
    add("errorDetail", "invalidCoordinates",
        errorDetailToken(ErrorDetail::InvalidCoordinates));
    add("errorDetail", "invalidDate", errorDetailToken(ErrorDetail::InvalidDate));
    add("errorDetail", "skippedDate", errorDetailToken(ErrorDetail::SkippedDate));
    add("errorDetail", "corruptSavedData",
        errorDetailToken(ErrorDetail::CorruptSavedData));

    add("relativeStatusKind", "loading",
        relativeStatusKindToken(FfiRelativeStatusKind::Loading));
    add("relativeStatusKind", "current",
        relativeStatusKindToken(FfiRelativeStatusKind::Current));
    add("relativeStatusKind", "upcoming",
        relativeStatusKindToken(FfiRelativeStatusKind::Upcoming));
    add("relativeStatusKind", "past", relativeStatusKindToken(FfiRelativeStatusKind::Past));
    add("relativeStatusKind", "unavailable",
        relativeStatusKindToken(FfiRelativeStatusKind::Unavailable));

    add("boundaryKind", "sunrise",
        relativeBoundaryKindToken(FfiRelativeBoundaryKind::Sunrise));
    add("boundaryKind", "sunset",
        relativeBoundaryKindToken(FfiRelativeBoundaryKind::Sunset));
    add("boundaryKind", "solarNoon",
        relativeBoundaryKindToken(FfiRelativeBoundaryKind::SolarNoon));
    add("boundaryKind", "windowStart",
        relativeBoundaryKindToken(FfiRelativeBoundaryKind::WindowStart));
    add("boundaryKind", "windowEnd",
        relativeBoundaryKindToken(FfiRelativeBoundaryKind::WindowEnd));

    add("statusReason", "polarDay",
        relativeUnavailableReasonToken(FfiRelativeUnavailableReason::PolarDay));
    add("statusReason", "polarNight",
        relativeUnavailableReasonToken(FfiRelativeUnavailableReason::PolarNight));
    add("statusReason", "crossesMidnight",
        relativeUnavailableReasonToken(FfiRelativeUnavailableReason::CrossesMidnight));
    add("statusReason", "noEvents",
        relativeUnavailableReasonToken(FfiRelativeUnavailableReason::NoEvents));
    add("statusReason", "skippedDate",
        relativeUnavailableReasonToken(FfiRelativeUnavailableReason::SkippedDate));
    add("statusReason", "scheduleError",
        relativeUnavailableReasonToken(FfiRelativeUnavailableReason::ScheduleError));

    add("declinationState", "unavailable",
        declinationStateToken(DeclinationState::Unavailable));
    add("declinationState", "nearZero",
        declinationStateToken(DeclinationState::NearZero));
    add("declinationState", "east", declinationStateToken(DeclinationState::East));
    add("declinationState", "west", declinationStateToken(DeclinationState::West));

    add("gpsError", "permissionDenied", kGpsPermissionDenied);
    add("gpsError", "timeout", kGpsTimeout);
    add("gpsError", "unavailable", kGpsUnavailable);
    add("gpsError", "invalidTimezone", kGpsInvalidTimezone);
    add("gpsError", "cancelled", kGpsCancelled);
    add("gpsError", "persistFailed", kGpsPersistFailed);
    add("gpsError", "invalidInput", kGpsInvalidInput);
    add("gpsError", "activeRequired", kGpsActiveRequired);

    add("icon", "edit", kIconEdit);
    add("icon", "delete", kIconDelete);
    add("icon", "coverRefresh", kIconCoverRefresh);

    add("colors", "windowMorningBlue", kWindowMorningBlueColor);
    add("colors", "windowMorningGolden", kWindowMorningGoldenColor);
    add("colors", "windowEveningGolden", kWindowEveningGoldenColor);
    add("colors", "windowEveningBlue", kWindowEveningBlueColor);
    add("colors", "indicatorGood", kIndicatorGoodColor);
    add("colors", "indicatorBad", kIndicatorBadColor);
    add("colors", "compassNeedle", kCompassNeedleColor);
    add("colors", "sun", kSunColor);
    add("colors", "dialHalo", kDialHaloColor);
    add("colors", "dialDaySkyInner", kDialDaySkyInnerColor);
    add("colors", "dialDaySkyOuter", kDialDaySkyOuterColor);
    add("colors", "dialNightSkyInner", kDialNightSkyInnerColor);
    add("colors", "dialNightSkyOuter", kDialNightSkyOuterColor);
    add("colors", "dialStar", kDialStarColor);
    return e;
}

} // namespace solarids
