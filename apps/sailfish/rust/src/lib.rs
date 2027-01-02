//! Sailfish cxx FFI bridge for solar-core.
//! All entry points are non-throwing value DTOs and wrap panics.

use std::panic::{catch_unwind, AssertUnwindSafe};

use chrono::NaiveDate;
use solar_core::{
    add_saved_location as core_add_saved_location, compute_day as core_compute_day,
    decode_saved_locations as core_decode_saved_locations,
    delete_saved_location as core_delete_saved_location,
    encode_saved_locations as core_encode_saved_locations, magnetic_declination, parse_date,
    rename_saved_location as core_rename_saved_location, resolve_explicit_instant,
    search_cities as core_search_cities, sun_position, sun_position_at_local,
    validate_saved_locations as core_validate_saved_locations,
    AvailabilityReason as CoreAvailabilityReason, CoreError, ErrorDetail as CoreErrorDetail,
    ErrorKind as CoreErrorKind, EventTime as CoreEventTime, LocalOccurrence as CoreLocalOccurrence,
    Location, TimeResolutionKind as CoreTimeResolutionKind, Window as CoreWindow,
    WindowId as CoreWindowId,
};

#[cfg(feature = "ffi-test")]
mod ffi_test;

#[cxx::bridge(namespace = "solarcompass")]
mod ffi {
    enum ErrorKind {
        InvalidInput,
        InvalidTimezone,
        SkippedDate,
        InvalidSavedData,
        NotFound,
        Internal,
        Unavailable,
    }

    enum ErrorDetail {
        Generic,
        EmptyName,
        DuplicateName,
        InvalidCoordinates,
        InvalidDate,
        SkippedDate,
        CorruptSavedData,
    }

    enum AvailabilityReason {
        AlwaysAbove,
        AlwaysBelow,
        NotCrossed,
        Tangent,
        CrossesMidnight,
        NoDailyExtremum,
    }

    enum TimeResolutionKind {
        Exact,
        AmbiguousEarliest,
        GapShifted,
    }

    enum LocalOccurrence {
        Unique,
        AmbiguousFirst,
        AmbiguousSecond,
    }

    enum WindowId {
        MorningBlue,
        MorningGolden,
        EveningGolden,
        EveningBlue,
    }

    struct FfiResolvedTime {
        requested_local: String,
        resolved_local: String,
        instant_utc_ms: i64,
        offset_seconds: i32,
        kind: TimeResolutionKind,
        occurrence: LocalOccurrence,
    }

    struct FfiBoundary {
        instant_utc_ms: i64,
        local_datetime: String,
        offset_seconds: i32,
        azimuth_deg: f64,
    }

    struct FfiEvent {
        available: bool,
        has_reason: bool,
        reason: AvailabilityReason,
        has_time: bool,
        instant_utc_ms: i64,
        local_datetime: String,
        offset_seconds: i32,
        azimuth_deg: f64,
    }

    struct FfiWindow {
        id: WindowId,
        available: bool,
        has_reason: bool,
        reason: AvailabilityReason,
        has_start: bool,
        start: FfiBoundary,
        has_end: bool,
        end: FfiBoundary,
    }

    struct FfiDaySnapshot {
        ok: bool,
        error_kind: ErrorKind,
        error_detail: ErrorDetail,
        error_message: String,
        date: String,
        day_start_utc_ms: i64,
        day_end_utc_ms: i64,
        solar_noon: FfiEvent,
        sunrise: FfiEvent,
        sunset: FfiEvent,
        windows: Vec<FfiWindow>,
    }

    struct FfiSunResult {
        ok: bool,
        error_kind: ErrorKind,
        error_detail: ErrorDetail,
        error_message: String,
        azimuth_deg: f64,
        elevation_deg: f64,
        resolved: FfiResolvedTime,
    }

    struct FfiTimeResult {
        ok: bool,
        error_kind: ErrorKind,
        error_detail: ErrorDetail,
        error_message: String,
        time: FfiResolvedTime,
    }

    struct FfiCity {
        name: String,
        lat: f64,
        lon: f64,
        tz: String,
        has_state: bool,
        state: String,
        country: String,
    }

    struct FfiSearchResult {
        ok: bool,
        error_kind: ErrorKind,
        error_detail: ErrorDetail,
        error_message: String,
        cities: Vec<FfiCity>,
    }

    struct FfiLocation {
        name: String,
        lat: f64,
        lon: f64,
        tz: String,
    }

