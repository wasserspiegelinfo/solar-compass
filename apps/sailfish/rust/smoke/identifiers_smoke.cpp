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

    check(tokenIs(solarids::relativeStatusKindToken(RelativeStatusKind::Loading), "loading"),
          "relative status loading");
    check(tokenIs(solarids::relativeStatusKindToken(RelativeStatusKind::Current), "current"),
          "relative status current");
    check(tokenIs(solarids::relativeStatusKindToken(RelativeStatusKind::Upcoming), "upcoming"),
          "relative status upcoming");
    check(tokenIs(solarids::relativeStatusKindToken(RelativeStatusKind::Past), "past"),
          "relative status past");
    check(tokenIs(solarids::relativeStatusKindToken(RelativeStatusKind::Unavailable),
                  "unavailable"),
          "relative status unavailable");

    check(tokenIs(solarids::relativeBoundaryKindToken(RelativeBoundaryKind::Sunrise), "sunrise"),
          "boundary sunrise");
    check(tokenIs(solarids::relativeBoundaryKindToken(RelativeBoundaryKind::Sunset), "sunset"),
          "boundary sunset");
    check(tokenIs(solarids::relativeBoundaryKindToken(RelativeBoundaryKind::SolarNoon),
                  "solar_noon"),
          "boundary solar_noon");
    check(tokenIs(solarids::relativeBoundaryKindToken(RelativeBoundaryKind::WindowStart),
                  "window_start"),
          "boundary window_start");
    check(tokenIs(solarids::relativeBoundaryKindToken(RelativeBoundaryKind::WindowEnd),
                  "window_end"),
          "boundary window_end");

    check(tokenIs(solarids::relativeUnavailableReasonToken(RelativeUnavailableReason::None), ""),
          "status reason none");
    check(tokenIs(solarids::relativeUnavailableReasonToken(RelativeUnavailableReason::PolarDay),
                  "polar_day"),
          "status reason polar_day");
    check(tokenIs(solarids::relativeUnavailableReasonToken(RelativeUnavailableReason::PolarNight),
                  "polar_night"),
          "status reason polar_night");
    check(tokenIs(solarids::relativeUnavailableReasonToken(
                      RelativeUnavailableReason::CrossesMidnight),
                  "crosses_midnight"),
          "status reason crosses_midnight");
    check(tokenIs(solarids::relativeUnavailableReasonToken(RelativeUnavailableReason::NoEvents),
                  "no_events"),
          "status reason no_events");
    check(tokenIs(solarids::relativeUnavailableReasonToken(
                      RelativeUnavailableReason::SkippedDate),
                  "skipped_date"),
          "status reason skipped_date");
    check(tokenIs(solarids::relativeUnavailableReasonToken(
                      RelativeUnavailableReason::ScheduleError),
                  "schedule_error"),
          "status reason schedule_error");

    check(solarids::relativeReasonFromAvailability(AvailabilityReason::AlwaysAbove)
              == RelativeReason::AlwaysAbove,
          "availability always_above maps");
    check(solarids::relativeReasonFromAvailability(AvailabilityReason::AlwaysBelow)
              == RelativeReason::AlwaysBelow,
          "availability always_below maps");
    check(solarids::relativeReasonFromAvailability(AvailabilityReason::NotCrossed)
              == RelativeReason::NotCrossed,
          "availability not_crossed maps");
    check(solarids::relativeReasonFromAvailability(AvailabilityReason::Tangent)
              == RelativeReason::Tangent,
          "availability tangent maps");
    check(solarids::relativeReasonFromAvailability(AvailabilityReason::CrossesMidnight)
              == RelativeReason::CrossesMidnight,
          "availability crosses_midnight maps");
    check(solarids::relativeReasonFromAvailability(AvailabilityReason::NoDailyExtremum)
              == RelativeReason::NoDailyExtremum,
          "availability no_daily_extremum maps");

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

    std::cout << "identifiers smoke OK\n";
    return 0;
}
