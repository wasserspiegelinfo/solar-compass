#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

#include "solarcompass_core.h"
#ifdef SOLARCOMPASS_FFI_TEST
#include "solarcompass_test_bridge.h"
#endif

using namespace solarcompass;

static void check(bool cond, const char *msg) {
    if (!cond) {
        std::cerr << "FAIL: " << msg << "\n";
        std::exit(1);
    }
}

int main() {
    auto day = compute_day(rust::String("Berlin"), 52.52, 13.405,
                           rust::String("Europe/Berlin"), rust::String("2026-06-21"));
    check(day.ok, "Berlin day computation succeeds");
    check(day.windows.size() == 4, "four windows returned");
    check(day.sunrise.available && day.sunrise.has_time, "sunrise available");
    check(day.sunrise.azimuth_deg > 0.0 && day.sunrise.azimuth_deg < 360.0,
          "sunrise azimuth in range");
    check(std::string(day.sunrise.local_datetime).substr(0, 16) == "2026-06-21T04:43",
          "Berlin sunrise local time");

    auto invalid = compute_day(rust::String("X"), 91.0, 0.0, rust::String("UTC"),
                               rust::String("2026-06-21"));
    check(!invalid.ok && invalid.error_kind == ErrorKind::InvalidInput,
          "invalid latitude typed error");
    check(invalid.error_detail == ErrorDetail::InvalidCoordinates,
          "invalid latitude typed detail");

    auto skipped = compute_day(rust::String("Apia"), -13.8333, -171.7667,
                               rust::String("Pacific/Apia"), rust::String("2011-12-30"));
    check(!skipped.ok && skipped.error_kind == ErrorKind::SkippedDate,
          "skipped date typed error");
    check(skipped.error_detail == ErrorDetail::SkippedDate,
          "skipped date typed detail");

    auto now = local_now(rust::String("Europe/Berlin"), 1792888200000LL);
    check(now.ok, "local_now succeeds");
    check(std::string(now.time.requested_local) == "2026-10-25T02:30:00",
          "local_now wall time");
    check(now.time.offset_seconds == 7200, "local_now earliest occurrence offset");
    check(now.time.occurrence == LocalOccurrence::AmbiguousFirst,
          "local_now reports first overlap occurrence");

    auto ambiguous = sun_at_local(rust::String("Berlin"), 52.52, 13.405,
                                  rust::String("Europe/Berlin"),
                                  rust::String("2026-10-25"), 150);
    check(ambiguous.ok, "sun_at_local succeeds");
    check(ambiguous.resolved.kind == TimeResolutionKind::AmbiguousEarliest,
          "ambiguous local time uses earliest");
    check(ambiguous.azimuth_deg >= 0.0 && ambiguous.azimuth_deg < 360.0,
          "sun position azimuth range");

    // 01:30 UTC on 2026-10-25 is the second occurrence of 02:30 Berlin time.
    auto explicit_time = sun_at_instant(rust::String("Berlin"), 52.52, 13.405,
                                        rust::String("Europe/Berlin"), 1792891800000LL);
    check(explicit_time.ok, "sun_at_instant succeeds");
    check(explicit_time.resolved.kind == TimeResolutionKind::Exact,
          "explicit instant stays exact");
    check(explicit_time.resolved.offset_seconds == 3600,
          "second overlap occurrence keeps CET offset");
    check(explicit_time.resolved.occurrence == LocalOccurrence::AmbiguousSecond,
          "explicit instant reports second overlap occurrence");
    auto ordinary_time = sun_at_instant(rust::String("Berlin"), 52.52, 13.405,
                                        rust::String("Europe/Berlin"), 1782028800000LL);
    check(ordinary_time.ok && ordinary_time.resolved.occurrence == LocalOccurrence::Unique,
          "ordinary explicit instant reports unique occurrence");

    auto search = search_cities(rust::String("Portland"));
    check(search.ok && search.cities.size() >= 2, "Portland search returns duplicates");
    bool has_or = false;
    for (const auto &city : search.cities) {
        if (city.has_state && std::string(city.state) == "OR")
            has_or = true;
    }
    check(has_or, "Portland result includes OR context");

    auto added = saved_add(rust::String(""), rust::String("Berlin"), 52.52, 13.405,
                           rust::String("Europe/Berlin"));
    check(added.ok, "saved_add succeeds");
    auto decoded = decode_saved_locations(added.json);
    check(decoded.ok && decoded.locations.size() == 1, "saved JSON round-trip");
    auto corrupt = saved_add(rust::String("not-json"), rust::String("X"), 0.0, 0.0,
                             rust::String("UTC"));
    check(!corrupt.ok && corrupt.error_kind == ErrorKind::InvalidSavedData,
          "corrupt saved JSON typed error");
    check(corrupt.error_detail == ErrorDetail::CorruptSavedData,
          "corrupt saved JSON typed detail");
    auto empty_name = saved_add(rust::String(""), rust::String(" "), 0.0, 0.0,
                                rust::String("UTC"));
    check(!empty_name.ok && empty_name.error_kind == ErrorKind::InvalidInput &&
              empty_name.error_detail == ErrorDetail::EmptyName,
          "empty saved name typed detail");
    auto duplicate = saved_add(added.json, rust::String("berlin"), 0.0, 0.0,
                               rust::String("UTC"));
    check(!duplicate.ok && duplicate.error_kind == ErrorKind::InvalidInput &&
              duplicate.error_detail == ErrorDetail::DuplicateName,
          "duplicate saved name typed detail");

    auto decl = declination(80.0, 0.0, 1735689600000LL);
    check(decl.ok && std::fabs(decl.declination_deg - 1.28) <= 0.05,
          "WMM2025 reference declination through FFI");
    auto decl_caution = declination(82.0, 87.0, 1735689600000LL);
    check(decl_caution.ok && decl_caution.caution, "caution zone flag through FFI");
    auto decl_unavailable = declination(52.52, 13.405, 1893456000000LL);
    check(!decl_unavailable.ok && decl_unavailable.error_kind == ErrorKind::Unavailable,
          "out-of-window declination typed unavailable");

    // Dial geometry and typed day-arc membership through FFI.
    check(std::string(day.sunrise.local_datetime).size() >= 16, "sunrise local datetime present");
    check(day.sunrise.has_time && day.sunrise.local_minute_of_day == 4 * 60 + 43,
          "sunrise typed local minute matches Berlin baseline");
    check(day.dial.wedges.size() == 4, "dial wedges returned for four windows");
    const bool anyValidWedge = std::any_of(
        day.dial.wedges.begin(), day.dial.wedges.end(),
        [](const FfiDialWedge &wedge) { return wedge.valid; });
    check(anyValidWedge, "at least one dial wedge is valid");
    const FfiDayArc positiveArc{DayArcKind::Arc, 100.0, 40.0};
    check(dial_day_arc_contains(positiveArc, 100.0), "positive arc includes start");
    check(dial_day_arc_contains(positiveArc, 140.0), "positive arc includes end");
    check(!dial_day_arc_contains(positiveArc, 141.0), "positive arc excludes beyond end");
    check(dial_day_arc_contains(positiveArc, 460.0), "unnormalized bearing normalized");
    check(!dial_day_arc_contains(positiveArc, std::nan("")), "non-finite bearing rejected");
    const FfiDayArc negativeArc{DayArcKind::Arc, 100.0, -40.0};
    check(!dial_day_arc_contains(negativeArc, 100.0), "negative arc excludes start");
    check(dial_day_arc_contains(negativeArc, 60.0), "negative arc includes end");
    check(!dial_day_arc_contains(negativeArc, 59.0), "negative arc excludes before end");
    const FfiDayArc zeroArc{DayArcKind::Arc, 10.0, 0.0};
    check(!dial_day_arc_contains(zeroArc, 10.0), "zero sweep contains nothing");
    check(dial_day_arc_contains(FfiDayArc{DayArcKind::Full, 0.0, 0.0}, 123.0),
          "full arc contains all bearings");
    check(!dial_day_arc_contains(FfiDayArc{DayArcKind::None, 0.0, 0.0}, 123.0),
          "no arc contains nothing");
    const FfiDayArc fullSweepArc{DayArcKind::Arc, 100.0, -360.0};
    check(dial_day_arc_contains(fullSweepArc, 0.0),
          "minus-360 sweep contains all finite bearings");

    // Typed local minutes distinguish absent time from valid midnight minute 0.
    const FfiTimeResult midnight = local_now(rust::String("UTC"), 0);
    check(midnight.ok && midnight.time.local_minute_of_day == 0
              && std::string(midnight.time.resolved_local) == "1970-01-01T00:00:00",
          "valid midnight has local minute zero");
    const FfiDaySnapshot polar = compute_day(rust::String("Arctic"), 80.0, 0.0,
                                             rust::String("UTC"), rust::String("2026-06-21"));
    check(polar.ok && !polar.sunrise.has_time && polar.sunrise.local_minute_of_day == 0
              && polar.dial.day_arc.kind == DayArcKind::Full,
          "polar day reports full arc and absent time defaults minute to zero");

    // Relative status selection and order through FFI.
    FfiRelativeEvent missing{};
    missing.available = false;
    missing.has_time = false;
    missing.has_reason = false;
    missing.reason = AvailabilityReason::NotCrossed;
    missing.epoch_ms = 0;
    FfiRelativeEvent sunrise5{};
    sunrise5.available = true;
    sunrise5.has_time = true;
    sunrise5.epoch_ms = 5 * 60000LL;
    FfiRelativeEvent sunset25{};
    sunset25.available = true;
    sunset25.has_time = true;
    sunset25.epoch_ms = 25 * 60000LL;
    FfiRelativeEvent noon15{};
    noon15.available = true;
    noon15.has_time = true;
    noon15.epoch_ms = 15 * 60000LL;
    const FfiRelativeStatusSelection exactNoon = select_relative_status(
        15 * 60000LL, sunrise5, sunset25, noon15, {});
    check(exactNoon.kind == FfiRelativeStatusKind::Past
              && exactNoon.boundary_kind == FfiRelativeBoundaryKind::SolarNoon
              && exactNoon.just_now,
          "exact noon wins over later sunset through FFI");
    FfiRelativeWindow blue{};
    blue.id = WindowId::MorningBlue;
    blue.available = true;
    blue.has_start = true;
    blue.has_end = true;
    blue.has_reason = false;
    blue.start_epoch_ms = 10 * 60000LL;
    blue.end_epoch_ms = 20 * 60000LL;
    rust::Vec<FfiRelativeWindow> relWindows;
    relWindows.push_back(blue);
    const FfiRelativeStatusSelection current = select_relative_status(
        15 * 60000LL, missing, missing, missing, relWindows);
    check(current.kind == FfiRelativeStatusKind::Current && current.has_window_id
              && current.window_id == WindowId::MorningBlue && current.minutes == 5,
          "window selection through FFI reports remaining time");

    rust::Vec<FfiScheduleEventOrderInput> orderInputs;
    FfiScheduleEventOrderInput o0{};
    o0.has_time = true;
    o0.epoch_ms = 79200000;
    o0.canonical_rank = 0;
    FfiScheduleEventOrderInput o1{};
    o1.has_time = true;
    o1.epoch_ms = 14400000;
    o1.canonical_rank = 1;
    FfiScheduleEventOrderInput o2{};
    o2.has_time = true;
    o2.epoch_ms = 36000000;
    o2.canonical_rank = 2;
    orderInputs.push_back(o0);
    orderInputs.push_back(o1);
    orderInputs.push_back(o2);
    const rust::Vec<uint32_t> ordered = order_schedule_events(orderInputs);
    check(ordered.size() == 3 && ordered[0] == 1 && ordered[1] == 2 && ordered[2] == 0,
          "schedule order through FFI sorts by UTC instant");

    // Formatting rules and marker normalization baselines through FFI.
    const FfiRoundedDecimal deg = format_degrees(12.34);
    check(deg.units == 123 && deg.places == 1 && !deg.negative, "degree rule rounds to tenths");
    const FfiSignedDegreesDisplay negZero = format_signed_degrees(-0.04);
    check(negZero.value.units == 0 && negZero.value.negative && !negZero.leading_plus,
          "signed degrees preserve negative zero and omit plus");
    const FfiDeclinationDisplay declNearZero = format_declination(-0.05, true);
    check(declNearZero.state == DeclinationState::NearZero
              && declNearZero.magnitude.units == 0,
          "declination -0.05 rounds to near-zero");
    const FfiDeclinationDisplay declWest = format_declination(-0.06, true);
    check(declWest.state == DeclinationState::West && declWest.magnitude.units == 1,
          "declination west classification and magnitude");
    const FfiDeclinationDisplay declUnavailable = format_declination(10.0, false);
    check(declUnavailable.state == DeclinationState::Unavailable,
          "unavailable declination classified explicitly");
    const FfiCoordinatesDisplay coords = format_coordinates(52.52, 13.405);
    check(coords.lat.units == 525200 && coords.lon.units == 134050,
          "coordinate precision is four places");
    check(std::string(format_utc_offset(7200)) == "UTC+02:00", "positive UTC offset text");
    check(std::string(format_utc_offset(0)) == "UTC", "zero UTC offset text");
    check(std::string(format_utc_offset(-1800)) == "UTC-00:30", "negative UTC offset text");
    check(std::string(format_utc_offset(1234)) == "UTC+00:20",
          "historical UTC seconds truncate to minutes");
    check(needle_heading_deg(359.6) == 0, "needle heading wraps to zero");
    check(std::fabs(normalize_azimuth(-10.0) - 350.0) < 1e-9,
          "marker azimuth normalization wraps negative angles");

    // Canonical token lookups through FFI.
    check(std::string(error_kind_token(ErrorKind::SkippedDate)) == "skipped_date",
          "rust error token lookup");
    check(std::string(window_id_token(WindowId::EveningGolden)) == "evening_golden",
          "rust window token lookup");
    check(std::string(declination_state_token(DeclinationState::NearZero)) == "near_zero",
          "rust declination token lookup");
    check(std::string(relative_status_kind_token(FfiRelativeStatusKind::Current)) == "current",
          "rust relative token lookup");

#ifdef SOLARCOMPASS_FFI_TEST
    auto panic_result = solarcompass_test::inject_panic_survived();
    check(panic_result.survived, "panic is caught at FFI boundary");
#endif

    std::cout << "bridge smoke OK\n";
    return 0;
}
