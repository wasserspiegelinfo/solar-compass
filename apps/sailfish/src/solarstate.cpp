#include "solarstate.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>

uint64_t RequestGate::begin() {
    ++generation;
    loading = true;
    errorKind.clear();
    error.clear();
    return generation;
}

bool RequestGate::isCurrent(uint64_t gen) const {
    return gen != 0 && gen == generation;
}

void RequestGate::finish(uint64_t gen) {
    if (isCurrent(gen)) {
        loading = false;
    }
}

void RequestGate::fail(uint64_t gen, const std::string &kind, const std::string &msg) {
    if (!loading || !isCurrent(gen)) {
        return;
    }
    loading = false;
    errorKind = kind;
    error = msg;
}

void RequestGate::cancel() {
    ++generation;
    loading = false;
    errorKind.clear();
    error.clear();
}

bool operator==(const DayKey &a, const DayKey &b) {
    return a.lat == b.lat && a.lon == b.lon && a.tz == b.tz && a.date == b.date;
}

uint64_t DayTracker::begin(double lat, double lon, const std::string &tz,
                           const std::string &date, int minute) {
    pendingKey = DayKey{lat, lon, tz, date};
    hasPending = true;
    latestMinute = minute;
    return gate.begin();
}

bool DayTracker::accept(uint64_t gen, const DayKey &key) {
    if (!gate.isCurrent(gen) || !hasPending || !(key == pendingKey)) {
        return false;
    }
    gate.loading = false;
    hasPending = false;
    return true;
}

void DayTracker::fail(uint64_t gen, const std::string &kind, const std::string &msg) {
    if (!gate.isCurrent(gen) || !hasPending) {
        return;
    }
    hasPending = false;
    gate.fail(gen, kind, msg);
}

void DayTracker::cancel() {
    hasPending = false;
    gate.cancel();
}

void DayTracker::setLatestMinute(int minute) {
    latestMinute = minute;
}

void LiveSession::initialize(bool activeNow) {
    live = true;
    appActive = activeNow;
    timerRunning = live && appActive;
}

bool LiveSession::manualScrub() {
    const bool changed = live;
    live = false;
    timerRunning = false;
    return changed;
}

bool LiveSession::resetToLive() {
    const bool changed = !live;
    live = true;
    timerRunning = appActive;
    return changed;
}

bool LiveSession::setAppActive(bool active) {
    const bool wasActive = appActive;
    appActive = active;
    if (!active) {
        timerRunning = false;
        return false;
    }
    timerRunning = live;
    return live && !wasActive;
}

bool LiveSession::shouldRunTimer() const {
    return live && appActive;
}

bool LiveSession::shouldIgnoreTick() const {
    return !live || !appActive;
}

void LiveSession::setTimerRunning(bool running) {
    timerRunning = running;
}

namespace {
int64_t floor_mod(int64_t value, int64_t modulus) {
    int64_t r = value % modulus;
    return r < 0 ? r + modulus : r;
}
} // namespace

int64_t live_next_minute_delay_ms(int64_t now_ms, int offset_seconds) {
    const int64_t local_ms = now_ms + static_cast<int64_t>(offset_seconds) * 1000;
    const int64_t remainder = floor_mod(local_ms, 60000);
    const int64_t delay = 60000 - remainder;
    return delay <= 0 ? 1 : delay;
}

bool live_tick_is_due(int64_t last_refresh_ms, int last_offset_seconds, int64_t now_ms,
                      int current_offset_seconds) {
    if (now_ms == last_refresh_ms) {
        return false;
    }
    if (now_ms < last_refresh_ms) {
        // Wall clock jumped backward (NTP/manual adjustment): resynchronize now.
        return true;
    }
    if (current_offset_seconds != last_offset_seconds) {
        return true;
    }
    return now_ms - last_refresh_ms
        >= live_next_minute_delay_ms(last_refresh_ms, last_offset_seconds);
}

bool should_request_day(bool local_date_changed, bool location_changed) {
    return local_date_changed || location_changed;
}

