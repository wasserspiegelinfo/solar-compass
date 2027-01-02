#ifndef SOLARIDS_H
#define SOLARIDS_H

#include <vector>

#include "solarcompass_core.h"
#include "solarstate.h"

// Stable identifiers shared across FFI, C++ and QML. These values are
// persistence/wire/UI-contract tokens and must not be localized or renamed.
namespace solarids {

constexpr const char *kCurrentLocationName = "Current location";
constexpr const char *kSettingsActiveName = "active/name";
constexpr const char *kSettingsActiveLat = "active/lat";
constexpr const char *kSettingsActiveLon = "active/lon";
constexpr const char *kSettingsActiveTz = "active/tz";
constexpr const char *kSettingsSavedLocationsJson = "saved_locations_json";
constexpr const char *kSettingsFileName = "settings.ini";
constexpr const char *kSettingsTempSuffix = ".tmp";

constexpr const char *kTraceDayRequest = "day_request";
constexpr const char *kTraceLiveTimerStart = "live_timer_start";
constexpr const char *kTraceGpsRequestStart = "gps_request_start";
constexpr const char *kTraceGpsRequestCancel = "gps_request_cancel";
constexpr const char *kTraceGpsRequestResult = "gps_request_result";
constexpr const char *kTraceCompassSensorStart = "compass_sensor_start";
constexpr const char *kTraceCompassSensorStop = "compass_sensor_stop";
constexpr const char *kTracePersistFailure = "persist_failure";
constexpr const char *kTraceStartupSelection = "startup_selection";
constexpr const char *kTraceResultSuccess = "success";
constexpr const char *kTraceResultError = "error";
constexpr const char *kTraceModeAuto = "auto";
constexpr const char *kTraceModeManual = "manual";

constexpr const char *kFieldId = "id";
constexpr const char *kFieldAvailable = "available";
constexpr const char *kFieldHasReason = "hasReason";
constexpr const char *kFieldReason = "reason";
constexpr const char *kFieldStartTime = "startTime";
constexpr const char *kFieldEndTime = "endTime";
constexpr const char *kFieldStartAzimuth = "startAzimuth";
constexpr const char *kFieldEndAzimuth = "endAzimuth";
constexpr const char *kFieldStartEpochMs = "startEpochMs";
constexpr const char *kFieldEndEpochMs = "endEpochMs";
constexpr const char *kFieldFound = "found";
constexpr const char *kFieldCurrent = "current";
constexpr const char *kFieldName = "name";
constexpr const char *kFieldLat = "lat";
constexpr const char *kFieldLon = "lon";
constexpr const char *kFieldTz = "tz";
constexpr const char *kFieldHasState = "hasState";
constexpr const char *kFieldState = "state";
constexpr const char *kFieldCountry = "country";
constexpr const char *kFieldContext = "context";
constexpr const char *kFieldKind = "kind";
constexpr const char *kFieldBoundaryKind = "boundaryKind";
constexpr const char *kFieldWindowId = "windowId";
constexpr const char *kFieldHours = "hours";
constexpr const char *kFieldMinutes = "minutes";
constexpr const char *kFieldLessThanMinute = "lessThanMinute";
constexpr const char *kFieldJustNow = "justNow";
constexpr const char *kFieldTime = "time";
constexpr const char *kFieldAzimuth = "azimuth";
constexpr const char *kFieldEpochMs = "epochMs";
constexpr const char *kFieldHasTime = "hasTime";

constexpr const char *kGpsPermissionDenied = "permission_denied";
constexpr const char *kGpsTimeout = "timeout";
constexpr const char *kGpsUnavailable = "unavailable";
constexpr const char *kGpsInvalidTimezone = "invalid_timezone";
constexpr const char *kGpsCancelled = "cancelled";
constexpr const char *kGpsPersistFailed = "persist_failed";
constexpr const char *kGpsInvalidInput = "invalid_input";
constexpr const char *kGpsActiveRequired = "active_required";

constexpr const char *kWindowMorningBlueColor = "#3fa9d6";
constexpr const char *kWindowMorningGoldenColor = "#f2b544";
constexpr const char *kWindowEveningGoldenColor = "#ef7d3c";
constexpr const char *kWindowEveningBlueColor = "#4b5fb8";
constexpr const char *kIndicatorGoodColor = "#4caf50";
constexpr const char *kIndicatorBadColor = "#ff5a5a";
constexpr const char *kCompassNeedleColor = "#ff5a5a";
constexpr const char *kSunColor = "#ffd43b";
constexpr const char *kDialHaloColor = "rgba(0, 0, 0, 0.55)";
constexpr const char *kDialDaySkyInnerColor = "rgba(255,244,196,0.12)";
constexpr const char *kDialDaySkyOuterColor = "rgba(255,190,55,0.62)";
constexpr const char *kDialNightSkyInnerColor = "rgba(18,30,58,0.58)";
constexpr const char *kDialNightSkyOuterColor = "rgba(4,8,18,0.66)";
constexpr const char *kDialStarColor = "rgba(255,250,225,0.85)";

constexpr const char *kIconEdit = "image://theme/icon-m-edit";
constexpr const char *kIconDelete = "image://theme/icon-m-delete";
constexpr const char *kIconCoverRefresh = "image://theme/icon-cover-refresh";

const char *errorKindToken(solarcompass::ErrorKind kind);
const char *errorDetailToken(solarcompass::ErrorDetail detail);
const char *availabilityReasonToken(solarcompass::AvailabilityReason reason);
const char *resolutionKindToken(solarcompass::TimeResolutionKind kind);
const char *occurrenceToken(solarcompass::LocalOccurrence occurrence);
const char *windowIdToken(solarcompass::WindowId id);
const char *trustIndicatorToken(TrustIndicator indicator);
const char *sensorReasonToken(CompassSensorReason reason);
const char *warningToken(CompassWarning warning);
const char *declinationStateToken(solarcompass::DeclinationState state);
const char *relativeStatusKindToken(solarcompass::FfiRelativeStatusKind kind);
const char *relativeBoundaryKindToken(solarcompass::FfiRelativeBoundaryKind kind);
const char *relativeUnavailableReasonToken(solarcompass::FfiRelativeUnavailableReason reason);

struct AppConstantEntry {
    const char *group;
    const char *key;
    const char *token;
};

std::vector<AppConstantEntry> appConstantsEntries();

} // namespace solarids

#endif // SOLARIDS_H