    struct FfiLocationResult {
        ok: bool,
        error_kind: ErrorKind,
        error_detail: ErrorDetail,
        error_message: String,
        name: String,
        lat: f64,
        lon: f64,
        tz: String,
    }

    struct FfiJsonResult {
        ok: bool,
        error_kind: ErrorKind,
        error_detail: ErrorDetail,
        error_message: String,
        json: String,
    }

    struct FfiLocationsResult {
        ok: bool,
        error_kind: ErrorKind,
        error_detail: ErrorDetail,
        error_message: String,
        locations: Vec<FfiLocation>,
    }

    struct FfiDeclinationResult {
        ok: bool,
        error_kind: ErrorKind,
        error_detail: ErrorDetail,
        error_message: String,
        declination_deg: f64,
        horizontal_intensity_nt: f64,
        caution: bool,
    }

    extern "Rust" {
        fn compute_day(
            name: String,
            lat: f64,
            lon: f64,
            tz: String,
            date: String,
        ) -> FfiDaySnapshot;
        fn sun_at_local(
            name: String,
            lat: f64,
            lon: f64,
            tz: String,
            date: String,
            minute_of_day: u16,
        ) -> FfiSunResult;
        fn sun_at_instant(
            name: String,
            lat: f64,
            lon: f64,
            tz: String,
            epoch_ms: i64,
        ) -> FfiSunResult;
        fn local_now(tz: String, epoch_ms: i64) -> FfiTimeResult;
        fn search_cities(query: String) -> FfiSearchResult;
        fn validate_location(name: String, lat: f64, lon: f64, tz: String) -> FfiLocationResult;
        fn encode_saved_locations(locations: Vec<FfiLocation>) -> FfiJsonResult;
        fn decode_saved_locations(json: String) -> FfiLocationsResult;
        fn saved_add(json: String, name: String, lat: f64, lon: f64, tz: String) -> FfiJsonResult;
        fn saved_rename(json: String, index: u32, new_name: String) -> FfiJsonResult;
        fn saved_delete(json: String, index: u32) -> FfiJsonResult;
        fn declination(lat: f64, lon: f64, epoch_ms: i64) -> FfiDeclinationResult;
    }
}

use ffi::*;

fn map_error_kind(kind: CoreErrorKind) -> ErrorKind {
    match kind {
        CoreErrorKind::InvalidInput => ErrorKind::InvalidInput,
        CoreErrorKind::InvalidTimezone => ErrorKind::InvalidTimezone,
        CoreErrorKind::SkippedDate => ErrorKind::SkippedDate,
        CoreErrorKind::InvalidSavedData => ErrorKind::InvalidSavedData,
        CoreErrorKind::NotFound => ErrorKind::NotFound,
        CoreErrorKind::Internal => ErrorKind::Internal,
        CoreErrorKind::Unavailable => ErrorKind::Unavailable,
    }
}

fn map_error_detail(detail: CoreErrorDetail) -> ErrorDetail {
    match detail {
        CoreErrorDetail::Generic => ErrorDetail::Generic,
        CoreErrorDetail::EmptyName => ErrorDetail::EmptyName,
        CoreErrorDetail::DuplicateName => ErrorDetail::DuplicateName,
        CoreErrorDetail::InvalidCoordinates => ErrorDetail::InvalidCoordinates,
        CoreErrorDetail::InvalidDate => ErrorDetail::InvalidDate,
        CoreErrorDetail::SkippedDate => ErrorDetail::SkippedDate,
        CoreErrorDetail::CorruptSavedData => ErrorDetail::CorruptSavedData,
    }
}

fn map_reason(reason: CoreAvailabilityReason) -> AvailabilityReason {
    match reason {
        CoreAvailabilityReason::AlwaysAbove => AvailabilityReason::AlwaysAbove,
        CoreAvailabilityReason::AlwaysBelow => AvailabilityReason::AlwaysBelow,
        CoreAvailabilityReason::NotCrossed => AvailabilityReason::NotCrossed,
        CoreAvailabilityReason::Tangent => AvailabilityReason::Tangent,
        CoreAvailabilityReason::CrossesMidnight => AvailabilityReason::CrossesMidnight,
        CoreAvailabilityReason::NoDailyExtremum => AvailabilityReason::NoDailyExtremum,
    }
}