CoverWindowSelection select_cover_window(int64_t selectedEpochMs,
                                         const std::vector<CoverWindowInput> &windows) {
    CoverWindowSelection next;
    int64_t nextStart = 0;
    for (const auto &window : windows) {
        if (!window.available || !window.hasStart || !window.hasEnd
            || window.endEpochMs <= window.startEpochMs) {
            continue;
        }
        if (selectedEpochMs >= window.startEpochMs && selectedEpochMs < window.endEpochMs) {
            return CoverWindowSelection{true, true, window.id};
        }
        if (window.startEpochMs > selectedEpochMs
            && (!next.found || window.startEpochMs < nextStart)) {
            next = CoverWindowSelection{true, false, window.id};
            nextStart = window.startEpochMs;
        }
    }
    return next;
}

namespace {
struct RelativeBoundary {
    RelativeBoundaryKind kind;
    std::string windowId;
    int64_t epochMs;
    int rank;
};

bool valid_relative_window(const RelativeWindowInput &window) {
    return window.available && window.hasStart && window.hasEnd
        && window.endEpochMs > window.startEpochMs;
}

int relative_boundary_rank(RelativeBoundaryKind kind) {
    switch (kind) {
    case RelativeBoundaryKind::WindowStart:
        return 0;
    case RelativeBoundaryKind::WindowEnd:
        return 1;
    case RelativeBoundaryKind::Sunrise:
        return 2;
    case RelativeBoundaryKind::Sunset:
        return 3;
    case RelativeBoundaryKind::SolarNoon:
        return 4;
    default:
        return 5;
    }
}

RelativeStatusSelection unavailable_relative_status(RelativeUnavailableReason reason) {
    RelativeStatusSelection out;
    out.kind = RelativeStatusKind::Unavailable;
    out.reason = reason;
    return out;
}

void set_relative_duration(int64_t deltaMs, RelativeStatusSelection *out) {
    if (deltaMs < 0) {
        deltaMs = 0;
    }
    if (out->kind == RelativeStatusKind::Past && deltaMs == 0) {
        out->justNow = true;
        return;
    }
    const int64_t wholeMinutes = deltaMs / 60000;
    const int64_t remainder = deltaMs % 60000;
    const int64_t roundedMinutes = wholeMinutes + (remainder >= 30000 ? 1 : 0);
    if (roundedMinutes <= 0) {
        out->lessThanMinute = true;
        return;
    }
    out->hours = static_cast<int>(roundedMinutes / 60);
    out->minutes = static_cast<int>(roundedMinutes % 60);
}
} // namespace

