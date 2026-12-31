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

    // Live-session state transitions and minute-boundary timing.
    check(live_next_minute_delay_ms(0, 0) == 60000, "boundary delay at exact minute");
    check(live_next_minute_delay_ms(20000, 0) == 40000, "boundary delay mid-minute");
    check(live_next_minute_delay_ms(20000, 7200) == 40000, "boundary delay with whole-hour offset");
    check(live_next_minute_delay_ms(20000, 20700) == 40000, "boundary delay with 5:45 offset");
    check(live_next_minute_delay_ms(20000, 1234) == 6000,
          "boundary delay with historical second offset");
    check(!live_tick_is_due(0, 0, 59000, 0), "early timer callback ignored");
    check(live_tick_is_due(0, 0, 60000, 0), "minute boundary callback due");
    check(!live_tick_is_due(60000, 0, 60000, 0), "duplicate callback ignored");
    check(live_tick_is_due(60000, 0, 59000, 0), "backward clock jump resynchronizes");
    check(live_tick_is_due(0, 0, 1000, 3600), "offset transition triggers refresh");
    check(should_request_day(true, false), "date rollover requests day");
    check(should_request_day(false, true), "location change requests day");
    check(!should_request_day(false, false), "ordinary minute tick does not request day");

    LiveSession live;
    live.initialize(false);
    check(live.live && !live.appActive && !live.timerRunning, "inactive startup defers timer");
    check(live.shouldIgnoreTick(), "inactive tick ignored");
    check(live.setAppActive(true), "activation while live requests refresh");
    check(live.timerRunning && live.shouldRunTimer(), "active live timer runs");
    check(!live.setAppActive(true), "duplicate active transition does not refresh");
    check(live.setAppActive(false) == false && !live.timerRunning, "background stops timer");
    check(live.shouldIgnoreTick(), "queued tick while backgrounded ignored");

    check(live.manualScrub(), "manual scrub exits live mode");
    check(!live.live && !live.timerRunning, "scrubbed mode stops timer");
    check(!live.manualScrub(), "second manual scrub is not a state change");
    check(!live.setAppActive(true), "resume while scrubbed does not refresh");
    check(!live.timerRunning && !live.shouldRunTimer(), "scrubbed timer stays stopped");
    check(live.resetToLive(), "reset re-enters live mode");
    check(live.live && live.timerRunning, "reset while active resumes timer");
    check(!live.resetToLive(), "second reset is not a state change");
    live.setAppActive(false);
    check(live.manualScrub(), "scrub while inactive exits live");
    check(live.resetToLive(), "reset while inactive re-enters live");
    check(live.live && !live.timerRunning && !live.shouldRunTimer(),
          "live reset while backgrounded waits");
    check(live.setAppActive(true), "resume live after background requests refresh");

    // GPS-first startup state and decision helpers.
    StartupSession startup;
    startup.initialize(false, true);
    check(startup.required && !startup.liveActive, "missing stored location requires startup");
    check(startup.dayRequests == 0 && startup.timerStarts == 0,
          "startup flow does not request day or start timer before selection");
    check(!startup.shouldAutoStartGps(), "auto GPS waits for startup page visibility");
    check(startup.canSelectSavedLocations() && !startup.canEditSavedLocations(),
          "startup saved list is selection-only");
    startup.setPageVisible(true);
    check(startup.shouldAutoStartGps(), "visible active startup flow can auto-request GPS");
    uint64_t autoToken = 0;
    check(startup.beginAutoGps(&autoToken), "auto GPS starts once visibility/attempt gate passes");
    check(startup.gpsAttempted && startup.gpsPending && autoToken != 0,
          "auto attempt is marked before provider call");
    check(!startup.shouldAutoStartGps() && !startup.beginAutoGps(),
          "duplicate auto GPS does not start");
    check(startup.isCurrentGps(autoToken), "current GPS token accepted");
    check(startup.finishGps(autoToken, true) && !startup.gpsPending,
          "current GPS completion accepted");
    check(!startup.finishGps(autoToken, true), "duplicate GPS completion ignored");

    // Background cancels pending GPS and resume does not auto-request.
    uint64_t bgToken = 0;
    startup.beginManualGps(&bgToken);
    startup.setAppActive(false);
    check(!startup.gpsPending && !startup.isCurrentGps(bgToken),
          "background cancels pending startup GPS");
    startup.setAppActive(true);
    check(!startup.shouldAutoStartGps() && !startup.gpsPending,
          "resume does not auto-request startup GPS");

    // Retry works and a new token supersedes the old one.
    uint64_t retryToken = 0;
    check(startup.beginManualGps(&retryToken) && retryToken != bgToken,
          "explicit Retry starts fresh GPS token");
    check(!startup.isCurrentGps(bgToken) && startup.isCurrentGps(retryToken),
          "late GPS result after Retry is rejected");
    uint64_t secondRetry = 0;
    startup.beginManualGps(&secondRetry);
    check(!startup.isCurrentGps(retryToken) && startup.isCurrentGps(secondRetry),
          "competing retry invalidates older GPS result");

    // Page exit invalidates pending GPS.
    startup.setPageVisible(false);
    check(!startup.gpsPending && !startup.isCurrentGps(secondRetry),
          "page exit cancels pending startup GPS");
    startup.setPageVisible(true);
    uint64_t pageRetry = 0;
    startup.beginManualGps(&pageRetry);
    startup.setPageVisible(false);
    check(!startup.isCurrentGps(pageRetry), "late fix after page exit ignored");
    startup.setPageVisible(true);

    // Failed persistence leaves startup unresolved and requests nothing.
    check(!startup.completeStartup(StartupSelection::Berlin, false),
          "failed write does not complete startup");
    check(startup.required && !startup.liveActive && startup.dayRequests == 0
              && startup.timerStarts == 0,
          "failed write keeps flow open with no day/timer");
    check(startup.completeStartup(StartupSelection::Berlin, true),
          "explicit Berlin completes startup");
    check(!startup.required && startup.liveActive
              && startup.dayRequests == 1 && startup.timerStarts == 1
              && startup.hasCompletedSelection && startup.lastSelection == StartupSelection::Berlin,
          "successful startup enters live once with one day request/timer");
    check(!startup.completeStartup(StartupSelection::Gps, true),
          "startup completion cannot run twice");

    // All selection paths share the completion transition.
    const StartupSelection selections[] = {
        StartupSelection::Gps, StartupSelection::Search, StartupSelection::Saved,
        StartupSelection::Berlin};
    for (StartupSelection selection : selections) {
        StartupSession choice;
        choice.initialize(false, false);
        choice.setPageVisible(true);
        uint64_t choiceToken = 0;
        choice.beginManualGps(&choiceToken);
        check(choice.completeStartup(selection, true),
              "startup selection choice completes");
        check(choice.liveActive && choice.dayRequests == 1 && choice.timerStarts == 0,
              "inactive startup completion enters live without starting timer");
        choice.setAppActive(true);
        check(choice.liveActive && !choice.gpsPending && choice.hasCompletedSelection,
              "completed startup stays resolved after resume");
    }

    // Valid stored location keeps existing live startup behavior.
    StartupSession stored;
    stored.initialize(true, true);
    check(!stored.required && stored.liveActive && stored.dayRequests == 1
              && stored.timerStarts == 1,
          "valid stored active location starts live directly");
    check(stored.canEditSavedLocations(), "stored location allows saved-list edits");

    std::cout << "state smoke OK\n";
    return 0;
}