fn map_resolution_kind(kind: CoreTimeResolutionKind) -> TimeResolutionKind {
    match kind {
        CoreTimeResolutionKind::Exact => TimeResolutionKind::Exact,
        CoreTimeResolutionKind::AmbiguousEarliest => TimeResolutionKind::AmbiguousEarliest,
        CoreTimeResolutionKind::GapShifted => TimeResolutionKind::GapShifted,
    }
}

fn map_occurrence(occurrence: CoreLocalOccurrence) -> LocalOccurrence {
    match occurrence {
        CoreLocalOccurrence::Unique => LocalOccurrence::Unique,
        CoreLocalOccurrence::AmbiguousFirst => LocalOccurrence::AmbiguousFirst,
        CoreLocalOccurrence::AmbiguousSecond => LocalOccurrence::AmbiguousSecond,
    }
}

fn map_window_id(id: CoreWindowId) -> WindowId {
    match id {
        CoreWindowId::MorningBlue => WindowId::MorningBlue,
        CoreWindowId::MorningGolden => WindowId::MorningGolden,
        CoreWindowId::EveningGolden => WindowId::EveningGolden,
        CoreWindowId::EveningBlue => WindowId::EveningBlue,
    }
}

fn empty_resolved() -> FfiResolvedTime {
    FfiResolvedTime {
        requested_local: String::new(),
        resolved_local: String::new(),
        instant_utc_ms: 0,
        offset_seconds: 0,
        kind: TimeResolutionKind::Exact,
        occurrence: LocalOccurrence::Unique,
    }
}

fn empty_boundary() -> FfiBoundary {
    FfiBoundary {
        instant_utc_ms: 0,
        local_datetime: String::new(),
        offset_seconds: 0,
        azimuth_deg: 0.0,
    }
}

fn empty_event() -> FfiEvent {
    FfiEvent {
        available: false,
        has_reason: false,
        reason: AvailabilityReason::NotCrossed,
        has_time: false,
        instant_utc_ms: 0,
        local_datetime: String::new(),
        offset_seconds: 0,
        azimuth_deg: 0.0,
    }
}

fn error_day(error: CoreError, date: String) -> FfiDaySnapshot {
    FfiDaySnapshot {
        ok: false,
        error_kind: map_error_kind(error.kind),
        error_detail: map_error_detail(error.detail),
        error_message: error.message,
        date,
        day_start_utc_ms: 0,
        day_end_utc_ms: 0,
        solar_noon: empty_event(),
        sunrise: empty_event(),
        sunset: empty_event(),
        windows: Vec::new(),
    }
}

fn internal_day() -> FfiDaySnapshot {
    error_day(
        CoreError::internal("rust panic caught at FFI boundary"),
        String::new(),
    )
}

fn date_string(date: NaiveDate) -> String {
    date.format("%Y-%m-%d").to_string()
}

fn datetime_string(dt: chrono::NaiveDateTime) -> String {
    dt.format("%Y-%m-%dT%H:%M:%S").to_string()
}

fn map_resolved(r: solar_core::ResolvedTime) -> FfiResolvedTime {
    FfiResolvedTime {
        requested_local: datetime_string(r.requested_local),
        resolved_local: datetime_string(r.resolved_local),
        instant_utc_ms: r.instant_utc_ms,
        offset_seconds: r.offset_seconds,
        kind: map_resolution_kind(r.kind),
        occurrence: map_occurrence(r.occurrence),
    }
}

fn map_event(event: &CoreEventTime) -> FfiEvent {
    FfiEvent {
        available: event.available,
        has_reason: event.reason.is_some(),
        reason: event
            .reason
            .map(map_reason)
            .unwrap_or(AvailabilityReason::NotCrossed),
        has_time: event.instant_utc_ms.is_some(),
        instant_utc_ms: event.instant_utc_ms.unwrap_or(0),
        local_datetime: event
            .local_datetime
            .map(datetime_string)
            .unwrap_or_default(),
        offset_seconds: event.offset_seconds.unwrap_or(0),
        azimuth_deg: event.azimuth_deg.unwrap_or(0.0),
    }
}

fn map_boundary(b: &solar_core::WindowBoundary) -> FfiBoundary {
    FfiBoundary {
        instant_utc_ms: b.instant_utc_ms,
        local_datetime: datetime_string(b.local_datetime),
        offset_seconds: b.offset_seconds,
        azimuth_deg: b.azimuth_deg,
    }
}

