#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

#include "solarids.h"

using namespace solarcompass;

static void check(bool cond, const char *msg) {
    if (!cond) {
        std::cerr << "FAIL: " << msg << "\n";
        std::exit(1);
    }
}

static bool tokenIs(const char *actual, const char *expected) {
    return std::strcmp(actual, expected) == 0;
}

static bool tokenEq(const char *cppToken, const rust::String &rustToken) {
    return std::string(cppToken) == std::string(rustToken);
}

static bool findEntryToken(const std::vector<solarids::AppConstantEntry> &entries,
                           const char *group, const char *key, const char *token,
                           bool *found) {
    *found = false;
    const char *targetGroup = group ? group : "";
    for (const auto &entry : entries) {
        const char *entryGroup = entry.group ? entry.group : "";
        if (std::strcmp(entryGroup, targetGroup) == 0 && std::strcmp(entry.key, key) == 0) {
            *found = true;
            return std::strcmp(entry.token, token) == 0;
        }
    }
    return false;
}

static bool validateAppConstants(const std::vector<solarids::AppConstantEntry> &entries) {
    for (std::size_t i = 0; i < entries.size(); ++i) {
        for (std::size_t j = i + 1; j < entries.size(); ++j) {
            const bool sameGroup =
                (entries[i].group == nullptr && entries[j].group == nullptr)
                || (entries[i].group != nullptr && entries[j].group != nullptr
                    && std::strcmp(entries[i].group, entries[j].group) == 0);
            if (sameGroup && std::strcmp(entries[i].key, entries[j].key) == 0) {
                return false;
            }
        }
    }
    auto expect = [&](const char *group, const char *key, const rust::String &expected) {
        bool found = false;
        const std::string expectedToken = std::string(expected);
        const bool matches = findEntryToken(entries, group, key, expectedToken.c_str(), &found);
        return found && matches;
    };
    bool ok = true;
    ok = ok && expect("resolution", "exact", time_resolution_kind_token(TimeResolutionKind::Exact));
    ok = ok && expect("resolution", "ambiguousEarliest",
                      time_resolution_kind_token(TimeResolutionKind::AmbiguousEarliest));
    ok = ok && expect("resolution", "gapShifted",
                      time_resolution_kind_token(TimeResolutionKind::GapShifted));
    ok = ok && expect("occurrence", "unique", local_occurrence_token(LocalOccurrence::Unique));
    ok = ok && expect("occurrence", "ambiguousFirst",
                      local_occurrence_token(LocalOccurrence::AmbiguousFirst));
    ok = ok && expect("occurrence", "ambiguousSecond",
                      local_occurrence_token(LocalOccurrence::AmbiguousSecond));
    ok = ok && expect("reason", "alwaysAbove",
                      availability_reason_token(AvailabilityReason::AlwaysAbove));
    ok = ok && expect("reason", "alwaysBelow",
                      availability_reason_token(AvailabilityReason::AlwaysBelow));
    ok = ok && expect("reason", "notCrossed",
                      availability_reason_token(AvailabilityReason::NotCrossed));
    ok = ok && expect("reason", "tangent", availability_reason_token(AvailabilityReason::Tangent));
    ok = ok && expect("reason", "crossesMidnight",
                      availability_reason_token(AvailabilityReason::CrossesMidnight));
    ok = ok && expect("reason", "noDailyExtremum",
                      availability_reason_token(AvailabilityReason::NoDailyExtremum));
    ok = ok && expect("window", "morningBlue", window_id_token(WindowId::MorningBlue));
    ok = ok && expect("window", "morningGolden", window_id_token(WindowId::MorningGolden));
    ok = ok && expect("window", "eveningGolden", window_id_token(WindowId::EveningGolden));
    ok = ok && expect("window", "eveningBlue", window_id_token(WindowId::EveningBlue));
    ok = ok && expect("errorKind", "invalidInput", error_kind_token(ErrorKind::InvalidInput));
    ok = ok && expect("errorKind", "invalidTimezone", error_kind_token(ErrorKind::InvalidTimezone));
    ok = ok && expect("errorKind", "skippedDate", error_kind_token(ErrorKind::SkippedDate));
    ok = ok && expect("errorKind", "invalidSavedData",
                      error_kind_token(ErrorKind::InvalidSavedData));
    ok = ok && expect("errorKind", "notFound", error_kind_token(ErrorKind::NotFound));
    ok = ok && expect("errorKind", "internal", error_kind_token(ErrorKind::Internal));
    ok = ok && expect("errorKind", "unavailable", error_kind_token(ErrorKind::Unavailable));
    ok = ok && expect("errorDetail", "generic", error_detail_token(ErrorDetail::Generic));
    ok = ok && expect("errorDetail", "emptyName", error_detail_token(ErrorDetail::EmptyName));
    ok = ok && expect("errorDetail", "duplicateName",
                      error_detail_token(ErrorDetail::DuplicateName));
    ok = ok && expect("errorDetail", "invalidCoordinates",
                      error_detail_token(ErrorDetail::InvalidCoordinates));
    ok = ok && expect("errorDetail", "invalidDate", error_detail_token(ErrorDetail::InvalidDate));
    ok = ok && expect("errorDetail", "skippedDate", error_detail_token(ErrorDetail::SkippedDate));
    ok = ok && expect("errorDetail", "corruptSavedData",
                      error_detail_token(ErrorDetail::CorruptSavedData));
    ok = ok && expect("relativeStatusKind", "loading",
                      relative_status_kind_token(FfiRelativeStatusKind::Loading));
    ok = ok && expect("relativeStatusKind", "current",
                      relative_status_kind_token(FfiRelativeStatusKind::Current));
    ok = ok && expect("relativeStatusKind", "upcoming",
                      relative_status_kind_token(FfiRelativeStatusKind::Upcoming));
    ok = ok && expect("relativeStatusKind", "past",
                      relative_status_kind_token(FfiRelativeStatusKind::Past));
    ok = ok && expect("relativeStatusKind", "unavailable",
                      relative_status_kind_token(FfiRelativeStatusKind::Unavailable));
    ok = ok && expect("boundaryKind", "sunrise",
                      relative_boundary_kind_token(FfiRelativeBoundaryKind::Sunrise));
    ok = ok && expect("boundaryKind", "sunset",
                      relative_boundary_kind_token(FfiRelativeBoundaryKind::Sunset));
    ok = ok && expect("boundaryKind", "solarNoon",
                      relative_boundary_kind_token(FfiRelativeBoundaryKind::SolarNoon));
    ok = ok && expect("boundaryKind", "windowStart",
                      relative_boundary_kind_token(FfiRelativeBoundaryKind::WindowStart));
    ok = ok && expect("boundaryKind", "windowEnd",
                      relative_boundary_kind_token(FfiRelativeBoundaryKind::WindowEnd));
    ok = ok && expect("statusReason", "polarDay",
                      relative_unavailable_reason_token(FfiRelativeUnavailableReason::PolarDay));
    ok = ok && expect("statusReason", "polarNight",
                      relative_unavailable_reason_token(FfiRelativeUnavailableReason::PolarNight));
    ok = ok && expect("statusReason", "crossesMidnight",
                      relative_unavailable_reason_token(
                          FfiRelativeUnavailableReason::CrossesMidnight));
    ok = ok && expect("statusReason", "noEvents",
                      relative_unavailable_reason_token(FfiRelativeUnavailableReason::NoEvents));
    ok = ok && expect("statusReason", "skippedDate",
                      relative_unavailable_reason_token(
                          FfiRelativeUnavailableReason::SkippedDate));
    ok = ok && expect("statusReason", "scheduleError",
                      relative_unavailable_reason_token(
                          FfiRelativeUnavailableReason::ScheduleError));
    ok = ok && expect("declinationState", "unavailable",
                      declination_state_token(DeclinationState::Unavailable));
    ok = ok && expect("declinationState", "nearZero",
                      declination_state_token(DeclinationState::NearZero));
    ok = ok && expect("declinationState", "east", declination_state_token(DeclinationState::East));
    ok = ok && expect("declinationState", "west", declination_state_token(DeclinationState::West));
    return ok;
}