RelativeStatusSelection select_relative_status(
    int64_t selectedEpochMs,
    const RelativeEventInput &sunrise,
    const RelativeEventInput &sunset,
    const RelativeEventInput &solarNoon,
    const std::vector<RelativeWindowInput> &windows) {
    bool hasUsableWindow = false;
    for (const auto &window : windows) {
        if (valid_relative_window(window)) {
            hasUsableWindow = true;
            break;
        }
    }
    if (!hasUsableWindow && !sunrise.available && !sunset.available) {
        if (sunrise.reason == RelativeReason::AlwaysAbove
            && sunset.reason == RelativeReason::AlwaysAbove) {
            return unavailable_relative_status(RelativeUnavailableReason::PolarDay);
        }
        if (sunrise.reason == RelativeReason::AlwaysBelow
            && sunset.reason == RelativeReason::AlwaysBelow) {
            return unavailable_relative_status(RelativeUnavailableReason::PolarNight);
        }
    }

    for (const auto &window : windows) {
        if (valid_relative_window(window) && selectedEpochMs >= window.startEpochMs
            && selectedEpochMs < window.endEpochMs) {
            RelativeStatusSelection out;
            out.kind = RelativeStatusKind::Current;
            out.boundaryKind = RelativeBoundaryKind::WindowEnd;
            out.windowId = window.id;
            out.boundaryEpochMs = window.endEpochMs;
            out.reason = RelativeUnavailableReason::None;
            set_relative_duration(window.endEpochMs - selectedEpochMs, &out);
            return out;
        }
    }

    std::vector<RelativeBoundary> boundaries;
    auto addEvent = [&](const RelativeEventInput &event, RelativeBoundaryKind kind) {
        if (event.available && event.hasTime) {
            boundaries.push_back(
                RelativeBoundary{kind, std::string(), event.epochMs, relative_boundary_rank(kind)});
        }
    };
    addEvent(sunrise, RelativeBoundaryKind::Sunrise);
    addEvent(sunset, RelativeBoundaryKind::Sunset);
    addEvent(solarNoon, RelativeBoundaryKind::SolarNoon);
    for (const auto &window : windows) {
        if (!valid_relative_window(window)) {
            continue;
        }
        boundaries.push_back(RelativeBoundary{RelativeBoundaryKind::WindowStart, window.id,
                                              window.startEpochMs,
                                              relative_boundary_rank(RelativeBoundaryKind::WindowStart)});
        boundaries.push_back(RelativeBoundary{RelativeBoundaryKind::WindowEnd, window.id,
                                              window.endEpochMs,
                                              relative_boundary_rank(RelativeBoundaryKind::WindowEnd)});
    }

    if (boundaries.empty()) {
        bool crossesMidnight = false;
        for (const auto &window : windows) {
            if (window.reason == RelativeReason::CrossesMidnight) {
                crossesMidnight = true;
                break;
            }
        }
        return unavailable_relative_status(crossesMidnight
            ? RelativeUnavailableReason::CrossesMidnight
            : RelativeUnavailableReason::NoEvents);
    }

    const RelativeBoundary *exact = nullptr;
    const RelativeBoundary *upcoming = nullptr;
    const RelativeBoundary *past = nullptr;
    for (const auto &boundary : boundaries) {
        if (boundary.epochMs == selectedEpochMs) {
            if (!exact || boundary.rank < exact->rank) {
                exact = &boundary;
            }
        } else if (boundary.epochMs > selectedEpochMs) {
            if (!upcoming || boundary.epochMs < upcoming->epochMs
                || (boundary.epochMs == upcoming->epochMs && boundary.rank < upcoming->rank)) {
                upcoming = &boundary;
            }
        } else {
            if (!past || boundary.epochMs > past->epochMs
                || (boundary.epochMs == past->epochMs && boundary.rank < past->rank)) {
                past = &boundary;
            }
        }
    }
    if (exact) {
        RelativeStatusSelection out;
        out.kind = RelativeStatusKind::Past;
        out.boundaryKind = exact->kind;
        out.windowId = exact->windowId;
        out.boundaryEpochMs = exact->epochMs;
        out.reason = RelativeUnavailableReason::None;
        set_relative_duration(0, &out);
        return out;
    }

    const RelativeBoundary *chosen = upcoming ? upcoming : past;
    RelativeStatusSelection out;
    out.kind = upcoming ? RelativeStatusKind::Upcoming : RelativeStatusKind::Past;
    out.boundaryKind = chosen->kind;
    out.windowId = chosen->windowId;
    out.boundaryEpochMs = chosen->epochMs;
    out.reason = RelativeUnavailableReason::None;

    const int64_t deltaMs = chosen->epochMs >= selectedEpochMs
        ? chosen->epochMs - selectedEpochMs
        : selectedEpochMs - chosen->epochMs;
    set_relative_duration(deltaMs, &out);
    return out;
}

std::vector<std::size_t> order_schedule_events(
    const std::vector<ScheduleEventOrderInput> &events) {
    std::vector<std::size_t> order(events.size());
    std::iota(order.begin(), order.end(), static_cast<std::size_t>(0));
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        const ScheduleEventOrderInput &ea = events[a];
        const ScheduleEventOrderInput &eb = events[b];
        if (ea.hasTime != eb.hasTime) {
            return ea.hasTime;
        }
        if (ea.hasTime && ea.epochMs != eb.epochMs) {
            return ea.epochMs < eb.epochMs;
        }
        return ea.canonicalRank < eb.canonicalRank;
    });
    return order;
}

