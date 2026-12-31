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
