#ifndef SOLARSTATE_H
#define SOLARSTATE_H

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

#endif // SOLARSTATE_H
