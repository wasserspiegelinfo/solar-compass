#include <cstdlib>
#include <cstring>
#include <iostream>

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
    check(std::strcmp(solarids::kGpsPermissionDenied, "permission_denied") == 0,
          "gps permission_denied");

    std::cout << "identifiers smoke OK\n";
    return 0;
}
