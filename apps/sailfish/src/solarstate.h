#ifndef SOLARSTATE_H
#define SOLARSTATE_H

#include <cstdint>
#include <string>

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

#endif // SOLARSTATE_H
