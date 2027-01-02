#ifndef SOLARSTATE_H
#define SOLARSTATE_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Qt-free async request state shared by controller code and host tests.
struct RequestGate {
    uint64_t generation = 0;
    bool loading = false;
    std::string errorKind;
    std::string error;

    uint64_t begin();
    bool isCurrent(uint64_t gen) const;
    void finish(uint64_t gen);
    void fail(uint64_t gen, const std::string &kind, const std::string &msg);
    void cancel();
};

struct DayKey {
    double lat = 0.0;
    double lon = 0.0;
    std::string tz;
    std::string date;
};

bool operator==(const DayKey &a, const DayKey &b);

struct DayTracker {
    RequestGate gate;
    DayKey pendingKey;
    bool hasPending = false;
    int latestMinute = 0;

    uint64_t begin(double lat, double lon, const std::string &tz, const std::string &date,
                   int minute);
    bool accept(uint64_t gen, const DayKey &key);
    void fail(uint64_t gen, const std::string &kind, const std::string &msg);
    void cancel();
    void setLatestMinute(int minute);
};

struct LiveSession {
    bool live = false;
    bool appActive = false;
    bool timerRunning = false;

    void initialize(bool activeNow);
    bool manualScrub();
    bool resetToLive();
    bool setAppActive(bool active);
    bool shouldRunTimer() const;
    bool shouldIgnoreTick() const;
    void setTimerRunning(bool running);
};


// GPS-first startup state and decisions. Session-only; once a choice is
// successfully persisted startup is resolved and live mode may start.
enum class StartupSelection {
    Gps,
    Search,
    Saved,
    Berlin,
};

struct StartupSession {
    bool required = false;
    bool pageVisible = false;
    bool appActive = false;
    bool gpsAttempted = false;
    bool gpsPending = false;
private:
    uint64_t gpsToken = 0;
public:
    // Host-test completion model; controller traces actual day/timer events.
    bool liveActive = false;
    int dayRequests = 0;
    int timerStarts = 0;
    StartupSelection lastSelection = StartupSelection::Gps;
    bool hasCompletedSelection = false;

    void initialize(bool hasValidStoredActive, bool activeNow);
    bool shouldAutoStartGps() const;
    bool beginAutoGps(uint64_t *token = nullptr);
    bool beginManualGps(uint64_t *token = nullptr);
    bool isCurrentGps(uint64_t token) const;
    bool cancelGps();
    void setPageVisible(bool visible);
    void setAppActive(bool active);
    bool finishGps(uint64_t token);
    bool completeStartup(StartupSelection selection, bool persistedOk);
    bool canEditSavedLocations() const { return !required; }
};

// Delay from now_ms to the next local minute boundary using the location's
// UTC offset in seconds (supports offsets with historical second components).
int64_t live_next_minute_delay_ms(int64_t now_ms, int offset_seconds);

// Whether a timer callback should publish a live refresh (false for early or
// duplicate callbacks, true once the next local minute boundary is reached or
// the offset changed).
bool live_tick_is_due(int64_t last_refresh_ms, int last_offset_seconds, int64_t now_ms,
                      int current_offset_seconds);

bool should_request_day(bool local_date_changed, bool location_changed);

// Cover light-window selection and the UTC instants exposed to QML. Selection
// uses half-open [start, end) for the current window and the earliest later start
// for the next window; unavailable or invalid boundaries are ignored.
struct CoverWindowInput {
    std::string id;
    bool available = false;
    bool hasStart = false;
    bool hasEnd = false;
    int64_t startEpochMs = 0;
    int64_t endEpochMs = 0;
};

struct CoverWindowSelection {
    bool found = false;
    bool current = false;
    std::string id;
};

CoverWindowSelection select_cover_window(int64_t selectedEpochMs,
                                         const std::vector<CoverWindowInput> &windows);

// Relative solar event/window status selection for the always-visible status row.
// Uses resolved UTC instants only; polar day/night takes precedence over solar noon.
enum class RelativeStatusKind {
    Loading,
    Current,
    Upcoming,
    Past,
    Unavailable,
};

enum class RelativeBoundaryKind {
    Sunrise,
    Sunset,
    SolarNoon,
    WindowStart,
    WindowEnd,
};

enum class RelativeUnavailableReason {
    None,
    PolarDay,
    PolarNight,
    CrossesMidnight,
    NoEvents,
    SkippedDate,
    ScheduleError,
};