void StartupSession::initialize(bool hasValidStoredActive, bool activeNow) {
    required = !hasValidStoredActive;
    pageVisible = false;
    appActive = activeNow;
    gpsAttempted = false;
    gpsPending = false;
    liveActive = hasValidStoredActive;
    dayRequests = hasValidStoredActive ? 1 : 0;
    timerStarts = (hasValidStoredActive && activeNow) ? 1 : 0;
    lastSelection = StartupSelection::Gps;
    hasCompletedSelection = false;
}

bool StartupSession::shouldAutoStartGps() const {
    return required && pageVisible && appActive && !gpsAttempted && !gpsPending;
}

bool StartupSession::beginAutoGps(uint64_t *token) {
    if (!shouldAutoStartGps()) {
        return false;
    }
    gpsAttempted = true;
    gpsPending = true;
    ++gpsToken;
    if (token) {
        *token = gpsToken;
    }
    return true;
}

bool StartupSession::beginManualGps(uint64_t *token) {
    if (!required || !pageVisible || !appActive) {
        return false;
    }
    gpsAttempted = true;
    gpsPending = true;
    ++gpsToken;
    if (token) {
        *token = gpsToken;
    }
    return true;
}

bool StartupSession::isCurrentGps(uint64_t token) const {
    return gpsPending && token != 0 && token == gpsToken;
}

bool StartupSession::cancelGps() {
    const bool wasPending = gpsPending;
    gpsPending = false;
    ++gpsToken;
    return wasPending;
}

void StartupSession::setPageVisible(bool visible) {
    pageVisible = visible;
    if (!visible && gpsPending) {
        cancelGps();
    }
}

void StartupSession::setAppActive(bool active) {
    const bool wasActive = appActive;
    appActive = active;
    if (!active && gpsPending) {
        cancelGps();
    }
    if (active && !wasActive && liveActive) {
        ++timerStarts;
    }
}

bool StartupSession::finishGps(uint64_t token) {
    if (!isCurrentGps(token)) {
        return false;
    }
    gpsPending = false;
    return true;
}

bool StartupSession::completeStartup(StartupSelection selection, bool persistedOk) {
    if (!required || !persistedOk) {
        return false;
    }
    cancelGps();
    required = false;
    liveActive = true;
    lastSelection = selection;
    hasCompletedSelection = true;
    ++dayRequests;
    if (appActive) {
        ++timerStarts;
    }
    return true;
}

namespace {
const int64_t kWmmStartMs = 1735689600000LL; // 2025-01-01T00:00:00Z
const int64_t kWmmEndMs = 1893456000000LL;   // 2030-01-01T00:00:00Z
const double kPi = 3.14159265358979323846;

double shortest_angle_delta(double fromDeg, double toDeg) {
    double delta = normalize_azimuth_deg(toDeg - fromDeg);
    if (delta > 180.0) {
        delta -= 360.0;
    }
    return delta;
}
} // namespace

double normalize_azimuth_deg(double deg) {
    if (!std::isfinite(deg)) {
        return 0.0;
    }
    double r = std::fmod(deg, 360.0);
    if (r < 0.0) {
        r += 360.0;
    }
    if (r >= 360.0) {
        r = 0.0;
    }
    return r;
}

double needle_rotation_from_native(double nativeAzimuthDeg, int pageOrientationDeg) {
    // SensorFW forwards native device-top azimuth; the page orientation is added
    // explicitly because the backend does not rotate sensor axes. Verify the sign
    // on device in portrait and both landscape directions.
    return normalize_azimuth_deg(-nativeAzimuthDeg + static_cast<double>(pageOrientationDeg));
}

bool wmm_instant_valid(int64_t epochMs) {
    return epochMs >= kWmmStartMs && epochMs < kWmmEndMs;
}

