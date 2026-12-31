#include "solarstate.h"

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