fn map_window(w: &CoreWindow) -> FfiWindow {
    FfiWindow {
        id: map_window_id(w.id),
        available: w.available,
        has_reason: w.reason.is_some(),
        reason: w
            .reason
            .map(map_reason)
            .unwrap_or(AvailabilityReason::NotCrossed),
        has_start: w.start.is_some(),
        start: w
            .start
            .as_ref()
            .map(map_boundary)
            .unwrap_or_else(empty_boundary),
        has_end: w.end.is_some(),
        end: w
            .end
            .as_ref()
            .map(map_boundary)
            .unwrap_or_else(empty_boundary),
    }
}

fn make_location(name: &str, lat: f64, lon: f64, tz: &str) -> Result<Location, CoreError> {
    Location::new(name, lat, lon, tz)
}

fn compute_day(name: String, lat: f64, lon: f64, tz: String, date: String) -> FfiDaySnapshot {
    match catch_unwind(AssertUnwindSafe(|| {
        let date_display = date.clone();
        let location = match make_location(&name, lat, lon, &tz) {
            Ok(l) => l,
            Err(e) => return error_day(e, date_display),
        };
        let parsed_date = match parse_date(&date) {
            Ok(d) => d,
            Err(e) => return error_day(e, date_display),
        };
        let snapshot = match core_compute_day(&location, parsed_date) {
            Ok(s) => s,
            Err(e) => return error_day(e, date_display),
        };
        FfiDaySnapshot {
            ok: true,
            error_kind: ErrorKind::InvalidInput,
            error_detail: ErrorDetail::Generic,
            error_message: String::new(),
            date: date_string(snapshot.date),
            day_start_utc_ms: snapshot.day_start_utc_ms,
            day_end_utc_ms: snapshot.day_end_utc_ms,
            solar_noon: map_event(&snapshot.solar_noon),
            sunrise: map_event(&snapshot.sunrise),
            sunset: map_event(&snapshot.sunset),
            windows: snapshot.windows.iter().map(map_window).collect(),
        }
    })) {
        Ok(v) => v,
        Err(_) => internal_day(),
    }
}

fn sun_at_local(
    name: String,
    lat: f64,
    lon: f64,
    tz: String,
    date: String,
    minute_of_day: u16,
) -> FfiSunResult {
    match catch_unwind(AssertUnwindSafe(|| {
        let err = |e: CoreError| FfiSunResult {
            ok: false,
            error_kind: map_error_kind(e.kind),
            error_detail: map_error_detail(e.detail),
            error_message: e.message,
            azimuth_deg: 0.0,
            elevation_deg: 0.0,
            resolved: empty_resolved(),
        };
        let location = match make_location(&name, lat, lon, &tz) {
            Ok(l) => l,
            Err(e) => return err(e),
        };
        let parsed_date = match parse_date(&date) {
            Ok(d) => d,
            Err(e) => return err(e),
        };
        let (pos, resolved) = match sun_position_at_local(&location, parsed_date, minute_of_day) {
            Ok(v) => v,
            Err(e) => return err(e),
        };
        FfiSunResult {
            ok: true,
            error_kind: ErrorKind::InvalidInput,
            error_detail: ErrorDetail::Generic,
            error_message: String::new(),
            azimuth_deg: pos.azimuth_deg,
            elevation_deg: pos.elevation_deg,
            resolved: map_resolved(resolved),
        }
    })) {
        Ok(v) => v,
        Err(_) => FfiSunResult {
            ok: false,
            error_kind: ErrorKind::Internal,
            error_detail: ErrorDetail::Generic,
            error_message: "rust panic caught at FFI boundary".into(),
            azimuth_deg: 0.0,
            elevation_deg: 0.0,
            resolved: empty_resolved(),
        },
    }
}