enum class RelativeReason {
    None,
    AlwaysAbove,
    AlwaysBelow,
    NotCrossed,
    Tangent,
    CrossesMidnight,
    NoDailyExtremum,
};

struct RelativeEventInput {
    bool available = false;
    bool hasTime = false;
    int64_t epochMs = 0;
    RelativeReason reason = RelativeReason::None;
};

struct RelativeWindowInput {
    std::string id;
    bool available = false;
    bool hasStart = false;
    bool hasEnd = false;
    int64_t startEpochMs = 0;
    int64_t endEpochMs = 0;
    RelativeReason reason = RelativeReason::None;
};

struct RelativeStatusSelection {
    RelativeStatusKind kind = RelativeStatusKind::Unavailable;
    RelativeBoundaryKind boundaryKind = RelativeBoundaryKind::Sunrise;
    std::string windowId;
    int64_t boundaryEpochMs = 0;
    int hours = 0;
    int minutes = 0;
    bool lessThanMinute = false;
    bool justNow = false;
    RelativeUnavailableReason reason = RelativeUnavailableReason::NoEvents;
};

RelativeStatusSelection select_relative_status(
    int64_t selectedEpochMs,
    const RelativeEventInput &sunrise,
    const RelativeEventInput &sunset,
    const RelativeEventInput &solarNoon,
    const std::vector<RelativeWindowInput> &windows);

// Order primary schedule rows chronologically by resolved UTC instant; untimed
// rows follow timed rows in canonical order.
struct ScheduleEventOrderInput {
    bool hasTime = false;
    int64_t epochMs = 0;
    int canonicalRank = 0;
};

std::vector<std::size_t> order_schedule_events(
    const std::vector<ScheduleEventOrderInput> &events);

// Sensor trust/filter state for the live magnetic compass. Qt-free so the
// freshness, hysteresis, smoothing, and warning-precedence rules are host-tested.
enum class TrustIndicator {
    Pending,
    Good,
    Bad,
    NotApplicable,
};

enum class CompassWarning {
    None,
    HoldFlat,
    TiltUnavailable,
    DeclinationUnavailable,
    WeakFieldCaution,
};

enum class CompassSensorReason {
    Warmup,
    Ready,
    NoSensor,
    Stale,
    Invalid,
};

struct CompassTrustSnapshot {
    bool active = false;
    TrustIndicator sensor = TrustIndicator::Pending;
    CompassSensorReason sensorReason = CompassSensorReason::Warmup;
    TrustIndicator calibration = TrustIndicator::Pending;
    bool needleVisible = false;
    CompassWarning warning = CompassWarning::None;
    double needleRotationDeg = 0.0;
    bool declinationAvailable = false;
    bool declinationCaution = false;
};

double normalize_azimuth_deg(double deg);
double needle_rotation_from_native(double nativeAzimuthDeg, int pageOrientationDeg);
bool wmm_instant_valid(int64_t epochMs);
bool compass_declination_refresh_due(int64_t lastUtcMs, int64_t nowUtcMs);

class CompassTrust {
public:
    static constexpr int64_t kFreshnessMs = 2000;
    static constexpr double kCalibrationThreshold = 0.60;
    static constexpr double kTiltUpperDeg = 30.0;
    static constexpr double kTiltLowerDeg = 25.0;
    static constexpr double kGravityEps = 0.1;

    CompassTrust();

    void activate(int64_t monoMs);
    void deactivate();
    bool isActive() const { return active; }

    void setDeclination(bool available, bool caution);
    void onCompassSample(int64_t monoMs, double azimuthDeg, double calibrationLevel,
                         int pageOrientationDeg);
    void onCompassUnavailable();
    void onAccelerometerSample(int64_t monoMs, double x, double y, double z);
    void onAccelerometerUnavailable();
    CompassTrustSnapshot snapshot(int64_t monoMs) const;
    int64_t next_expiry_mono_ms(int64_t monoMs) const;

private:
    bool active = false;
    int64_t activationMonoMs = 0;
    bool declinationAvailable = false;
    bool declinationCaution = false;

    bool compassEverValid = false;
    bool compassInvalid = false;
    int64_t lastCompassMonoMs = 0;
    bool calibrationTrusted = false;
    bool hasHeading = false;
    int lastOrientationDeg = 0;
    double headingDeg = 0.0;

    bool accelEverValid = false;
    bool accelInvalid = false;
    int64_t lastAccelMonoMs = 0;
    bool tiltStateKnown = false;
    bool tiltAcceptable = false;
};

#endif // SOLARSTATE_H
