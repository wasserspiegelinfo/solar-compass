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

#ifdef SOLARCOMPASS_FFI_TEST
    auto panic_result = solarcompass_test::inject_panic_survived();
    check(panic_result.survived, "panic is caught at FFI boundary");
#endif

    std::cout << "bridge smoke OK\n";
    return 0;
}