fn sun_at_instant(name: String, lat: f64, lon: f64, tz: String, epoch_ms: i64) -> FfiSunResult {
    match catch_unwind(AssertUnwindSafe(|| {
        let err = |e: CoreError| FfiSunResult {
            ok: false,
            error_kind: map_error_kind(e.kind),
            error_detail: map_error_detail(e.detail),
            error_message: e.message,
            azimuth_deg: 0.0,
            elevation_deg: 0.0,
            resolved: empty_resolved(),
        };
        let location = match make_location(&name, lat, lon, &tz) {
            Ok(l) => l,
            Err(e) => return err(e),
        };
        let resolved = match resolve_explicit_instant(&location.tz, epoch_ms) {
            Ok(r) => r,
            Err(e) => return err(e),
        };
        let pos = match sun_position(&location, resolved.instant_utc_ms) {
            Ok(p) => p,
            Err(e) => return err(e),
        };
        FfiSunResult {
            ok: true,
            error_kind: ErrorKind::InvalidInput,
            error_detail: ErrorDetail::Generic,
            error_message: String::new(),
            azimuth_deg: pos.azimuth_deg,
            elevation_deg: pos.elevation_deg,
            resolved: map_resolved(resolved),
        }
    })) {
        Ok(v) => v,
        Err(_) => FfiSunResult {
            ok: false,
            error_kind: ErrorKind::Internal,
            error_detail: ErrorDetail::Generic,
            error_message: "rust panic caught at FFI boundary".into(),
            azimuth_deg: 0.0,
            elevation_deg: 0.0,
            resolved: empty_resolved(),
        },
    }
}

fn local_now(tz: String, epoch_ms: i64) -> FfiTimeResult {
    match catch_unwind(AssertUnwindSafe(|| {
        let err = |e: CoreError| FfiTimeResult {
            ok: false,
            error_kind: map_error_kind(e.kind),
            error_detail: map_error_detail(e.detail),
            error_message: e.message,
            time: empty_resolved(),
        };
        let resolved = match resolve_explicit_instant(&tz, epoch_ms) {
            Ok(r) => r,
            Err(e) => return err(e),
        };
        FfiTimeResult {
            ok: true,
            error_kind: ErrorKind::InvalidInput,
            error_detail: ErrorDetail::Generic,
            error_message: String::new(),
            time: map_resolved(resolved),
        }
    })) {
        Ok(v) => v,
        Err(_) => FfiTimeResult {
            ok: false,
            error_kind: ErrorKind::Internal,
            error_detail: ErrorDetail::Generic,
            error_message: "rust panic caught at FFI boundary".into(),
            time: empty_resolved(),
        },
    }
}

fn search_cities(query: String) -> FfiSearchResult {
    match catch_unwind(AssertUnwindSafe(|| {
        let cities = core_search_cities(&query)
            .into_iter()
            .map(|c| {
                let has_state = c.state.is_some();
                FfiCity {
                    name: c.name,
                    lat: c.lat,
                    lon: c.lon,
                    tz: c.tz,
                    has_state,
                    state: c.state.unwrap_or_default(),
                    country: c.country,
                }
            })
            .collect();
        FfiSearchResult {
            ok: true,
            error_kind: ErrorKind::InvalidInput,
            error_detail: ErrorDetail::Generic,
            error_message: String::new(),
            cities,
        }
    })) {
        Ok(v) => v,
        Err(_) => FfiSearchResult {
            ok: false,
            error_kind: ErrorKind::Internal,
            error_detail: ErrorDetail::Generic,
            error_message: "rust panic caught at FFI boundary".into(),
            cities: Vec::new(),
        },
    }
}

fn validate_location(name: String, lat: f64, lon: f64, tz: String) -> FfiLocationResult {
    match catch_unwind(AssertUnwindSafe(|| {
        let err = |e: CoreError| FfiLocationResult {
            ok: false,
            error_kind: map_error_kind(e.kind),
            error_detail: map_error_detail(e.detail),
            error_message: e.message,
            name: String::new(),
            lat: 0.0,
            lon: 0.0,
            tz: String::new(),
        };
        match make_location(&name, lat, lon, &tz) {
            Ok(l) => FfiLocationResult {
                ok: true,
                error_kind: ErrorKind::InvalidInput,
                error_detail: ErrorDetail::Generic,
                error_message: String::new(),
                name: l.name,
                lat: l.lat,
                lon: l.lon,
                tz: l.tz,
            },
            Err(e) => err(e),
        }
    })) {
        Ok(v) => v,
        Err(_) => FfiLocationResult {
            ok: false,
            error_kind: ErrorKind::Internal,
            error_detail: ErrorDetail::Generic,
            error_message: "rust panic caught at FFI boundary".into(),
            name: String::new(),
            lat: 0.0,
            lon: 0.0,
            tz: String::new(),
        },
    }
}

fn to_core_locations(locations: Vec<FfiLocation>) -> Result<Vec<Location>, CoreError> {
    locations
        .into_iter()
        .map(|l| Location::new(&l.name, l.lat, l.lon, &l.tz))
        .collect()
}

