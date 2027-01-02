#include <array>
#include <cmath>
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
    check(!startup.canEditSavedLocations(), "startup saved list is selection-only");
    startup.setPageVisible(true);
    check(startup.shouldAutoStartGps(), "visible active startup flow can auto-request GPS");
    uint64_t autoToken = 0;
    check(startup.beginAutoGps(&autoToken), "auto GPS starts once visibility/attempt gate passes");
    check(startup.gpsAttempted && startup.gpsPending && autoToken != 0,
          "auto attempt is marked before provider call");
    check(!startup.shouldAutoStartGps() && !startup.beginAutoGps(),
          "duplicate auto GPS does not start");
    check(startup.isCurrentGps(autoToken), "current GPS token accepted");
    check(startup.finishGps(autoToken) && !startup.gpsPending,
          "current GPS completion accepted");
    check(!startup.finishGps(autoToken), "duplicate GPS completion ignored");

    // Manual/auto gating: hidden or inactive startup cannot start GPS.
    StartupSession gating;
    gating.initialize(false, true);
    gating.setPageVisible(true);
    gating.setAppActive(false);
    uint64_t ignoredToken = 0;
    check(!gating.shouldAutoStartGps() && !gating.beginAutoGps(),
          "inactive startup flow does not auto-request GPS");
    check(!gating.beginManualGps(&ignoredToken),
          "inactive startup flow rejects manual GPS start");
    check(!gating.cancelGps(), "cancel idle GPS reports no pending request");
    gating.setPageVisible(false);
    gating.setAppActive(true);
    check(!gating.shouldAutoStartGps() && !gating.beginManualGps(&ignoredToken),
          "hidden startup flow rejects manual GPS start");
    gating.setPageVisible(true);
    check(gating.shouldAutoStartGps(), "visible active startup flow becomes eligible again");

    // Background cancels pending GPS and resume does not auto-request.
    uint64_t bgToken = 0;
    check(startup.beginManualGps(&bgToken) && bgToken != 0 && startup.gpsPending,
          "manual GPS starts before background cancel test");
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
    check(startup.beginManualGps(&secondRetry) && secondRetry != retryToken,
          "competing retry starts another token");
    check(!startup.isCurrentGps(retryToken) && startup.isCurrentGps(secondRetry),
          "competing retry invalidates older GPS result");

    // Page exit invalidates pending GPS.
    startup.setPageVisible(false);
    check(!startup.gpsPending && !startup.isCurrentGps(secondRetry)
              && !startup.finishGps(secondRetry),
          "page exit cancels pending startup GPS");
    startup.setPageVisible(true);
    uint64_t pageRetry = 0;
    check(startup.beginManualGps(&pageRetry) && startup.gpsPending,
          "manual GPS starts before page-exit test");
    startup.setPageVisible(false);
    check(!startup.isCurrentGps(pageRetry) && !startup.finishGps(pageRetry),
          "late fix after page exit ignored");
    startup.setPageVisible(true);

    // Cancel return value and token invalidation.
    StartupSession cancelGate;
    cancelGate.initialize(false, true);
    cancelGate.setPageVisible(true);
    uint64_t cancelToken = 0;
    check(cancelGate.beginAutoGps(&cancelToken) && cancelGate.cancelGps(),
          "cancel reports and invalidates pending GPS");
    check(!cancelGate.cancelGps() && !cancelGate.isCurrentGps(cancelToken)
              && !cancelGate.finishGps(cancelToken),
          "second cancel is idle and old token stays invalid");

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
    check(!startup.beginManualGps(&ignoredToken) && !startup.beginAutoGps(),
          "completed startup rejects further GPS attempts");

    // All selection paths share the completion transition.
    const std::array<StartupSelection, 4> selections = {
        StartupSelection::Gps, StartupSelection::Search, StartupSelection::Saved,
        StartupSelection::Berlin};
    for (StartupSelection selection : selections) {
        StartupSession choice;
        choice.initialize(false, true);
        choice.setPageVisible(true);
        uint64_t choiceToken = 0;
        check(choice.beginManualGps(&choiceToken), "selection test starts pending GPS");
        check(choice.completeStartup(selection, true),
              "startup selection choice completes");
        check(!choice.required && choice.liveActive && choice.dayRequests == 1
                  && choice.timerStarts == 1 && choice.hasCompletedSelection
                  && choice.lastSelection == selection && !choice.gpsPending
                  && !choice.isCurrentGps(choiceToken),
              "selection completion supersedes GPS and records choice exactly once");
        check(!choice.beginManualGps(&ignoredToken) && !choice.beginAutoGps(),
              "resolved startup rejects further GPS attempts");
    }

    // Inactive completion enters live without a timer; active resume starts one.
    StartupSession inactiveChoice;
    inactiveChoice.initialize(false, false);
    inactiveChoice.setPageVisible(true);
    check(inactiveChoice.completeStartup(StartupSelection::Gps, true),
          "inactive startup completes");
    check(inactiveChoice.liveActive && inactiveChoice.dayRequests == 1
              && inactiveChoice.timerStarts == 0,
          "inactive startup completion does not start timer");
    inactiveChoice.setAppActive(true);
    check(inactiveChoice.timerStarts == 1,
          "resuming completed live startup starts timer once");

    // Valid stored location keeps existing live startup behavior.
    StartupSession stored;
    stored.initialize(true, true);
    check(!stored.required && stored.liveActive && stored.dayRequests == 1
              && stored.timerStarts == 1,
          "valid stored active location starts live directly");
    check(stored.canEditSavedLocations(), "stored location allows saved-list edits");
    uint64_t storedToken = 0;
    check(!stored.beginManualGps(&storedToken) && !stored.beginAutoGps(),
          "stored active location does not start startup GPS");
    StartupSession storedInactive;
    storedInactive.initialize(true, false);
    check(!storedInactive.required && storedInactive.liveActive
              && storedInactive.timerStarts == 0,
          "valid stored location while inactive defers timer");
    storedInactive.setAppActive(true);
    check(storedInactive.timerStarts == 1,
          "stored location starts timer on first active transition");

    // Re-initialization resets completion state but keeps GPS tokens monotonic.
    StartupSession reused;
    reused.initialize(false, true);
    reused.setPageVisible(true);
    uint64_t firstToken = 0;
    check(reused.beginAutoGps(&firstToken), "reused session starts first GPS");
    check(reused.completeStartup(StartupSelection::Search, true),
          "reused session completes first startup");
    reused.initialize(false, true);
    check(reused.required && !reused.liveActive && !reused.hasCompletedSelection
              && reused.lastSelection == StartupSelection::Gps && reused.dayRequests == 0
              && reused.timerStarts == 0,
          "re-initialization resets startup state");
    reused.setPageVisible(true);
    uint64_t secondToken = 0;
    check(reused.beginAutoGps(&secondToken) && secondToken > firstToken,
          "re-initialization keeps GPS tokens monotonic");

    // Cover window selection uses half-open UTC intervals and skips invalid data.
    const int64_t springStart = 1774746000000LL; // 2026-03-29 01:00Z, Berlin DST jump
    const int64_t springEnd = 1774749600000LL;   // 2026-03-29 02:00Z
    const int64_t fallStart = 1792888200000LL;   // 2026-10-25 00:30Z, first 02:30 in Berlin
    const int64_t fallEnd = 1792891800000LL;     // 2026-10-25 01:30Z, second 02:30 in Berlin
    const std::vector<CoverWindowInput> coverWindows = {
        {"morning_blue", true, true, true, springStart, springEnd},
        {"morning_golden", false, true, true, fallStart, fallEnd},
        {"evening_golden", true, true, true, fallStart, fallEnd},
        {"broken", true, true, true, springEnd, springEnd},
        {"missing", true, false, false, 0, 0},
    };
    CoverWindowSelection sel = select_cover_window(springStart, coverWindows);
    check(sel.found && sel.current && sel.id == "morning_blue",
          "cover window start boundary is current");
    sel = select_cover_window(springEnd - 1, coverWindows);
    check(sel.found && sel.current && sel.id == "morning_blue",
          "cover window just before end is current");
    sel = select_cover_window(springStart - 1, coverWindows);
    check(sel.found && !sel.current && sel.id == "morning_blue",
          "cover window before start selects next window");
    sel = select_cover_window(springEnd, coverWindows);
    check(sel.found && !sel.current && sel.id == "evening_golden",
          "cover window end boundary is excluded and selects next");
    sel = select_cover_window(fallStart, coverWindows);
    check(sel.found && sel.current && sel.id == "evening_golden",
          "cover window fall-back first occurrence is current");
    sel = select_cover_window(fallEnd - 1, coverWindows);
    check(sel.found && sel.current && sel.id == "evening_golden",
          "cover window fall-back second occurrence before end is current");
    sel = select_cover_window(fallEnd, coverWindows);
    check(!sel.found, "cover window after final end has no window");
    sel = select_cover_window(0, {});
    check(!sel.found, "empty cover window list has no window");
    sel = select_cover_window(springStart,
                              {{"invalid", true, true, true, springEnd, springStart}});
    check(!sel.found, "cover window invalid boundary is skipped");
    sel = select_cover_window(springEnd - 1,
                              {{"broken", true, true, true, springEnd, springEnd}});
    check(!sel.found, "cover window zero-length boundary is skipped");
    sel = select_cover_window(springStart - 1,
                              {{"evening_golden", true, true, true, fallStart, fallEnd},
                               {"morning_blue", true, true, true, springStart, springEnd}});
    check(sel.found && !sel.current && sel.id == "morning_blue",
          "unsorted windows select earliest later start");
    sel = select_cover_window(springStart,
                              {{"future", true, true, true, springEnd, fallStart},
                               {"current", true, true, true, springStart, springEnd}});
    check(sel.found && sel.current && sel.id == "current",
          "current window found after an earlier-listed future window");
    sel = select_cover_window(springStart,
                              {{"previous", true, true, true, springStart - 1000, springEnd},
                               {"adjacent", true, true, true, springEnd, fallStart}});
    check(sel.found && sel.current && sel.id == "previous",
          "adjacent boundary before end selects previous current window");
    sel = select_cover_window(springEnd,
                              {{"previous", true, true, true, springStart, springEnd},
                               {"adjacent", true, true, true, springEnd, fallStart}});
    check(sel.found && sel.current && sel.id == "adjacent",
          "adjacent boundary selects next window as current");
    sel = select_cover_window(-5000000,
                              {{"past", true, true, true, -7200000, -3600000}});
    check(sel.found && sel.current && sel.id == "past",
          "negative pre-1970 epoch window is selectable");

    // Relative solar status selection uses UTC instants, polar precedence, and
    // nearest-minute durations with typed window/event identities.
    const int64_t minute = 60000;
    auto eventAt = [&](int64_t minuteValue) {
        return RelativeEventInput{true, true, minuteValue * minute, RelativeReason::None};
    };
    auto unavailableEvent = [](RelativeReason reason) {
        RelativeEventInput event;
        event.reason = reason;
        return event;
    };
    auto windowAt = [&](const char *id, int64_t startMinute, int64_t endMinute) {
        RelativeWindowInput window;
        window.id = id;
        window.available = true;
        window.hasStart = true;
        window.hasEnd = true;
        window.startEpochMs = startMinute * minute;
        window.endEpochMs = endMinute * minute;
        return window;
    };
    const RelativeEventInput missingEvent;
    const std::vector<RelativeWindowInput> blueWindow = {
        windowAt("morning_blue", 10, 20)};

    RelativeStatusSelection relative = select_relative_status(
        15 * minute, missingEvent, missingEvent, missingEvent, blueWindow);
    check(relative.kind == RelativeStatusKind::Current
              && relative.windowId == "morning_blue" && relative.hours == 0
              && relative.minutes == 5 && !relative.lessThanMinute && !relative.justNow,
          "relative status inside window reports remaining time until end");
    relative = select_relative_status(10 * minute, missingEvent, missingEvent, missingEvent,
                                      blueWindow);
    check(relative.kind == RelativeStatusKind::Current
              && relative.windowId == "morning_blue" && relative.minutes == 10,
          "relative status at window start reports full remaining window duration");
    relative = select_relative_status(20 * minute - 10000, missingEvent, missingEvent,
                                      missingEvent, blueWindow);
    check(relative.kind == RelativeStatusKind::Current && relative.lessThanMinute
              && relative.minutes == 0,
          "relative status just before window end uses less-than-a-minute flag");
    relative = select_relative_status(20 * minute, missingEvent, missingEvent, missingEvent,
                                      blueWindow);
    check(relative.kind == RelativeStatusKind::Past
              && relative.boundaryKind == RelativeBoundaryKind::WindowEnd
              && relative.windowId == "morning_blue" && relative.justNow
              && relative.hours == 0 && relative.minutes == 0,
          "relative status at window end is just-ended, not current");
    relative = select_relative_status(
        20 * minute, missingEvent, missingEvent, missingEvent,
        {windowAt("morning_blue", 10, 20), windowAt("morning_golden", 20, 30)});
    check(relative.kind == RelativeStatusKind::Current
              && relative.windowId == "morning_golden" && relative.minutes == 10,
          "adjacent window start selects next window with remaining time");
    relative = select_relative_status(0, missingEvent, missingEvent, missingEvent, blueWindow);
    check(relative.kind == RelativeStatusKind::Upcoming
              && relative.boundaryKind == RelativeBoundaryKind::WindowStart
              && relative.windowId == "morning_blue" && relative.hours == 0
              && relative.minutes == 10 && !relative.lessThanMinute && !relative.justNow,
          "relative status before window selects upcoming window start");

    relative = select_relative_status(0, eventAt(5), eventAt(25), eventAt(15), {});
    check(relative.kind == RelativeStatusKind::Upcoming
              && relative.boundaryKind == RelativeBoundaryKind::Sunrise
              && relative.minutes == 5,
          "relative status before sunrise selects sunrise");
    relative = select_relative_status(6 * minute, eventAt(5), eventAt(25), eventAt(15), {});
    check(relative.kind == RelativeStatusKind::Upcoming
              && relative.boundaryKind == RelativeBoundaryKind::SolarNoon
              && relative.minutes == 9,
          "relative status includes solar noon as next event");
    relative = select_relative_status(20 * minute, eventAt(5), eventAt(25), eventAt(15), {});
    check(relative.kind == RelativeStatusKind::Upcoming
              && relative.boundaryKind == RelativeBoundaryKind::Sunset
              && relative.minutes == 5,
          "relative status before sunset selects sunset");
    relative = select_relative_status(25 * minute, eventAt(5), eventAt(25), eventAt(15), {});
    check(relative.kind == RelativeStatusKind::Past
              && relative.boundaryKind == RelativeBoundaryKind::Sunset && relative.justNow,
          "relative status at final event instant is just-happened");
    relative = select_relative_status(15 * minute, eventAt(5), eventAt(25), eventAt(15), {});
    check(relative.kind == RelativeStatusKind::Past
              && relative.boundaryKind == RelativeBoundaryKind::SolarNoon
              && relative.justNow,
          "relative status at exact noon is just-happened even with sunset pending");
    relative = select_relative_status(5 * minute, eventAt(5), eventAt(25), eventAt(15), {});
    check(relative.kind == RelativeStatusKind::Past
              && relative.boundaryKind == RelativeBoundaryKind::Sunrise
              && relative.justNow,
          "relative status at exact sunrise is just-happened even with noon pending");

    relative = select_relative_status(25 * minute, missingEvent, missingEvent, missingEvent,
                                      blueWindow);
    check(relative.kind == RelativeStatusKind::Past
              && relative.boundaryKind == RelativeBoundaryKind::WindowEnd
              && relative.windowId == "morning_blue" && relative.hours == 0
              && relative.minutes == 5 && !relative.justNow,
          "relative status after final window end reports elapsed minutes");

    relative = select_relative_status(0, missingEvent, missingEvent, eventAt(45), {});
    check(relative.minutes == 45 && relative.hours == 0, "duration uses minutes under one hour");
    relative = select_relative_status(0, missingEvent, missingEvent, eventAt(135), {});
    check(relative.hours == 2 && relative.minutes == 15,
          "duration splits hours and minutes");
    relative = select_relative_status(0, missingEvent, missingEvent, eventAt(60), {});
    check(relative.hours == 1 && relative.minutes == 0,
          "duration omits zero minutes");
    relative = select_relative_status(10 * minute - 10000, missingEvent, missingEvent,
                                      eventAt(10), {});
    check(relative.kind == RelativeStatusKind::Upcoming && relative.lessThanMinute
              && relative.hours == 0 && relative.minutes == 0,
          "sub-minute difference uses less-than-a-minute flag");
    relative = select_relative_status(10 * minute - 30000, missingEvent, missingEvent,
                                      eventAt(10), {});
    check(!relative.lessThanMinute && relative.minutes == 1,
          "nearest-minute rounding rounds 30 seconds up to one minute");

    relative = select_relative_status(
        0, eventAt(10), missingEvent, missingEvent,
        {windowAt("morning_blue", 10, 20)});
    check(relative.kind == RelativeStatusKind::Upcoming
              && relative.boundaryKind == RelativeBoundaryKind::WindowStart,
          "upcoming tie prefers window start over event");
    relative = select_relative_status(
        30 * minute, eventAt(20), missingEvent, missingEvent,
        {windowAt("morning_blue", 10, 20)});
    check(relative.kind == RelativeStatusKind::Past
              && relative.boundaryKind == RelativeBoundaryKind::WindowEnd,
          "past tie prefers window end over event");

    RelativeWindowInput invalidWindow = windowAt("broken", 10, 10);
    relative = select_relative_status(15 * minute, missingEvent, missingEvent, missingEvent,
                                      {invalidWindow});
    check(relative.kind == RelativeStatusKind::Unavailable
              && relative.reason == RelativeUnavailableReason::NoEvents,
          "invalid zero-length window is skipped");
    RelativeWindowInput disabledWindow = windowAt("disabled", 10, 20);
    disabledWindow.available = false;
    relative = select_relative_status(15 * minute, missingEvent, missingEvent, missingEvent,
                                      {disabledWindow});
    check(relative.kind == RelativeStatusKind::Unavailable
              && relative.reason == RelativeUnavailableReason::NoEvents,
          "unavailable window is skipped");
    RelativeWindowInput missingStart = windowAt("missing", 10, 20);
    missingStart.hasStart = false;
    relative = select_relative_status(15 * minute, missingEvent, missingEvent, missingEvent,
                                      {missingStart});
    check(relative.kind == RelativeStatusKind::Unavailable
              && relative.reason == RelativeUnavailableReason::NoEvents,
          "window without start boundary is skipped");

    relative = select_relative_status(-10 * minute, missingEvent, missingEvent,
                                      eventAt(-1), {});
    check(relative.kind == RelativeStatusKind::Upcoming && relative.minutes == 9,
          "pre-1970 epochs compute relative status");
    relative = select_relative_status(-15 * minute, missingEvent, missingEvent, missingEvent,
                                      {windowAt("past", -20, -10)});
    check(relative.kind == RelativeStatusKind::Current && relative.windowId == "past"
              && relative.minutes == 5,
          "pre-1970 window is current with remaining time");

    RelativeWindowInput springWindow;
    springWindow.id = "morning_blue";
    springWindow.available = true;
    springWindow.hasStart = true;
    springWindow.hasEnd = true;
    springWindow.startEpochMs = springStart;
    springWindow.endEpochMs = springEnd;
    relative = select_relative_status(springStart - minute, missingEvent, missingEvent,
                                      missingEvent, {springWindow});
    check(relative.kind == RelativeStatusKind::Upcoming && relative.minutes == 1,
          "DST gap instant uses UTC epoch difference");
    relative = select_relative_status(springEnd - minute, missingEvent, missingEvent,
                                      missingEvent, {springWindow});
    check(relative.kind == RelativeStatusKind::Current && relative.minutes == 1,
          "DST gap window end boundary gives remaining UTC time");
    RelativeWindowInput fallWindow;
    fallWindow.id = "evening_golden";
    fallWindow.available = true;
    fallWindow.hasStart = true;
    fallWindow.hasEnd = true;
    fallWindow.startEpochMs = fallStart;
    fallWindow.endEpochMs = fallEnd;
    relative = select_relative_status(fallStart + minute, missingEvent, missingEvent,
                                      missingEvent, {fallWindow});
    check(relative.kind == RelativeStatusKind::Current && relative.minutes == 59,
          "DST overlap instant stays inside current window with remaining time");

    relative = select_relative_status(
        0, unavailableEvent(RelativeReason::AlwaysAbove),
        unavailableEvent(RelativeReason::AlwaysAbove), eventAt(720), {});
    check(relative.kind == RelativeStatusKind::Unavailable
              && relative.reason == RelativeUnavailableReason::PolarDay,
          "polar day overrides available solar noon");
    relative = select_relative_status(
        0, unavailableEvent(RelativeReason::AlwaysBelow),
        unavailableEvent(RelativeReason::AlwaysBelow), eventAt(720), {});
    check(relative.kind == RelativeStatusKind::Unavailable
              && relative.reason == RelativeUnavailableReason::PolarNight,
          "polar night overrides available solar noon");
    relative = select_relative_status(
        0, unavailableEvent(RelativeReason::AlwaysBelow),
        unavailableEvent(RelativeReason::AlwaysBelow), eventAt(720), blueWindow);
    check(relative.kind == RelativeStatusKind::Upcoming
              && relative.boundaryKind == RelativeBoundaryKind::WindowStart
              && relative.minutes == 10,
          "polar twilight with available window keeps normal selection");

    RelativeWindowInput crossingWindow;
    crossingWindow.id = "evening_blue";
    crossingWindow.reason = RelativeReason::CrossesMidnight;
    relative = select_relative_status(
        0, unavailableEvent(RelativeReason::NotCrossed),
        unavailableEvent(RelativeReason::NotCrossed),
        unavailableEvent(RelativeReason::NoDailyExtremum), {crossingWindow});
    check(relative.kind == RelativeStatusKind::Unavailable
              && relative.reason == RelativeUnavailableReason::CrossesMidnight,
          "midnight-crossing-only schedule reports crosses-midnight unavailable reason");
    relative = select_relative_status(
        0, unavailableEvent(RelativeReason::NotCrossed),
        unavailableEvent(RelativeReason::NotCrossed),
        unavailableEvent(RelativeReason::NoDailyExtremum), {});
    check(relative.kind == RelativeStatusKind::Unavailable
              && relative.reason == RelativeUnavailableReason::NoEvents,
          "empty schedule reports no-events unavailable reason");

    // Primary schedule rows sort by resolved UTC instants; untimed rows remain canonical.
    const std::vector<ScheduleEventOrderInput> timezoneOrder = {
        {true, 79200000LL, 0},
        {true, 14400000LL, 1},
        {true, 36000000LL, 2},
    };
    const std::vector<std::size_t> ordered = order_schedule_events(timezoneOrder);
    check(ordered.size() == 3 && ordered[0] == 1 && ordered[1] == 2 && ordered[2] == 0,
          "schedule events sort noon, sunset, sunrise for UTC+8 location");
    const std::vector<ScheduleEventOrderInput> polarOrder = {
        {false, 0, 0},
        {true, 43200000LL, 1},
        {false, 0, 2},
    };
    const std::vector<std::size_t> polarOrdered = order_schedule_events(polarOrder);
    check(polarOrdered.size() == 3 && polarOrdered[0] == 1 && polarOrdered[1] == 0
              && polarOrdered[2] == 2,
          "timed schedule row precedes untimed rows in canonical order");

    // Compass declination refresh policy and explicit page-orientation conversion.
    check(std::fabs(normalize_azimuth_deg(-10.0) - 350.0) < 1e-9,
          "azimuth normalization wraps negative angles");
    check(std::fabs(needle_rotation_from_native(90.0, 0) - 270.0) < 1e-9,
          "portrait needle rotation is opposite native azimuth");
    check(std::fabs(needle_rotation_from_native(90.0, 90) - 0.0) < 1e-9,
          "landscape conversion adds page orientation explicitly");
    check(wmm_instant_valid(1735689600000LL) && !wmm_instant_valid(1893456000000LL),
          "WMM instant window is half-open");
    check(compass_declination_refresh_due(0, 1782028800000LL),
          "first declination check is due");
    check(!compass_declination_refresh_due(1782028800000LL, 1782028801000LL),
          "same-day clock tick does not refresh declination");
    check(compass_declination_refresh_due(1782028800000LL, 1782115200000LL),
          "UTC date rollover refreshes declination");
    check(compass_declination_refresh_due(1782028800000LL, 1782028700000LL),
          "backward clock correction refreshes declination");
    check(compass_declination_refresh_due(1893455000000LL, 1893456000000LL),
          "crossing WMM validity boundary refreshes declination");

    CompassTrust trust;
    trust.activate(1000);
    trust.setDeclination(true, false);
    CompassTrustSnapshot snap = trust.snapshot(1000);
    check(snap.sensor == TrustIndicator::Pending
              && snap.sensorReason == CompassSensorReason::Warmup
              && snap.calibration == TrustIndicator::Pending && !snap.needleVisible,
          "activation starts in neutral warm-up state");
    check(trust.next_expiry_mono_ms(1000) == 3000,
          "trust exposes the next warm-up expiry deadline");
    check(trust.next_expiry_mono_ms(3000) == 0,
          "expired warm-up deadline is excluded");
    snap = trust.snapshot(2999);
    check(snap.sensor == TrustIndicator::Pending,
          "warm-up stays pending before 2000 ms");
    snap = trust.snapshot(3000);
    check(snap.sensor == TrustIndicator::Bad && snap.sensorReason == CompassSensorReason::NoSensor
              && snap.calibration == TrustIndicator::NotApplicable
              && !snap.needleVisible,
          "warm-up timeout marks sensor unavailable at 2000 ms");

    CompassTrust healthy;
    healthy.activate(1000);
    healthy.setDeclination(true, false);
    healthy.onCompassSample(1000, 90.0, 0.8, 0);
    healthy.onAccelerometerSample(1000, 0.0, 0.0, 9.81);
    snap = healthy.snapshot(1000);
    check(snap.sensor == TrustIndicator::Good
              && snap.sensorReason == CompassSensorReason::Ready
              && snap.calibration == TrustIndicator::Good
              && snap.needleVisible && snap.warning == CompassWarning::None
              && std::fabs(snap.needleRotationDeg - 270.0) < 1e-9,
          "healthy compass and accelerometer show needle at converted rotation");
    check(healthy.next_expiry_mono_ms(1000) == 3000,
          "trust expiry deadline tracks the oldest fresh sample");
    snap = healthy.snapshot(2999);
    check(snap.needleVisible, "samples are fresh at 1999 ms");
    snap = healthy.snapshot(3000);
    check(!snap.needleVisible && snap.sensor == TrustIndicator::Bad
              && snap.sensorReason == CompassSensorReason::Stale,
          "samples are stale at 2000 ms");
    healthy.onCompassSample(3100, 90.0, 1.5, 0);
    snap = healthy.snapshot(3100);
    check(snap.sensor == TrustIndicator::Good && snap.calibration == TrustIndicator::Bad
              && !snap.needleVisible,
          "out-of-range calibration is untrusted");

    CompassTrust tiltDropout;
    tiltDropout.activate(1000);
    tiltDropout.setDeclination(true, false);
    tiltDropout.onCompassSample(1000, 0.0, 0.8, 0);
    tiltDropout.onAccelerometerSample(1000, 0.0, 0.0, 9.81);
    tiltDropout.onCompassSample(2000, 0.0, 0.8, 0);
    snap = tiltDropout.snapshot(2999);
    check(snap.needleVisible, "both fresh streams allow needle");
    snap = tiltDropout.snapshot(3000);
    check(!snap.needleVisible && snap.sensor == TrustIndicator::Good
              && snap.warning == CompassWarning::TiltUnavailable,
          "tilt-only dropout hides needle with tilt-unavailable warning");
    tiltDropout.onAccelerometerSample(3100, 0.0, 0.0, 9.81);
    tiltDropout.onCompassSample(3100, 0.0, 0.8, 0);
    snap = tiltDropout.snapshot(3100);
    check(snap.needleVisible && snap.warning == CompassWarning::None,
          "fresh accelerometer sample recovers tilt-only dropout");

    CompassTrust smoothing;
    smoothing.activate(0);
    smoothing.setDeclination(true, false);
    smoothing.onAccelerometerSample(0, 0.0, 0.0, 9.81);
    smoothing.onCompassSample(0, 1.0, 0.8, 0);
    smoothing.onCompassSample(100, 359.0, 0.8, 0);
    snap = smoothing.snapshot(100);
    check(std::fabs(snap.needleRotationDeg - 359.5) < 1e-6,
          "heading smoothing takes shortest wrap-around path");
    smoothing.onCompassSample(200, 359.0, 0.8, 90);
    snap = smoothing.snapshot(200);
    check(std::fabs(snap.needleRotationDeg - 91.0) < 1e-6,
          "orientation transition rebases smoothed heading");

    CompassTrust tilt;
    tilt.activate(0);
    tilt.setDeclination(true, false);
    tilt.onCompassSample(0, 0.0, 0.8, 0);
    const double pi = 3.14159265358979323846;
    auto tilted = [&](int64_t now, double deg) {
        const double rad = deg * pi / 180.0;
        tilt.onAccelerometerSample(now, 9.81 * std::sin(rad), 0.0, 9.81 * std::cos(rad));
    };
    tilted(0, 28.0);
    snap = tilt.snapshot(0);
    check(!snap.needleVisible && snap.warning == CompassWarning::HoldFlat,
          "initial tilt between thresholds is untrusted");
    tilted(10, 24.5);
    snap = tilt.snapshot(10);
    check(snap.needleVisible, "tilt below lower threshold enables needle");
    tilted(20, 29.0);
    snap = tilt.snapshot(20);
    check(snap.needleVisible, "tilt within hysteresis band keeps needle");
    tilted(30, 31.0);
    snap = tilt.snapshot(30);
    check(!snap.needleVisible && snap.warning == CompassWarning::HoldFlat,
          "tilt above upper threshold hides needle");
    tilted(40, 28.0);
    snap = tilt.snapshot(40);
    check(!snap.needleVisible, "tilt in hysteresis band stays hidden after warning");
    tilted(50, 24.0);
    snap = tilt.snapshot(50);
    check(snap.needleVisible, "tilt below lower threshold recovers needle");
    tilt.onAccelerometerSample(60, 0.0, 0.0, -9.81);
    snap = tilt.snapshot(60);
    check(!snap.needleVisible, "face-down/inverted orientation is untrusted");
    tilt.onAccelerometerSample(70, 0.0, 0.0, 0.0);
    snap = tilt.snapshot(70);
    check(!snap.needleVisible && snap.warning == CompassWarning::TiltUnavailable,
          "near-zero accelerometer norm is tilt-unavailable");
    tilt.onAccelerometerSample(80, 0.0, 0.0, 9.81);
    snap = tilt.snapshot(80);
    check(snap.needleVisible, "valid gravity sample recovers tilt-unavailable");

    CompassTrust precedence;
    precedence.activate(0);
    precedence.onCompassSample(0, 0.0, 0.8, 0);
    precedence.setDeclination(false, false);
    const double rad31 = 31.0 * pi / 180.0;
    precedence.onAccelerometerSample(0, 9.81 * std::sin(rad31), 0.0,
                                     9.81 * std::cos(rad31));
    snap = precedence.snapshot(0);
    check(!snap.needleVisible && snap.warning == CompassWarning::DeclinationUnavailable,
          "declination unavailable outranks tilt warning");
    precedence.setDeclination(true, true);
    snap = precedence.snapshot(0);
    check(!snap.needleVisible && snap.warning == CompassWarning::WeakFieldCaution,
          "weak-field caution outranks tilt warning");
    precedence.setDeclination(true, false);
    snap = precedence.snapshot(0);
    check(snap.warning == CompassWarning::HoldFlat,
          "tilt warning resumes when higher-priority warnings clear");
    precedence.onCompassUnavailable();
    snap = precedence.snapshot(10);
    check(!snap.needleVisible && snap.warning == CompassWarning::None
              && snap.sensor == TrustIndicator::Bad,
          "sensor failure suppresses tilt warning and hides needle");
    precedence.onAccelerometerSample(10, 0.0, 0.0, 9.81);
    precedence.onCompassSample(10, 0.0, 0.8, 0);
    snap = precedence.snapshot(10);
    check(snap.needleVisible && snap.sensor == TrustIndicator::Good,
          "compass recovers on valid sample");
    precedence.setDeclination(true, true);
    snap = precedence.snapshot(10);
    check(!snap.needleVisible && snap.warning == CompassWarning::WeakFieldCaution,
          "caution hides needle even with healthy sensor/tilt");

    // OCR review regressions: non-finite helpers/samples, exact calibration
    // boundary, stale/untrusted smoothing rebase, stale tilt hysteresis reset,
    // deactivate ignore, and midnight/pre-1970 declination refresh policy.
    check(std::fabs(normalize_azimuth_deg(std::nan(""))) < 1e-9,
          "non-finite azimuth normalizes safely to zero");
    check(std::fabs(normalize_azimuth_deg(INFINITY)) < 1e-9,
          "infinite azimuth normalizes safely to zero");

    CompassTrust boundaries;
    boundaries.activate(0);
    boundaries.setDeclination(true, false);
    boundaries.onAccelerometerSample(0, 0.0, 0.0, 9.81);
    boundaries.onCompassSample(0, 90.0, 0.60, 0);
    snap = boundaries.snapshot(0);
    check(snap.calibration == TrustIndicator::Good && snap.needleVisible,
          "calibration exactly at 0.60 is trusted");
    boundaries.onCompassSample(10, 90.0, 0.599, 0);
    snap = boundaries.snapshot(10);
    check(snap.calibration == TrustIndicator::Bad && !snap.needleVisible,
          "calibration just below 0.60 is untrusted");
    boundaries.onCompassSample(20, 90.0, -0.1, 0);
    snap = boundaries.snapshot(20);
    check(snap.calibration == TrustIndicator::Bad && !snap.needleVisible,
          "negative calibration is untrusted");

    CompassTrust untrustedRebase;
    untrustedRebase.activate(0);
    untrustedRebase.setDeclination(true, false);
    untrustedRebase.onAccelerometerSample(0, 0.0, 0.0, 9.81);
    untrustedRebase.onCompassSample(0, 90.0, 0.10, 0);
    untrustedRebase.onCompassSample(100, 180.0, 0.80, 0);
    snap = untrustedRebase.snapshot(100);
    check(snap.needleVisible && std::fabs(snap.needleRotationDeg - 180.0) < 1e-6,
          "first trusted heading rebases after an untrusted sample");

    CompassTrust staleRebase;
    staleRebase.activate(0);
    staleRebase.setDeclination(true, false);
    staleRebase.onAccelerometerSample(0, 0.0, 0.0, 9.81);
    staleRebase.onCompassSample(0, 90.0, 0.80, 0);
    staleRebase.onCompassSample(2500, 180.0, 0.80, 0);
    snap = staleRebase.snapshot(2500);
    check(std::fabs(snap.needleRotationDeg - 180.0) < 1e-6,
          "first heading after a stale gap rebases instead of blending");

    CompassTrust staleTilt;
    staleTilt.activate(0);
    staleTilt.setDeclination(true, false);
    staleTilt.onCompassSample(0, 0.0, 0.80, 0);
    const double rad24b = 24.0 * pi / 180.0;
    const double rad28b = 28.0 * pi / 180.0;
    staleTilt.onAccelerometerSample(0, 9.81 * std::sin(rad24b), 0.0,
                                    9.81 * std::cos(rad24b));
    check(staleTilt.snapshot(0).needleVisible, "tilt below lower threshold accepted");
    staleTilt.onCompassSample(2500, 0.0, 0.80, 0);
    staleTilt.onAccelerometerSample(2500, 9.81 * std::sin(rad28b), 0.0,
                                    9.81 * std::cos(rad28b));
    snap = staleTilt.snapshot(2500);
    check(!snap.needleVisible && snap.warning == CompassWarning::HoldFlat,
          "tilt hysteresis resets after a stale accelerometer gap");

    CompassTrust inactive;
    inactive.activate(0);
    inactive.deactivate();
    inactive.onCompassSample(20, 10.0, 0.9, 0);
    inactive.onAccelerometerSample(20, 0.0, 0.0, 9.81);
    snap = inactive.snapshot(20);
    check(!snap.active && !snap.needleVisible && snap.sensor == TrustIndicator::Pending,
          "deactivated trust ignores samples until reactivation");
    inactive.activate(30);
    snap = inactive.snapshot(30);
    check(snap.active && snap.sensor == TrustIndicator::Pending && !snap.needleVisible,
          "reactivation starts fresh warm-up");

    CompassTrust nonFinite;
    nonFinite.activate(0);
    nonFinite.setDeclination(true, false);
    nonFinite.onCompassSample(0, std::nan(""), 0.8, 0);
    snap = nonFinite.snapshot(0);
    check(snap.sensor == TrustIndicator::Bad
              && snap.sensorReason == CompassSensorReason::Invalid && !snap.needleVisible,
          "non-finite compass sample marks sensor invalid");
    nonFinite.onCompassSample(10, 0.0, 0.8, 0);
    nonFinite.onAccelerometerSample(10, 0.0, 0.0, std::nan(""));
    snap = nonFinite.snapshot(10);
    check(!snap.needleVisible && snap.warning == CompassWarning::TiltUnavailable,
          "non-finite accelerometer sample marks tilt unavailable");

    check(compass_declination_refresh_due(1782086399999LL, 1782086400000LL),
          "UTC midnight boundary refreshes declination");
    check(!compass_declination_refresh_due(-1000, -500),
          "non-sentinel pre-1970 timestamps do not refresh every tick");
    check(compass_declination_refresh_due(0, -500),
          "zero sentinel forces initial declination refresh");

    CompassTrust deadlines;
    deadlines.activate(0);
    deadlines.setDeclination(true, false);
    deadlines.onAccelerometerSample(0, 0.0, 0.0, 9.81);
    deadlines.onCompassSample(500, 0.0, 0.8, 0);
    check(deadlines.next_expiry_mono_ms(500) == 2000,
          "earlier stream expiry remains the next deadline");
    check(deadlines.next_expiry_mono_ms(2000) == 2500,
          "expired stream deadline is skipped for the next fresh stream");

    std::cout << "state smoke OK\n";
    return 0;
}