int main() {
    check(tokenIs(solarids::errorKindToken(ErrorKind::InvalidInput), "invalid_input"),
          "error kind invalid_input");
    check(tokenIs(solarids::errorKindToken(ErrorKind::InvalidTimezone), "invalid_timezone"),
          "error kind invalid_timezone");
    check(tokenIs(solarids::errorKindToken(ErrorKind::SkippedDate), "skipped_date"),
          "error kind skipped_date");
    check(tokenIs(solarids::errorKindToken(ErrorKind::InvalidSavedData), "invalid_saved_data"),
          "error kind invalid_saved_data");
    check(tokenIs(solarids::errorKindToken(ErrorKind::NotFound), "not_found"),
          "error kind not_found");
    check(tokenIs(solarids::errorKindToken(ErrorKind::Internal), "internal"),
          "error kind internal");
    check(tokenIs(solarids::errorKindToken(ErrorKind::Unavailable), "unavailable"),
          "error kind unavailable");

    check(tokenIs(solarids::errorDetailToken(ErrorDetail::Generic), "generic"),
          "error detail generic");
    check(tokenIs(solarids::errorDetailToken(ErrorDetail::EmptyName), "empty_name"),
          "error detail empty_name");
    check(tokenIs(solarids::errorDetailToken(ErrorDetail::DuplicateName), "duplicate_name"),
          "error detail duplicate_name");
    check(tokenIs(solarids::errorDetailToken(ErrorDetail::InvalidCoordinates),
                 "invalid_coordinates"),
          "error detail invalid_coordinates");
    check(tokenIs(solarids::errorDetailToken(ErrorDetail::InvalidDate), "invalid_date"),
          "error detail invalid_date");
    check(tokenIs(solarids::errorDetailToken(ErrorDetail::SkippedDate), "skipped_date"),
          "error detail skipped_date");
    check(tokenIs(solarids::errorDetailToken(ErrorDetail::CorruptSavedData),
                 "corrupt_saved_data"),
          "error detail corrupt_saved_data");

    check(tokenIs(solarids::availabilityReasonToken(AvailabilityReason::AlwaysAbove),
                  "always_above"),
          "reason always_above");
    check(tokenIs(solarids::availabilityReasonToken(AvailabilityReason::AlwaysBelow),
                  "always_below"),
          "reason always_below");
    check(tokenIs(solarids::availabilityReasonToken(AvailabilityReason::NotCrossed),
                  "not_crossed"),
          "reason not_crossed");
    check(tokenIs(solarids::availabilityReasonToken(AvailabilityReason::Tangent), "tangent"),
          "reason tangent");
    check(tokenIs(solarids::availabilityReasonToken(AvailabilityReason::CrossesMidnight),
                  "crosses_midnight"),
          "reason crosses_midnight");
    check(tokenIs(solarids::availabilityReasonToken(AvailabilityReason::NoDailyExtremum),
                  "no_daily_extremum"),
          "reason no_daily_extremum");

    check(tokenIs(solarids::resolutionKindToken(TimeResolutionKind::Exact), "exact"),
          "resolution exact");
    check(tokenIs(solarids::resolutionKindToken(TimeResolutionKind::AmbiguousEarliest),
                  "ambiguous_earliest"),
          "resolution ambiguous_earliest");
    check(tokenIs(solarids::resolutionKindToken(TimeResolutionKind::GapShifted),
                  "gap_shifted"),
          "resolution gap_shifted");

    check(tokenIs(solarids::occurrenceToken(LocalOccurrence::Unique), "unique"),
          "occurrence unique");
    check(tokenIs(solarids::occurrenceToken(LocalOccurrence::AmbiguousFirst),
                  "ambiguous_first"),
          "occurrence ambiguous_first");
    check(tokenIs(solarids::occurrenceToken(LocalOccurrence::AmbiguousSecond),
                  "ambiguous_second"),
          "occurrence ambiguous_second");

    check(tokenIs(solarids::windowIdToken(WindowId::MorningBlue), "morning_blue"),
          "window morning_blue");
    check(tokenIs(solarids::windowIdToken(WindowId::MorningGolden), "morning_golden"),
          "window morning_golden");
    check(tokenIs(solarids::windowIdToken(WindowId::EveningGolden), "evening_golden"),
          "window evening_golden");
    check(tokenIs(solarids::windowIdToken(WindowId::EveningBlue), "evening_blue"),
          "window evening_blue");

    check(tokenIs(solarids::trustIndicatorToken(TrustIndicator::Pending), "pending"),
          "indicator pending");
    check(tokenIs(solarids::trustIndicatorToken(TrustIndicator::Good), "good"),
          "indicator good");
    check(tokenIs(solarids::trustIndicatorToken(TrustIndicator::Bad), "bad"),
          "indicator bad");
    check(tokenIs(solarids::trustIndicatorToken(TrustIndicator::NotApplicable),
                  "not_applicable"),
          "indicator not_applicable");

    check(tokenIs(solarids::sensorReasonToken(CompassSensorReason::Warmup), "warmup"),
          "sensor warmup");
    check(tokenIs(solarids::sensorReasonToken(CompassSensorReason::Ready), "ready"),
          "sensor ready");
    check(tokenIs(solarids::sensorReasonToken(CompassSensorReason::NoSensor), "no_sensor"),
          "sensor no_sensor");
    check(tokenIs(solarids::sensorReasonToken(CompassSensorReason::Stale), "stale"),
          "sensor stale");
    check(tokenIs(solarids::sensorReasonToken(CompassSensorReason::Invalid), "invalid"),
          "sensor invalid");

    check(tokenIs(solarids::warningToken(CompassWarning::None), ""), "warning none");
    check(tokenIs(solarids::warningToken(CompassWarning::HoldFlat), "hold_flat"),
          "warning hold_flat");
    check(tokenIs(solarids::warningToken(CompassWarning::TiltUnavailable),
                  "tilt_unavailable"),
          "warning tilt_unavailable");
    check(tokenIs(solarids::warningToken(CompassWarning::DeclinationUnavailable),
                  "declination_unavailable"),
          "warning declination_unavailable");
    check(tokenIs(solarids::warningToken(CompassWarning::WeakFieldCaution),
                  "weak_field_caution"),
          "warning weak_field_caution");

    check(tokenIs(solarids::declinationStateToken(DeclinationState::Unavailable),
                  "unavailable"),
          "declination unavailable");
    check(tokenIs(solarids::declinationStateToken(DeclinationState::NearZero), "near_zero"),
          "declination near_zero");
    check(tokenIs(solarids::declinationStateToken(DeclinationState::East), "east"),
          "declination east");
    check(tokenIs(solarids::declinationStateToken(DeclinationState::West), "west"),
          "declination west");

    check(tokenIs(solarids::relativeStatusKindToken(FfiRelativeStatusKind::Loading), "loading"),
          "relative status loading");
    check(tokenIs(solarids::relativeStatusKindToken(FfiRelativeStatusKind::Current), "current"),
          "relative status current");
    check(tokenIs(solarids::relativeStatusKindToken(FfiRelativeStatusKind::Upcoming), "upcoming"),
          "relative status upcoming");
    check(tokenIs(solarids::relativeStatusKindToken(FfiRelativeStatusKind::Past), "past"),
          "relative status past");
    check(tokenIs(solarids::relativeStatusKindToken(FfiRelativeStatusKind::Unavailable),
                  "unavailable"),
          "relative status unavailable");

    check(tokenIs(solarids::relativeBoundaryKindToken(FfiRelativeBoundaryKind::Sunrise), "sunrise"),
          "boundary sunrise");
    check(tokenIs(solarids::relativeBoundaryKindToken(FfiRelativeBoundaryKind::Sunset), "sunset"),
          "boundary sunset");
    check(tokenIs(solarids::relativeBoundaryKindToken(FfiRelativeBoundaryKind::SolarNoon),
                  "solar_noon"),
          "boundary solar_noon");
    check(tokenIs(solarids::relativeBoundaryKindToken(FfiRelativeBoundaryKind::WindowStart),
                  "window_start"),
          "boundary window_start");
    check(tokenIs(solarids::relativeBoundaryKindToken(FfiRelativeBoundaryKind::WindowEnd),
                  "window_end"),
          "boundary window_end");

    check(tokenIs(solarids::relativeUnavailableReasonToken(FfiRelativeUnavailableReason::None), ""),
          "status reason none");
    check(tokenIs(solarids::relativeUnavailableReasonToken(FfiRelativeUnavailableReason::PolarDay),
                  "polar_day"),
          "status reason polar_day");
    check(tokenIs(solarids::relativeUnavailableReasonToken(FfiRelativeUnavailableReason::PolarNight),
                  "polar_night"),
          "status reason polar_night");
    check(tokenIs(solarids::relativeUnavailableReasonToken(
                      FfiRelativeUnavailableReason::CrossesMidnight),
                  "crosses_midnight"),
          "status reason crosses_midnight");
    check(tokenIs(solarids::relativeUnavailableReasonToken(FfiRelativeUnavailableReason::NoEvents),
                  "no_events"),
          "status reason no_events");
    check(tokenIs(solarids::relativeUnavailableReasonToken(
                      FfiRelativeUnavailableReason::SkippedDate),
                  "skipped_date"),
          "status reason skipped_date");
    check(tokenIs(solarids::relativeUnavailableReasonToken(
                      FfiRelativeUnavailableReason::ScheduleError),
                  "schedule_error"),
          "status reason schedule_error");

    // C++ token switches are a checked mirror of the canonical Rust tokens.
    check(tokenEq(solarids::errorKindToken(ErrorKind::InvalidInput),
                  error_kind_token(ErrorKind::InvalidInput)), "rust error invalid_input");
    check(tokenEq(solarids::errorKindToken(ErrorKind::InvalidTimezone),
                  error_kind_token(ErrorKind::InvalidTimezone)), "rust error invalid_timezone");
    check(tokenEq(solarids::errorKindToken(ErrorKind::SkippedDate),
                  error_kind_token(ErrorKind::SkippedDate)), "rust error skipped_date");
    check(tokenEq(solarids::errorKindToken(ErrorKind::InvalidSavedData),
                  error_kind_token(ErrorKind::InvalidSavedData)), "rust error invalid_saved_data");
    check(tokenEq(solarids::errorKindToken(ErrorKind::NotFound),
                  error_kind_token(ErrorKind::NotFound)), "rust error not_found");
    check(tokenEq(solarids::errorKindToken(ErrorKind::Internal),
                  error_kind_token(ErrorKind::Internal)), "rust error internal");
    check(tokenEq(solarids::errorKindToken(ErrorKind::Unavailable),
                  error_kind_token(ErrorKind::Unavailable)), "rust error unavailable");
    check(tokenEq(solarids::errorDetailToken(ErrorDetail::Generic),
                  error_detail_token(ErrorDetail::Generic)), "rust detail generic");
    check(tokenEq(solarids::errorDetailToken(ErrorDetail::EmptyName),
                  error_detail_token(ErrorDetail::EmptyName)), "rust detail empty_name");
    check(tokenEq(solarids::errorDetailToken(ErrorDetail::DuplicateName),
                  error_detail_token(ErrorDetail::DuplicateName)), "rust detail duplicate_name");
    check(tokenEq(solarids::errorDetailToken(ErrorDetail::InvalidCoordinates),
                  error_detail_token(ErrorDetail::InvalidCoordinates)),
          "rust detail invalid_coordinates");
    check(tokenEq(solarids::errorDetailToken(ErrorDetail::InvalidDate),
                  error_detail_token(ErrorDetail::InvalidDate)), "rust detail invalid_date");
    check(tokenEq(solarids::errorDetailToken(ErrorDetail::SkippedDate),
                  error_detail_token(ErrorDetail::SkippedDate)), "rust detail skipped_date");
    check(tokenEq(solarids::errorDetailToken(ErrorDetail::CorruptSavedData),
                  error_detail_token(ErrorDetail::CorruptSavedData)),
          "rust detail corrupt_saved_data");
    check(tokenEq(solarids::availabilityReasonToken(AvailabilityReason::AlwaysAbove),
                  availability_reason_token(AvailabilityReason::AlwaysAbove)),
          "rust reason always_above");
    check(tokenEq(solarids::availabilityReasonToken(AvailabilityReason::AlwaysBelow),
                  availability_reason_token(AvailabilityReason::AlwaysBelow)),
          "rust reason always_below");
    check(tokenEq(solarids::availabilityReasonToken(AvailabilityReason::NotCrossed),
                  availability_reason_token(AvailabilityReason::NotCrossed)),
          "rust reason not_crossed");
    check(tokenEq(solarids::availabilityReasonToken(AvailabilityReason::Tangent),
                  availability_reason_token(AvailabilityReason::Tangent)),
          "rust reason tangent");
    check(tokenEq(solarids::availabilityReasonToken(AvailabilityReason::CrossesMidnight),
                  availability_reason_token(AvailabilityReason::CrossesMidnight)),
          "rust reason crosses_midnight");
    check(tokenEq(solarids::availabilityReasonToken(AvailabilityReason::NoDailyExtremum),
                  availability_reason_token(AvailabilityReason::NoDailyExtremum)),
          "rust reason no_daily_extremum");
    check(tokenEq(solarids::resolutionKindToken(TimeResolutionKind::Exact),
                  time_resolution_kind_token(TimeResolutionKind::Exact)), "rust resolution exact");
    check(tokenEq(solarids::resolutionKindToken(TimeResolutionKind::AmbiguousEarliest),
                  time_resolution_kind_token(TimeResolutionKind::AmbiguousEarliest)),
          "rust resolution ambiguous_earliest");
    check(tokenEq(solarids::resolutionKindToken(TimeResolutionKind::GapShifted),
                  time_resolution_kind_token(TimeResolutionKind::GapShifted)),
          "rust resolution gap_shifted");
    check(tokenEq(solarids::occurrenceToken(LocalOccurrence::Unique),
                  local_occurrence_token(LocalOccurrence::Unique)), "rust occurrence unique");
    check(tokenEq(solarids::occurrenceToken(LocalOccurrence::AmbiguousFirst),
                  local_occurrence_token(LocalOccurrence::AmbiguousFirst)),
          "rust occurrence ambiguous_first");
    check(tokenEq(solarids::occurrenceToken(LocalOccurrence::AmbiguousSecond),
                  local_occurrence_token(LocalOccurrence::AmbiguousSecond)),
          "rust occurrence ambiguous_second");
    check(tokenEq(solarids::windowIdToken(WindowId::MorningBlue),
                  window_id_token(WindowId::MorningBlue)), "rust window morning_blue");
    check(tokenEq(solarids::windowIdToken(WindowId::MorningGolden),
                  window_id_token(WindowId::MorningGolden)), "rust window morning_golden");
    check(tokenEq(solarids::windowIdToken(WindowId::EveningGolden),
                  window_id_token(WindowId::EveningGolden)), "rust window evening_golden");
    check(tokenEq(solarids::windowIdToken(WindowId::EveningBlue),
                  window_id_token(WindowId::EveningBlue)), "rust window evening_blue");
    check(tokenEq(solarids::declinationStateToken(DeclinationState::Unavailable),
                  declination_state_token(DeclinationState::Unavailable)),
          "rust declination unavailable");
    check(tokenEq(solarids::declinationStateToken(DeclinationState::NearZero),
                  declination_state_token(DeclinationState::NearZero)),
          "rust declination near_zero");
    check(tokenEq(solarids::declinationStateToken(DeclinationState::East),
                  declination_state_token(DeclinationState::East)), "rust declination east");
    check(tokenEq(solarids::declinationStateToken(DeclinationState::West),
                  declination_state_token(DeclinationState::West)), "rust declination west");
    check(tokenEq(solarids::relativeStatusKindToken(FfiRelativeStatusKind::Loading),
                  relative_status_kind_token(FfiRelativeStatusKind::Loading)),
          "rust relative loading");
    check(tokenEq(solarids::relativeStatusKindToken(FfiRelativeStatusKind::Current),
                  relative_status_kind_token(FfiRelativeStatusKind::Current)),
          "rust relative current");
    check(tokenEq(solarids::relativeStatusKindToken(FfiRelativeStatusKind::Upcoming),
                  relative_status_kind_token(FfiRelativeStatusKind::Upcoming)),
          "rust relative upcoming");
    check(tokenEq(solarids::relativeStatusKindToken(FfiRelativeStatusKind::Past),
                  relative_status_kind_token(FfiRelativeStatusKind::Past)),
          "rust relative past");
    check(tokenEq(solarids::relativeStatusKindToken(FfiRelativeStatusKind::Unavailable),
                  relative_status_kind_token(FfiRelativeStatusKind::Unavailable)),
          "rust relative unavailable");
    check(tokenEq(solarids::relativeBoundaryKindToken(FfiRelativeBoundaryKind::Sunrise),
                  relative_boundary_kind_token(FfiRelativeBoundaryKind::Sunrise)),
          "rust boundary sunrise");
    check(tokenEq(solarids::relativeBoundaryKindToken(FfiRelativeBoundaryKind::Sunset),
                  relative_boundary_kind_token(FfiRelativeBoundaryKind::Sunset)),
          "rust boundary sunset");
    check(tokenEq(solarids::relativeBoundaryKindToken(FfiRelativeBoundaryKind::SolarNoon),
                  relative_boundary_kind_token(FfiRelativeBoundaryKind::SolarNoon)),
          "rust boundary solar_noon");
    check(tokenEq(solarids::relativeBoundaryKindToken(FfiRelativeBoundaryKind::WindowStart),
                  relative_boundary_kind_token(FfiRelativeBoundaryKind::WindowStart)),
          "rust boundary window_start");
    check(tokenEq(solarids::relativeBoundaryKindToken(FfiRelativeBoundaryKind::WindowEnd),
                  relative_boundary_kind_token(FfiRelativeBoundaryKind::WindowEnd)),
          "rust boundary window_end");
    check(tokenEq(solarids::relativeUnavailableReasonToken(FfiRelativeUnavailableReason::None),
                  relative_unavailable_reason_token(FfiRelativeUnavailableReason::None)),
          "rust status reason none");
    check(tokenEq(solarids::relativeUnavailableReasonToken(FfiRelativeUnavailableReason::PolarDay),
                  relative_unavailable_reason_token(FfiRelativeUnavailableReason::PolarDay)),
          "rust status reason polar_day");
    check(tokenEq(solarids::relativeUnavailableReasonToken(FfiRelativeUnavailableReason::PolarNight),
                  relative_unavailable_reason_token(FfiRelativeUnavailableReason::PolarNight)),
          "rust status reason polar_night");
    check(tokenEq(solarids::relativeUnavailableReasonToken(
                      FfiRelativeUnavailableReason::CrossesMidnight),
                  relative_unavailable_reason_token(FfiRelativeUnavailableReason::CrossesMidnight)),
          "rust status reason crosses_midnight");
    check(tokenEq(solarids::relativeUnavailableReasonToken(FfiRelativeUnavailableReason::NoEvents),
                  relative_unavailable_reason_token(FfiRelativeUnavailableReason::NoEvents)),
          "rust status reason no_events");
    check(tokenEq(solarids::relativeUnavailableReasonToken(
                      FfiRelativeUnavailableReason::SkippedDate),
                  relative_unavailable_reason_token(FfiRelativeUnavailableReason::SkippedDate)),
          "rust status reason skipped_date");
    check(tokenEq(solarids::relativeUnavailableReasonToken(
                      FfiRelativeUnavailableReason::ScheduleError),
                  relative_unavailable_reason_token(FfiRelativeUnavailableReason::ScheduleError)),
          "rust status reason schedule_error");

    check(std::strcmp(solarids::kFieldKind, "kind") == 0, "field kind");
    check(std::strcmp(solarids::kFieldBoundaryKind, "boundaryKind") == 0,
          "field boundaryKind");
    check(std::strcmp(solarids::kFieldWindowId, "windowId") == 0, "field windowId");
    check(std::strcmp(solarids::kFieldHours, "hours") == 0, "field hours");
    check(std::strcmp(solarids::kFieldMinutes, "minutes") == 0, "field minutes");
    check(std::strcmp(solarids::kFieldLessThanMinute, "lessThanMinute") == 0,
          "field lessThanMinute");
    check(std::strcmp(solarids::kFieldJustNow, "justNow") == 0, "field justNow");
    check(std::strcmp(solarids::kFieldTime, "time") == 0, "field time");
    check(std::strcmp(solarids::kFieldAzimuth, "azimuth") == 0, "field azimuth");
    check(std::strcmp(solarids::kFieldEpochMs, "epochMs") == 0, "field epochMs");
    check(std::strcmp(solarids::kFieldHasTime, "hasTime") == 0, "field hasTime");

    check(std::strcmp(solarids::kCurrentLocationName, "Current location") == 0,
          "stored current-location name");
    check(std::strcmp(solarids::kSettingsActiveName, "active/name") == 0,
          "settings active/name");
    check(std::strcmp(solarids::kSettingsActiveLat, "active/lat") == 0,
          "settings active/lat");
    check(std::strcmp(solarids::kSettingsActiveLon, "active/lon") == 0,
          "settings active/lon");
    check(std::strcmp(solarids::kSettingsActiveTz, "active/tz") == 0,
          "settings active/tz");
    check(std::strcmp(solarids::kSettingsSavedLocationsJson, "saved_locations_json") == 0,
          "settings saved_locations_json");
    check(std::strcmp(solarids::kSettingsFileName, "settings.ini") == 0,
          "settings file name");
    check(std::strcmp(solarids::kTraceDayRequest, "day_request") == 0, "trace day_request");
    check(std::strcmp(solarids::kTraceLiveTimerStart, "live_timer_start") == 0,
          "trace live_timer_start");
    check(std::strcmp(solarids::kTraceGpsRequestStart, "gps_request_start") == 0,
          "trace gps_request_start");
    check(std::strcmp(solarids::kTraceGpsRequestCancel, "gps_request_cancel") == 0,
          "trace gps_request_cancel");
    check(std::strcmp(solarids::kTraceGpsRequestResult, "gps_request_result") == 0,
          "trace gps_request_result");
    check(std::strcmp(solarids::kTraceCompassSensorStart, "compass_sensor_start") == 0,
          "trace compass_sensor_start");
    check(std::strcmp(solarids::kTraceCompassSensorStop, "compass_sensor_stop") == 0,
          "trace compass_sensor_stop");
    check(std::strcmp(solarids::kTracePersistFailure, "persist_failure") == 0,
          "trace persist_failure");
    check(std::strcmp(solarids::kTraceStartupSelection, "startup_selection") == 0,
          "trace startup_selection");
    check(std::strcmp(solarids::kFieldId, "id") == 0, "field id");
    check(std::strcmp(solarids::kFieldStartEpochMs, "startEpochMs") == 0,
          "field startEpochMs");
    check(std::strcmp(solarids::kFieldContext, "context") == 0, "field context");
    check(std::strcmp(solarids::kIconEdit, "image://theme/icon-m-edit") == 0,
          "icon edit");
    check(std::strcmp(solarids::kWindowMorningBlueColor, "#3fa9d6") == 0,
          "window color morning blue");
    check(std::strcmp(solarids::kDialDaySkyInnerColor, "rgba(255,244,196,0.12)") == 0,
          "dial day sky inner color");
    check(std::strcmp(solarids::kDialDaySkyOuterColor, "rgba(255,190,55,0.62)") == 0,
          "dial day sky outer color");
    check(std::strcmp(solarids::kDialNightSkyInnerColor, "rgba(18,30,58,0.58)") == 0,
          "dial night sky inner color");
    check(std::strcmp(solarids::kDialNightSkyOuterColor, "rgba(4,8,18,0.66)") == 0,
          "dial night sky outer color");
    check(std::strcmp(solarids::kDialStarColor, "rgba(255,250,225,0.85)") == 0,
          "dial star color");
    check(std::strcmp(solarids::kGpsPermissionDenied, "permission_denied") == 0,
          "gps permission_denied");


    const std::vector<solarids::AppConstantEntry> constants = solarids::appConstantsEntries();
    check(!constants.empty(), "app constant table is populated");
    check(validateAppConstants(constants), "app constant table matches Rust canonical tokens");
    std::vector<solarids::AppConstantEntry> swapped = constants;
    for (auto &entry : swapped) {
        if (entry.group && std::strcmp(entry.group, "boundaryKind") == 0
            && (std::strcmp(entry.key, "sunrise") == 0 || std::strcmp(entry.key, "sunset") == 0)) {
            entry.token = std::strcmp(entry.key, "sunrise") == 0 ? "sunset" : "sunrise";
        }
    }
    check(!validateAppConstants(swapped), "swapped app constant entries are rejected");

    std::cout << "identifiers smoke OK\n";
    return 0;
}