fn from_core_locations(locations: Vec<Location>) -> Vec<FfiLocation> {
    locations
        .into_iter()
        .map(|l| FfiLocation {
            name: l.name,
            lat: l.lat,
            lon: l.lon,
            tz: l.tz,
        })
        .collect()
}

fn encode_saved_locations(locations: Vec<FfiLocation>) -> FfiJsonResult {
    match catch_unwind(AssertUnwindSafe(|| {
        let err = |e: CoreError| FfiJsonResult {
            ok: false,
            error_kind: map_error_kind(e.kind),
            error_detail: map_error_detail(e.detail),
            error_message: e.message,
            json: String::new(),
        };
        let core_locations = match to_core_locations(locations) {
            Ok(v) => v,
            Err(e) => return err(e),
        };
        match core_encode_saved_locations(&core_locations) {
            Ok(json) => FfiJsonResult {
                ok: true,
                error_kind: ErrorKind::InvalidInput,
                error_detail: ErrorDetail::Generic,
                error_message: String::new(),
                json,
            },
            Err(e) => err(e),
        }
    })) {
        Ok(v) => v,
        Err(_) => FfiJsonResult {
            ok: false,
            error_kind: ErrorKind::Internal,
            error_detail: ErrorDetail::Generic,
            error_message: "rust panic caught at FFI boundary".into(),
            json: String::new(),
        },
    }
}

fn decode_saved_locations(json: String) -> FfiLocationsResult {
    match catch_unwind(AssertUnwindSafe(|| {
        let err = |e: CoreError| FfiLocationsResult {
            ok: false,
            error_kind: map_error_kind(e.kind),
            error_detail: map_error_detail(e.detail),
            error_message: e.message,
            locations: Vec::new(),
        };
        match core_decode_saved_locations(&json) {
            Ok(v) => FfiLocationsResult {
                ok: true,
                error_kind: ErrorKind::InvalidInput,
                error_detail: ErrorDetail::Generic,
                error_message: String::new(),
                locations: from_core_locations(v),
            },
            Err(e) => err(e),
        }
    })) {
        Ok(v) => v,
        Err(_) => FfiLocationsResult {
            ok: false,
            error_kind: ErrorKind::Internal,
            error_detail: ErrorDetail::Generic,
            error_message: "rust panic caught at FFI boundary".into(),
            locations: Vec::new(),
        },
    }
}

fn decode_or_empty(json: &str) -> Result<Vec<Location>, CoreError> {
    if json.trim().is_empty() {
        Ok(Vec::new())
    } else {
        core_decode_saved_locations(json)
    }
}

fn saved_add(json: String, name: String, lat: f64, lon: f64, tz: String) -> FfiJsonResult {
    match catch_unwind(AssertUnwindSafe(|| {
        let err = |e: CoreError| FfiJsonResult {
            ok: false,
            error_kind: map_error_kind(e.kind),
            error_detail: map_error_detail(e.detail),
            error_message: e.message,
            json: String::new(),
        };
        let mut saved = match decode_or_empty(&json) {
            Ok(v) => v,
            Err(e) => return err(e),
        };
        let location = match make_location(&name, lat, lon, &tz) {
            Ok(l) => l,
            Err(e) => return err(e),
        };
        if let Err(e) = core_add_saved_location(&mut saved, &location) {
            return err(e);
        }
        match core_encode_saved_locations(&saved) {
            Ok(encoded) => FfiJsonResult {
                ok: true,
                error_kind: ErrorKind::InvalidInput,
                error_detail: ErrorDetail::Generic,
                error_message: String::new(),
                json: encoded,
            },
            Err(e) => err(e),
        }
    })) {
        Ok(v) => v,
        Err(_) => FfiJsonResult {
            ok: false,
            error_kind: ErrorKind::Internal,
            error_detail: ErrorDetail::Generic,
            error_message: "rust panic caught at FFI boundary".into(),
            json: String::new(),
        },
    }
}