bool compass_declination_refresh_due(int64_t lastUtcMs, int64_t nowUtcMs) {
    if (lastUtcMs == 0) {
        return true;
    }
    if (nowUtcMs < lastUtcMs) {
        return true;
    }
    if (wmm_instant_valid(lastUtcMs) != wmm_instant_valid(nowUtcMs)) {
        return true;
    }
    return nowUtcMs / 86400000LL != lastUtcMs / 86400000LL;
}

CompassTrust::CompassTrust() = default;

void CompassTrust::activate(int64_t monoMs) {
    active = true;
    activationMonoMs = monoMs;
    compassEverValid = false;
    compassInvalid = false;
    lastCompassMonoMs = 0;
    calibrationTrusted = false;
    hasHeading = false;
    lastOrientationDeg = 0;
    headingDeg = 0.0;
    accelEverValid = false;
    accelInvalid = false;
    lastAccelMonoMs = 0;
    tiltStateKnown = false;
    tiltAcceptable = false;
}

void CompassTrust::deactivate() {
    active = false;
    compassEverValid = false;
    compassInvalid = false;
    lastCompassMonoMs = 0;
    calibrationTrusted = false;
    hasHeading = false;
    lastOrientationDeg = 0;
    accelEverValid = false;
    accelInvalid = false;
    lastAccelMonoMs = 0;
    tiltStateKnown = false;
    tiltAcceptable = false;
}

void CompassTrust::setDeclination(bool available, bool caution) {
    declinationAvailable = available;
    declinationCaution = caution;
}

void CompassTrust::onCompassSample(int64_t monoMs, double azimuthDeg,
                                   double calibrationLevel, int pageOrientationDeg) {
    if (!active) {
        return;
    }
    if (!std::isfinite(azimuthDeg) || !std::isfinite(calibrationLevel)) {
        onCompassUnavailable();
        return;
    }
    const bool wasStale =
        !compassEverValid || monoMs - lastCompassMonoMs >= kFreshnessMs;
    compassEverValid = true;
    compassInvalid = false;
    lastCompassMonoMs = monoMs;
    calibrationTrusted = calibrationLevel >= 0.0 && calibrationLevel <= 1.0
        && calibrationLevel >= kCalibrationThreshold;

    const double target = needle_rotation_from_native(azimuthDeg, pageOrientationDeg);
    if (!calibrationTrusted) {
        hasHeading = false;
    } else if (!hasHeading || wasStale || pageOrientationDeg != lastOrientationDeg) {
        headingDeg = target;
        hasHeading = true;
    } else {
        const double delta = shortest_angle_delta(headingDeg, target);
        headingDeg = normalize_azimuth_deg(headingDeg + delta * 0.25);
    }
    lastOrientationDeg = pageOrientationDeg;
}

void CompassTrust::onCompassUnavailable() {
    compassInvalid = true;
    compassEverValid = false;
    calibrationTrusted = false;
    hasHeading = false;
}

void CompassTrust::onAccelerometerSample(int64_t monoMs, double x, double y, double z) {
    if (!active) {
        return;
    }
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) {
        onAccelerometerUnavailable();
        return;
    }
    const double norm = std::sqrt(x * x + y * y + z * z);
    if (!std::isfinite(norm) || norm <= kGravityEps) {
        onAccelerometerUnavailable();
        return;
    }
    double ratio = z / norm;
    if (ratio > 1.0) {
        ratio = 1.0;
    } else if (ratio < -1.0) {
        ratio = -1.0;
    }
    const double tiltDeg = std::acos(ratio) * 180.0 / kPi;
    const bool accelStale =
        !accelEverValid || accelInvalid || monoMs - lastAccelMonoMs >= kFreshnessMs;
    if (accelStale) {
        tiltStateKnown = false;
    }
    if (!tiltStateKnown) {
        tiltAcceptable = tiltDeg < kTiltLowerDeg;
    } else if (tiltAcceptable) {
        tiltAcceptable = tiltDeg <= kTiltUpperDeg;
    } else {
        tiltAcceptable = tiltDeg < kTiltLowerDeg;
    }
    tiltStateKnown = true;
    accelEverValid = true;
    accelInvalid = false;
    lastAccelMonoMs = monoMs;
}

