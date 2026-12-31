#include <cstdlib>
#include <iostream>
#include <string>

#include "../../src/solarstate.h"

static void check(bool cond, const char *msg) {
    if (!cond) {
        std::cerr << "FAIL: " << msg << "\n";
        std::exit(1);
    }
}

int main() {
    RequestGate search;
    uint64_t first = search.begin();
    uint64_t second = search.begin();
    check(!search.isCurrent(first) && search.isCurrent(second), "newer search supersedes older");
    search.fail(first, "internal", "stale error ignored");
    check(search.error.empty() && search.loading, "stale failure discarded");
    search.finish(second);
    check(!search.loading, "current search finishes");

    RequestGate gps;
    uint64_t g = gps.begin();
    gps.cancel();
    check(!gps.loading && !gps.isCurrent(g), "cancel invalidates in-flight GPS");

    if (RequestGate().isCurrent(0)) {
        std::cerr << "FAIL: idle gate considers generation 0 current\n";
        return 1;
    }
    RequestGate finished;
    uint64_t finishedGen = finished.begin();
    finished.finish(finishedGen);
    finished.fail(finishedGen, "internal", "late failure");
    check(finished.error.empty() && !finished.loading, "fail after finish is ignored");

    DayTracker day;
    const std::string tz = "Europe/Berlin";
    uint64_t day1 = day.begin(52.52, 13.405, tz, "2026-06-21", 600);
    day.setLatestMinute(900);
    // Rename changes only the display name, not the day key; result accepted.
    const DayKey samePlace{52.52, 13.405, tz, "2026-06-21"};
    check(day.accept(day1, samePlace), "day key uses coordinates/timezone/date, not name");
    check(day.latestMinute == 900, "latest slider minute retained across async day result");
    check(!day.accept(day1, samePlace), "duplicate day accept is rejected");
    day.fail(day1, "internal", "late failure");
    check(day.gate.error.empty(), "fail after accepted day is ignored");

    uint64_t day2 = day.begin(52.52, 13.405, tz, "2026-06-21", 900);
    uint64_t day3 = day.begin(52.52, 13.405, tz, "2026-06-22", 900);
    check(!day.accept(day2, DayKey{52.52, 13.405, tz, "2026-06-21"}),
          "older day result discarded after date change");
    check(!day.accept(day3, DayKey{52.52, 13.405, tz, "2026-06-21"}),
          "mismatched key rejected for current generation");
    check(day.gate.loading, "mismatched key does not clear loading");
    check(day.accept(day3, DayKey{52.52, 13.405, tz, "2026-06-22"}),
          "current day result accepted");
    check(!day.gate.loading, "day loading cleared on accept");

    uint64_t day4 = day.begin(52.52, 13.405, tz, "2026-06-22", 900);
    day.fail(day4, "skipped_date", "date does not exist");
    check(!day.gate.loading && day.gate.errorKind == "skipped_date",
          "current day failure recorded");

    uint64_t day5 = day.begin(52.52, 13.405, tz, "2026-06-22", 900);
    day.cancel();
    check(!day.accept(day5, DayKey{52.52, 13.405, tz, "2026-06-22"}),
          "cancelled day result discarded");

    std::cout << "state smoke OK\n";
    return 0;
}