fn saved_rename(json: String, index: u32, new_name: String) -> FfiJsonResult {
    match catch_unwind(AssertUnwindSafe(|| {
        let err = |e: CoreError| FfiJsonResult {
            ok: false,
            error_kind: map_error_kind(e.kind),
            error_detail: map_error_detail(e.detail),
            error_message: e.message,
            json: String::new(),
        };
        let mut saved = match decode_or_empty(&json) {
            Ok(v) => v,
            Err(e) => return err(e),
        };
        let idx = index as usize;
        let Some(old) = saved.get(idx).cloned() else {
            return err(CoreError::not_found(format!("saved location index: {idx}")));
        };
        let mut active = old;
        if let Err(e) = core_rename_saved_location(&mut saved, &mut active, idx, &new_name) {
            return err(e);
        }
        match core_encode_saved_locations(&saved) {
            Ok(encoded) => FfiJsonResult {
                ok: true,
                error_kind: ErrorKind::InvalidInput,
                error_detail: ErrorDetail::Generic,
                error_message: String::new(),
                json: encoded,
            },
            Err(e) => err(e),
        }
    })) {
        Ok(v) => v,
        Err(_) => FfiJsonResult {
            ok: false,
            error_kind: ErrorKind::Internal,
            error_detail: ErrorDetail::Generic,
            error_message: "rust panic caught at FFI boundary".into(),
            json: String::new(),
        },
    }
}

fn saved_delete(json: String, index: u32) -> FfiJsonResult {
    match catch_unwind(AssertUnwindSafe(|| {
        let err = |e: CoreError| FfiJsonResult {
            ok: false,
            error_kind: map_error_kind(e.kind),
            error_detail: map_error_detail(e.detail),
            error_message: e.message,
            json: String::new(),
        };
        let mut saved = match decode_or_empty(&json) {
            Ok(v) => v,
            Err(e) => return err(e),
        };
        if let Err(e) = core_delete_saved_location(&mut saved, index as usize) {
            return err(e);
        }
        if let Err(e) = core_validate_saved_locations(&saved) {
            return err(e);
        }
        match core_encode_saved_locations(&saved) {
            Ok(encoded) => FfiJsonResult {
                ok: true,
                error_kind: ErrorKind::InvalidInput,
                error_detail: ErrorDetail::Generic,
                error_message: String::new(),
                json: encoded,
            },
            Err(e) => err(e),
        }
    })) {
        Ok(v) => v,
        Err(_) => FfiJsonResult {
            ok: false,
            error_kind: ErrorKind::Internal,
            error_detail: ErrorDetail::Generic,
            error_message: "rust panic caught at FFI boundary".into(),
            json: String::new(),
        },
    }
}