void CompassTrust::onAccelerometerUnavailable() {
    accelInvalid = true;
    accelEverValid = false;
    tiltStateKnown = false;
    tiltAcceptable = false;
}

CompassTrustSnapshot CompassTrust::snapshot(int64_t monoMs) const {
    CompassTrustSnapshot out;
    out.active = active;
    out.declinationAvailable = declinationAvailable;
    out.declinationCaution = declinationCaution;
    out.needleRotationDeg = hasHeading ? headingDeg : 0.0;
    if (!active) {
        out.sensor = TrustIndicator::Pending;
        out.calibration = TrustIndicator::Pending;
        return out;
    }

    const bool compassFresh = compassEverValid && !compassInvalid
        && monoMs - lastCompassMonoMs < kFreshnessMs;
    const bool compassWarmupTimedOut = !compassEverValid && !compassInvalid
        && monoMs - activationMonoMs >= kFreshnessMs;
    if (compassInvalid) {
        out.sensor = TrustIndicator::Bad;
        out.sensorReason = CompassSensorReason::Invalid;
    } else if (compassWarmupTimedOut) {
        out.sensor = TrustIndicator::Bad;
        out.sensorReason = CompassSensorReason::NoSensor;
    } else if (compassEverValid && !compassFresh) {
        out.sensor = TrustIndicator::Bad;
        out.sensorReason = CompassSensorReason::Stale;
    } else if (!compassEverValid) {
        out.sensor = TrustIndicator::Pending;
        out.sensorReason = CompassSensorReason::Warmup;
    } else {
        out.sensor = TrustIndicator::Good;
        out.sensorReason = CompassSensorReason::Ready;
    }

    if (out.sensor == TrustIndicator::Bad) {
        out.calibration = TrustIndicator::NotApplicable;
    } else if (out.sensor == TrustIndicator::Pending) {
        out.calibration = TrustIndicator::Pending;
    } else {
        out.calibration = calibrationTrusted ? TrustIndicator::Good : TrustIndicator::Bad;
    }

    const bool compassHealthy = out.sensor == TrustIndicator::Good
        && out.calibration == TrustIndicator::Good;
    const bool accelFresh = accelEverValid && !accelInvalid
        && monoMs - lastAccelMonoMs < kFreshnessMs;
    const bool accelWarmupTimedOut = !accelEverValid && !accelInvalid
        && monoMs - activationMonoMs >= kFreshnessMs;
    const bool accelUnavailable = accelInvalid || accelWarmupTimedOut
        || (accelEverValid && !accelFresh);

    if (compassHealthy) {
        if (!declinationAvailable) {
            out.warning = CompassWarning::DeclinationUnavailable;
        } else if (declinationCaution) {
            out.warning = CompassWarning::WeakFieldCaution;
        } else if (accelUnavailable) {
            out.warning = CompassWarning::TiltUnavailable;
        } else if (accelFresh && !tiltAcceptable) {
            out.warning = CompassWarning::HoldFlat;
        }
    }

    out.needleVisible = compassHealthy && declinationAvailable && !declinationCaution
        && accelFresh && !accelInvalid && tiltAcceptable;
    return out;
}

int64_t CompassTrust::next_expiry_mono_ms(int64_t monoMs) const {
    if (!active) {
        return 0;
    }
    int64_t next = std::numeric_limits<int64_t>::max();
    auto consider = [&](int64_t deadline) {
        if (deadline > monoMs) {
            next = std::min(next, deadline);
        }
    };
    if (!compassInvalid) {
        consider((compassEverValid ? lastCompassMonoMs : activationMonoMs) + kFreshnessMs);
    }
    if (!accelInvalid) {
        consider((accelEverValid ? lastAccelMonoMs : activationMonoMs) + kFreshnessMs);
    }
    return next == std::numeric_limits<int64_t>::max() ? 0 : next;
}