fn declination(lat: f64, lon: f64, epoch_ms: i64) -> FfiDeclinationResult {
    match catch_unwind(AssertUnwindSafe(|| {
        let err = |e: CoreError| FfiDeclinationResult {
            ok: false,
            error_kind: map_error_kind(e.kind),
            error_detail: map_error_detail(e.detail),
            error_message: e.message,
            declination_deg: 0.0,
            horizontal_intensity_nt: 0.0,
            caution: false,
        };
        match magnetic_declination(lat, lon, epoch_ms) {
            Ok(v) => FfiDeclinationResult {
                ok: true,
                error_kind: ErrorKind::InvalidInput,
                error_detail: ErrorDetail::Generic,
                error_message: String::new(),
                declination_deg: v.declination_deg,
                horizontal_intensity_nt: v.horizontal_intensity_nt,
                caution: v.caution,
            },
            Err(e) => err(e),
        }
    })) {
        Ok(v) => v,
        Err(_) => FfiDeclinationResult {
            ok: false,
            error_kind: ErrorKind::Internal,
            error_detail: ErrorDetail::Generic,
            error_message: "rust panic caught at FFI boundary".into(),
            declination_deg: 0.0,
            horizontal_intensity_nt: 0.0,
            caution: false,
        },
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn bridge_success_and_errors() {
        let day = compute_day(
            "Berlin".into(),
            52.52,
            13.405,
            "Europe/Berlin".into(),
            "2026-06-21".into(),
        );
        assert!(day.ok, "{}", day.error_message);
        assert_eq!(day.windows.len(), 4);
        assert!(day.sunrise.available);
        assert!(day.sunrise.azimuth_deg > 40.0);

        let bad = compute_day("X".into(), 91.0, 0.0, "UTC".into(), "2026-06-21".into());
        assert!(!bad.ok);
        assert!(bad.error_kind == ErrorKind::InvalidInput);
        assert!(bad.error_detail == ErrorDetail::InvalidCoordinates);

        let skipped = compute_day(
            "Apia".into(),
            -13.8333,
            -171.7667,
            "Pacific/Apia".into(),
            "2011-12-30".into(),
        );
        assert!(!skipped.ok);
        assert!(skipped.error_kind == ErrorKind::SkippedDate);
        assert!(skipped.error_detail == ErrorDetail::SkippedDate);

        let sun = sun_at_local(
            "Berlin".into(),
            52.52,
            13.405,
            "Europe/Berlin".into(),
            "2026-10-25".into(),
            150,
        );
        assert!(sun.ok);
        assert!(sun.resolved.kind == TimeResolutionKind::AmbiguousEarliest);
        assert!((0.0..360.0).contains(&sun.azimuth_deg));

        let now = local_now("Europe/Berlin".into(), 1_792_888_200_000);
        assert!(now.ok);
        assert_eq!(now.time.requested_local, "2026-10-25T02:30:00");
        assert_eq!(now.time.offset_seconds, 7200);
        assert!(now.time.occurrence == LocalOccurrence::AmbiguousFirst);
        let second = local_now("Europe/Berlin".into(), 1_792_891_800_000);
        assert!(second.ok);
        assert_eq!(second.time.offset_seconds, 3600);
        assert!(second.time.occurrence == LocalOccurrence::AmbiguousSecond);
        let ordinary = local_now("Europe/Berlin".into(), 1_782_028_800_000);
        assert!(ordinary.ok);
        assert!(ordinary.time.occurrence == LocalOccurrence::Unique);

        let search = search_cities("Portland".into());
        assert!(search.ok);
        assert!(search.cities.len() >= 2);
        assert!(search.cities.iter().any(|c| c.has_state && c.state == "OR"));

        let valid = validate_location("  Berlin ".into(), 52.52, 13.405, "Europe/Berlin".into());
        assert!(valid.ok);
        assert_eq!(valid.name, "Berlin");

        let invalid = validate_location("X".into(), 0.0, 0.0, "Bad/Zone".into());
        assert!(!invalid.ok);
        assert!(invalid.error_kind == ErrorKind::InvalidTimezone);

        let decl = declination(80.0, 0.0, 1_735_689_600_000);
        assert!(decl.ok, "{}", decl.error_message);
        assert!((decl.declination_deg - 1.28).abs() <= 0.05);
        assert!(!decl.caution);
        let caution = declination(82.0, 87.0, 1_735_689_600_000);
        assert!(caution.ok && caution.caution);
        let unavailable = declination(52.52, 13.405, 1_893_456_000_000);
        assert!(!unavailable.ok && unavailable.error_kind == ErrorKind::Unavailable);
    }

    #[test]
    fn saved_json_helpers_roundtrip_and_reject_corrupt_data() {
        let added = saved_add(
            String::new(),
            "Berlin".into(),
            52.52,
            13.405,
            "Europe/Berlin".into(),
        );
        assert!(added.ok);
        let added2 = saved_add(
            added.json.clone(),
            "Tallinn".into(),
            59.437,
            24.7536,
            "Europe/Tallinn".into(),
        );
        assert!(added2.ok);
        let decoded = decode_saved_locations(added2.json.clone());
        assert!(decoded.ok);
        assert_eq!(decoded.locations.len(), 2);
        let renamed = saved_rename(added2.json, 1, "Tartu".into());
        assert!(renamed.ok);
        let renamed_locations = decode_saved_locations(renamed.json.clone());
        assert_eq!(renamed_locations.locations[1].name, "Tartu");
        let deleted = saved_delete(renamed.json, 0);
        assert!(deleted.ok);
        let deleted_locations = decode_saved_locations(deleted.json);
        assert_eq!(deleted_locations.locations.len(), 1);
        assert_eq!(deleted_locations.locations[0].name, "Tartu");

        let corrupt = saved_add("not json".into(), "X".into(), 0.0, 0.0, "UTC".into());
        assert!(!corrupt.ok);
        assert!(corrupt.error_kind == ErrorKind::InvalidSavedData);
        assert!(corrupt.error_detail == ErrorDetail::CorruptSavedData);
        let empty_name = saved_add(String::new(), " ".into(), 0.0, 0.0, "UTC".into());
        assert!(!empty_name.ok);
        assert!(empty_name.error_kind == ErrorKind::InvalidInput);
        assert!(empty_name.error_detail == ErrorDetail::EmptyName);
        let dup = saved_add(added.json, "berlin".into(), 0.0, 0.0, "UTC".into());
        assert!(!dup.ok);
        assert!(dup.error_kind == ErrorKind::InvalidInput);
        assert!(dup.error_detail == ErrorDetail::DuplicateName);
    }
}
