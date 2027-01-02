//! Sailfish cxx FFI bridge for solar-core.
//! All entry points are non-throwing value DTOs and wrap panics.

use std::panic::{catch_unwind, AssertUnwindSafe};

use chrono::NaiveDate;
use solar_core::{
    add_saved_location as core_add_saved_location, compute_day as core_compute_day,
    compute_day_dial, decode_saved_locations as core_decode_saved_locations,
    delete_saved_location as core_delete_saved_location,
    encode_saved_locations as core_encode_saved_locations, local_minute_of_day,
    magnetic_declination, order_schedule_events as core_order_schedule_events, parse_date,
    rename_saved_location as core_rename_saved_location, resolve_explicit_instant,
    search_cities as core_search_cities, select_relative_status as core_select_relative_status,
    sun_position, sun_position_at_local, validate_saved_locations as core_validate_saved_locations,
    AvailabilityReason as CoreAvailabilityReason, CoreError, DayArc as CoreDayArc,
    DeclinationState as CoreDeclinationState, DialEventInput as CoreDialEventInput,
    DialWindowInput as CoreDialWindowInput, ErrorDetail as CoreErrorDetail,
    ErrorKind as CoreErrorKind, EventTime as CoreEventTime, LocalOccurrence as CoreLocalOccurrence,
    Location, RelativeBoundaryKind as CoreRelativeBoundaryKind,
    RelativeEventInput as CoreRelativeEventInput, RelativeStatusKind as CoreRelativeStatusKind,
    RelativeUnavailableReason as CoreRelativeUnavailableReason,
    RelativeWindowInput as CoreRelativeWindowInput,
    ScheduleEventOrderInput as CoreScheduleEventOrderInput,
    TimeResolutionKind as CoreTimeResolutionKind, Window as CoreWindow, WindowId as CoreWindowId,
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

    enum DayArcKind {
        None,
        Full,
        Arc,
    }

    enum DeclinationState {
        Unavailable,
        NearZero,
        East,
        West,
    }

    enum FfiRelativeStatusKind {
        Loading,
        Current,
        Upcoming,
        Past,
        Unavailable,
    }

    enum FfiRelativeBoundaryKind {
        Sunrise,
        Sunset,
        SolarNoon,
        WindowStart,
        WindowEnd,
    }

    enum FfiRelativeUnavailableReason {
        None,
        PolarDay,
        PolarNight,
        CrossesMidnight,
        NoEvents,
        SkippedDate,
        ScheduleError,
    }

    struct FfiResolvedTime {
        requested_local: String,
        resolved_local: String,
        instant_utc_ms: i64,
        offset_seconds: i32,
        kind: TimeResolutionKind,
        occurrence: LocalOccurrence,
        local_minute_of_day: u16,
    }

    struct FfiBoundary {
        instant_utc_ms: i64,
        local_datetime: String,
        offset_seconds: i32,
        azimuth_deg: f64,
        local_minute_of_day: u16,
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
        local_minute_of_day: u16,
    }

    struct FfiDayArc {
        kind: DayArcKind,
        start_azimuth_deg: f64,
        sweep_deg: f64,
    }

    struct FfiDialWedge {
        id: WindowId,
        valid: bool,
        start_azimuth_deg: f64,
        delta_deg: f64,
    }

    struct FfiDayDialGeometry {
        day_arc: FfiDayArc,
        wedges: Vec<FfiDialWedge>,
    }

    struct FfiRoundedDecimal {
        units: i64,
        places: u32,
        negative: bool,
    }

    struct FfiSignedDegreesDisplay {
        value: FfiRoundedDecimal,
        leading_plus: bool,
    }

    struct FfiCoordinatesDisplay {
        lat: FfiRoundedDecimal,
        lon: FfiRoundedDecimal,
    }

    struct FfiDeclinationDisplay {
        state: DeclinationState,
        magnitude: FfiRoundedDecimal,
    }

    struct FfiRelativeEvent {
        available: bool,
        has_time: bool,
        has_reason: bool,
        reason: AvailabilityReason,
        epoch_ms: i64,
    }

    struct FfiRelativeWindow {
        id: WindowId,
        available: bool,
        has_start: bool,
        has_end: bool,
        has_reason: bool,
        reason: AvailabilityReason,
        start_epoch_ms: i64,
        end_epoch_ms: i64,
    }

    struct FfiRelativeStatusSelection {
        kind: FfiRelativeStatusKind,
        boundary_kind: FfiRelativeBoundaryKind,
        has_window_id: bool,
        window_id: WindowId,
        boundary_epoch_ms: i64,
        hours: i32,
        minutes: i32,
        less_than_minute: bool,
        just_now: bool,
        reason: FfiRelativeUnavailableReason,
    }

    struct FfiScheduleEventOrderInput {
        has_time: bool,
        epoch_ms: i64,
        canonical_rank: i32,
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
        dial: FfiDayDialGeometry,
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
        fn dial_day_arc_contains(arc: FfiDayArc, azimuth_deg: f64) -> bool;
        fn normalize_azimuth(deg: f64) -> f64;
        fn needle_heading_deg(rotation_deg: f64) -> u16;
        fn format_degrees(value: f64) -> FfiRoundedDecimal;
        fn format_signed_degrees(value: f64) -> FfiSignedDegreesDisplay;
        fn format_coordinates(lat: f64, lon: f64) -> FfiCoordinatesDisplay;
        fn format_declination(declination_deg: f64, available: bool) -> FfiDeclinationDisplay;
        fn format_utc_offset(offset_seconds: i32) -> String;
        fn clamp_minute_of_day(minute: i32) -> u16;
        fn select_relative_status(
            selected_epoch_ms: i64,
            sunrise: FfiRelativeEvent,
            sunset: FfiRelativeEvent,
            solar_noon: FfiRelativeEvent,
            windows: Vec<FfiRelativeWindow>,
        ) -> FfiRelativeStatusSelection;
        fn order_schedule_events(events: Vec<FfiScheduleEventOrderInput>) -> Vec<u32>;
        fn error_kind_token(kind: ErrorKind) -> String;
        fn error_detail_token(detail: ErrorDetail) -> String;
        fn availability_reason_token(reason: AvailabilityReason) -> String;
        fn time_resolution_kind_token(kind: TimeResolutionKind) -> String;
        fn local_occurrence_token(occurrence: LocalOccurrence) -> String;
        fn window_id_token(id: WindowId) -> String;
        fn declination_state_token(state: DeclinationState) -> String;
        fn relative_status_kind_token(kind: FfiRelativeStatusKind) -> String;
        fn relative_boundary_kind_token(kind: FfiRelativeBoundaryKind) -> String;
        fn relative_unavailable_reason_token(reason: FfiRelativeUnavailableReason) -> String;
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

fn core_window_id(id: WindowId) -> CoreWindowId {
    match id {
        WindowId::MorningBlue => CoreWindowId::MorningBlue,
        WindowId::MorningGolden => CoreWindowId::MorningGolden,
        WindowId::EveningGolden => CoreWindowId::EveningGolden,
        WindowId::EveningBlue => CoreWindowId::EveningBlue,
        _ => CoreWindowId::MorningBlue,
    }
}

fn core_reason(reason: AvailabilityReason) -> CoreAvailabilityReason {
    match reason {
        AvailabilityReason::AlwaysAbove => CoreAvailabilityReason::AlwaysAbove,
        AvailabilityReason::AlwaysBelow => CoreAvailabilityReason::AlwaysBelow,
        AvailabilityReason::NotCrossed => CoreAvailabilityReason::NotCrossed,
        AvailabilityReason::Tangent => CoreAvailabilityReason::Tangent,
        AvailabilityReason::CrossesMidnight => CoreAvailabilityReason::CrossesMidnight,
        AvailabilityReason::NoDailyExtremum => CoreAvailabilityReason::NoDailyExtremum,
        _ => CoreAvailabilityReason::NotCrossed,
    }
}

fn map_declination_state(state: CoreDeclinationState) -> DeclinationState {
    match state {
        CoreDeclinationState::Unavailable => DeclinationState::Unavailable,
        CoreDeclinationState::NearZero => DeclinationState::NearZero,
        CoreDeclinationState::East => DeclinationState::East,
        CoreDeclinationState::West => DeclinationState::West,
    }
}

fn map_day_arc(arc: CoreDayArc) -> FfiDayArc {
    match arc {
        CoreDayArc::None => FfiDayArc {
            kind: DayArcKind::None,
            start_azimuth_deg: 0.0,
            sweep_deg: 0.0,
        },
        CoreDayArc::Full => FfiDayArc {
            kind: DayArcKind::Full,
            start_azimuth_deg: 0.0,
            sweep_deg: 0.0,
        },
        CoreDayArc::Arc {
            start_azimuth_deg,
            sweep_deg,
        } => FfiDayArc {
            kind: DayArcKind::Arc,
            start_azimuth_deg,
            sweep_deg,
        },
    }
}

fn core_day_arc(arc: &FfiDayArc) -> CoreDayArc {
    match arc.kind {
        DayArcKind::None => CoreDayArc::None,
        DayArcKind::Full => CoreDayArc::Full,
        DayArcKind::Arc => CoreDayArc::Arc {
            start_azimuth_deg: arc.start_azimuth_deg,
            sweep_deg: arc.sweep_deg,
        },
        _ => CoreDayArc::None,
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
        local_minute_of_day: 0,
    }
}

fn empty_boundary() -> FfiBoundary {
    FfiBoundary {
        instant_utc_ms: 0,
        local_datetime: String::new(),
        offset_seconds: 0,
        azimuth_deg: 0.0,
        local_minute_of_day: 0,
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
        local_minute_of_day: 0,
    }
}

fn empty_dial() -> FfiDayDialGeometry {
    FfiDayDialGeometry {
        day_arc: FfiDayArc {
            kind: DayArcKind::None,
            start_azimuth_deg: 0.0,
            sweep_deg: 0.0,
        },
        wedges: Vec::new(),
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
        dial: empty_dial(),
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
        local_minute_of_day: local_minute_of_day(r.resolved_local),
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
        local_minute_of_day: event.local_datetime.map(local_minute_of_day).unwrap_or(0),
    }
}

fn map_boundary(b: &solar_core::WindowBoundary) -> FfiBoundary {
    FfiBoundary {
        instant_utc_ms: b.instant_utc_ms,
        local_datetime: datetime_string(b.local_datetime),
        offset_seconds: b.offset_seconds,
        azimuth_deg: b.azimuth_deg,
        local_minute_of_day: local_minute_of_day(b.local_datetime),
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

fn dial_event(event: &CoreEventTime) -> CoreDialEventInput {
    CoreDialEventInput {
        available: event.available,
        reason: event.reason,
        azimuth_deg: event.azimuth_deg,
    }
}

fn map_dial(snapshot: &solar_core::DaySnapshot) -> FfiDayDialGeometry {
    let windows: Vec<CoreDialWindowInput> = snapshot
        .windows
        .iter()
        .map(|w| CoreDialWindowInput {
            id: w.id,
            available: w.available,
            start_azimuth_deg: w.start.as_ref().map(|b| b.azimuth_deg),
            end_azimuth_deg: w.end.as_ref().map(|b| b.azimuth_deg),
        })
        .collect();
    let geometry = compute_day_dial(
        &dial_event(&snapshot.sunrise),
        &dial_event(&snapshot.sunset),
        &dial_event(&snapshot.solar_noon),
        &windows,
    );
    FfiDayDialGeometry {
        day_arc: map_day_arc(geometry.day_arc),
        wedges: geometry
            .wedges
            .into_iter()
            .map(|w| FfiDialWedge {
                id: map_window_id(w.id),
                valid: w.valid,
                start_azimuth_deg: w.start_azimuth_deg,
                delta_deg: w.delta_deg,
            })
            .collect(),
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
            dial: map_dial(&snapshot),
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

fn map_rounded(d: solar_core::RoundedDecimal) -> FfiRoundedDecimal {
    FfiRoundedDecimal {
        units: d.units,
        places: d.places as u32,
        negative: d.negative,
    }
}

fn dial_day_arc_contains(arc: FfiDayArc, azimuth_deg: f64) -> bool {
    catch_unwind(AssertUnwindSafe(|| {
        core_day_arc(&arc).contains_azimuth(azimuth_deg)
    }))
    .unwrap_or(false)
}

fn zero_rounded(places: u8) -> FfiRoundedDecimal {
    FfiRoundedDecimal {
        units: 0,
        places: places as u32,
        negative: false,
    }
}

fn normalize_azimuth(deg: f64) -> f64 {
    catch_unwind(AssertUnwindSafe(|| solar_core::normalize_azimuth_deg(deg))).unwrap_or(0.0)
}

fn needle_heading_deg(rotation_deg: f64) -> u16 {
    catch_unwind(AssertUnwindSafe(|| {
        solar_core::needle_heading_deg(rotation_deg)
    }))
    .unwrap_or(0)
}

fn format_degrees(value: f64) -> FfiRoundedDecimal {
    catch_unwind(AssertUnwindSafe(|| {
        map_rounded(solar_core::degrees_display(value))
    }))
    .unwrap_or_else(|_| zero_rounded(1))
}

fn format_signed_degrees(value: f64) -> FfiSignedDegreesDisplay {
    catch_unwind(AssertUnwindSafe(|| {
        let d = solar_core::signed_degrees_display(value);
        FfiSignedDegreesDisplay {
            value: map_rounded(d.value),
            leading_plus: d.leading_plus,
        }
    }))
    .unwrap_or(FfiSignedDegreesDisplay {
        value: zero_rounded(1),
        leading_plus: false,
    })
}

fn format_coordinates(lat: f64, lon: f64) -> FfiCoordinatesDisplay {
    catch_unwind(AssertUnwindSafe(|| {
        let d = solar_core::coordinates_display(lat, lon);
        FfiCoordinatesDisplay {
            lat: map_rounded(d.lat),
            lon: map_rounded(d.lon),
        }
    }))
    .unwrap_or(FfiCoordinatesDisplay {
        lat: zero_rounded(4),
        lon: zero_rounded(4),
    })
}

fn format_declination(declination_deg: f64, available: bool) -> FfiDeclinationDisplay {
    catch_unwind(AssertUnwindSafe(|| {
        let d = solar_core::declination_display(declination_deg, available);
        FfiDeclinationDisplay {
            state: map_declination_state(d.state),
            magnitude: map_rounded(d.magnitude),
        }
    }))
    .unwrap_or(FfiDeclinationDisplay {
        state: DeclinationState::Unavailable,
        magnitude: zero_rounded(1),
    })
}

fn format_utc_offset(offset_seconds: i32) -> String {
    catch_unwind(AssertUnwindSafe(|| {
        solar_core::utc_offset_text(offset_seconds)
    }))
    .unwrap_or_default()
}

fn clamp_minute_of_day(minute: i32) -> u16 {
    catch_unwind(AssertUnwindSafe(|| solar_core::clamp_minute_of_day(minute))).unwrap_or(0)
}

fn core_relative_event(event: &FfiRelativeEvent) -> CoreRelativeEventInput {
    CoreRelativeEventInput {
        available: event.available,
        has_time: event.has_time,
        epoch_ms: event.epoch_ms,
        reason: if event.has_reason {
            Some(core_reason(event.reason))
        } else {
            None
        },
    }
}

fn core_relative_window(window: &FfiRelativeWindow) -> CoreRelativeWindowInput {
    CoreRelativeWindowInput {
        id: core_window_id(window.id),
        available: window.available,
        has_start: window.has_start,
        has_end: window.has_end,
        start_epoch_ms: window.start_epoch_ms,
        end_epoch_ms: window.end_epoch_ms,
        reason: if window.has_reason {
            Some(core_reason(window.reason))
        } else {
            None
        },
    }
}

fn map_relative_status_kind(kind: CoreRelativeStatusKind) -> FfiRelativeStatusKind {
    match kind {
        CoreRelativeStatusKind::Loading => FfiRelativeStatusKind::Loading,
        CoreRelativeStatusKind::Current => FfiRelativeStatusKind::Current,
        CoreRelativeStatusKind::Upcoming => FfiRelativeStatusKind::Upcoming,
        CoreRelativeStatusKind::Past => FfiRelativeStatusKind::Past,
        CoreRelativeStatusKind::Unavailable => FfiRelativeStatusKind::Unavailable,
    }
}

fn map_relative_boundary_kind(kind: CoreRelativeBoundaryKind) -> FfiRelativeBoundaryKind {
    match kind {
        CoreRelativeBoundaryKind::Sunrise => FfiRelativeBoundaryKind::Sunrise,
        CoreRelativeBoundaryKind::Sunset => FfiRelativeBoundaryKind::Sunset,
        CoreRelativeBoundaryKind::SolarNoon => FfiRelativeBoundaryKind::SolarNoon,
        CoreRelativeBoundaryKind::WindowStart => FfiRelativeBoundaryKind::WindowStart,
        CoreRelativeBoundaryKind::WindowEnd => FfiRelativeBoundaryKind::WindowEnd,
    }
}

fn map_relative_unavailable_reason(
    reason: CoreRelativeUnavailableReason,
) -> FfiRelativeUnavailableReason {
    match reason {
        CoreRelativeUnavailableReason::None => FfiRelativeUnavailableReason::None,
        CoreRelativeUnavailableReason::PolarDay => FfiRelativeUnavailableReason::PolarDay,
        CoreRelativeUnavailableReason::PolarNight => FfiRelativeUnavailableReason::PolarNight,
        CoreRelativeUnavailableReason::CrossesMidnight => {
            FfiRelativeUnavailableReason::CrossesMidnight
        }
        CoreRelativeUnavailableReason::NoEvents => FfiRelativeUnavailableReason::NoEvents,
        CoreRelativeUnavailableReason::SkippedDate => FfiRelativeUnavailableReason::SkippedDate,
        CoreRelativeUnavailableReason::ScheduleError => FfiRelativeUnavailableReason::ScheduleError,
    }
}

fn unavailable_relative_selection() -> FfiRelativeStatusSelection {
    FfiRelativeStatusSelection {
        kind: FfiRelativeStatusKind::Unavailable,
        boundary_kind: FfiRelativeBoundaryKind::Sunrise,
        has_window_id: false,
        window_id: WindowId::MorningBlue,
        boundary_epoch_ms: 0,
        hours: 0,
        minutes: 0,
        less_than_minute: false,
        just_now: false,
        reason: FfiRelativeUnavailableReason::NoEvents,
    }
}

fn select_relative_status(
    selected_epoch_ms: i64,
    sunrise: FfiRelativeEvent,
    sunset: FfiRelativeEvent,
    solar_noon: FfiRelativeEvent,
    windows: Vec<FfiRelativeWindow>,
) -> FfiRelativeStatusSelection {
    match catch_unwind(AssertUnwindSafe(|| {
        let core_windows: Vec<CoreRelativeWindowInput> =
            windows.iter().map(core_relative_window).collect();
        let selection = core_select_relative_status(
            selected_epoch_ms,
            &core_relative_event(&sunrise),
            &core_relative_event(&sunset),
            &core_relative_event(&solar_noon),
            &core_windows,
        );
        FfiRelativeStatusSelection {
            kind: map_relative_status_kind(selection.kind),
            boundary_kind: map_relative_boundary_kind(selection.boundary_kind),
            has_window_id: selection.window_id.is_some(),
            window_id: map_window_id(selection.window_id.unwrap_or(CoreWindowId::MorningBlue)),
            boundary_epoch_ms: selection.boundary_epoch_ms,
            hours: selection.hours,
            minutes: selection.minutes,
            less_than_minute: selection.less_than_minute,
            just_now: selection.just_now,
            reason: map_relative_unavailable_reason(selection.reason),
        }
    })) {
        Ok(v) => v,
        Err(_) => unavailable_relative_selection(),
    }
}

fn order_schedule_events(events: Vec<FfiScheduleEventOrderInput>) -> Vec<u32> {
    catch_unwind(AssertUnwindSafe(|| {
        let inputs: Vec<CoreScheduleEventOrderInput> = events
            .iter()
            .map(|event| CoreScheduleEventOrderInput {
                has_time: event.has_time,
                epoch_ms: event.epoch_ms,
                canonical_rank: event.canonical_rank,
            })
            .collect();
        core_order_schedule_events(&inputs)
            .into_iter()
            .map(|index| u32::try_from(index).unwrap_or(u32::MAX))
            .collect()
    }))
    .unwrap_or_default()
}

fn core_error_kind(kind: ErrorKind) -> CoreErrorKind {
    match kind {
        ErrorKind::InvalidInput => CoreErrorKind::InvalidInput,
        ErrorKind::InvalidTimezone => CoreErrorKind::InvalidTimezone,
        ErrorKind::SkippedDate => CoreErrorKind::SkippedDate,
        ErrorKind::InvalidSavedData => CoreErrorKind::InvalidSavedData,
        ErrorKind::NotFound => CoreErrorKind::NotFound,
        ErrorKind::Internal => CoreErrorKind::Internal,
        ErrorKind::Unavailable => CoreErrorKind::Unavailable,
        _ => CoreErrorKind::Internal,
    }
}

fn core_error_detail(detail: ErrorDetail) -> CoreErrorDetail {
    match detail {
        ErrorDetail::Generic => CoreErrorDetail::Generic,
        ErrorDetail::EmptyName => CoreErrorDetail::EmptyName,
        ErrorDetail::DuplicateName => CoreErrorDetail::DuplicateName,
        ErrorDetail::InvalidCoordinates => CoreErrorDetail::InvalidCoordinates,
        ErrorDetail::InvalidDate => CoreErrorDetail::InvalidDate,
        ErrorDetail::SkippedDate => CoreErrorDetail::SkippedDate,
        ErrorDetail::CorruptSavedData => CoreErrorDetail::CorruptSavedData,
        _ => CoreErrorDetail::Generic,
    }
}

fn core_resolution_kind(kind: TimeResolutionKind) -> CoreTimeResolutionKind {
    match kind {
        TimeResolutionKind::Exact => CoreTimeResolutionKind::Exact,
        TimeResolutionKind::AmbiguousEarliest => CoreTimeResolutionKind::AmbiguousEarliest,
        TimeResolutionKind::GapShifted => CoreTimeResolutionKind::GapShifted,
        _ => CoreTimeResolutionKind::Exact,
    }
}

fn core_occurrence(occurrence: LocalOccurrence) -> CoreLocalOccurrence {
    match occurrence {
        LocalOccurrence::Unique => CoreLocalOccurrence::Unique,
        LocalOccurrence::AmbiguousFirst => CoreLocalOccurrence::AmbiguousFirst,
        LocalOccurrence::AmbiguousSecond => CoreLocalOccurrence::AmbiguousSecond,
        _ => CoreLocalOccurrence::Unique,
    }
}

fn core_declination_state(state: DeclinationState) -> CoreDeclinationState {
    match state {
        DeclinationState::Unavailable => CoreDeclinationState::Unavailable,
        DeclinationState::NearZero => CoreDeclinationState::NearZero,
        DeclinationState::East => CoreDeclinationState::East,
        DeclinationState::West => CoreDeclinationState::West,
        _ => CoreDeclinationState::Unavailable,
    }
}

fn core_relative_status_kind(kind: FfiRelativeStatusKind) -> CoreRelativeStatusKind {
    match kind {
        FfiRelativeStatusKind::Loading => CoreRelativeStatusKind::Loading,
        FfiRelativeStatusKind::Current => CoreRelativeStatusKind::Current,
        FfiRelativeStatusKind::Upcoming => CoreRelativeStatusKind::Upcoming,
        FfiRelativeStatusKind::Past => CoreRelativeStatusKind::Past,
        FfiRelativeStatusKind::Unavailable => CoreRelativeStatusKind::Unavailable,
        _ => CoreRelativeStatusKind::Unavailable,
    }
}

fn core_relative_boundary_kind(kind: FfiRelativeBoundaryKind) -> CoreRelativeBoundaryKind {
    match kind {
        FfiRelativeBoundaryKind::Sunrise => CoreRelativeBoundaryKind::Sunrise,
        FfiRelativeBoundaryKind::Sunset => CoreRelativeBoundaryKind::Sunset,
        FfiRelativeBoundaryKind::SolarNoon => CoreRelativeBoundaryKind::SolarNoon,
        FfiRelativeBoundaryKind::WindowStart => CoreRelativeBoundaryKind::WindowStart,
        FfiRelativeBoundaryKind::WindowEnd => CoreRelativeBoundaryKind::WindowEnd,
        _ => CoreRelativeBoundaryKind::Sunrise,
    }
}

fn core_relative_unavailable_reason(
    reason: FfiRelativeUnavailableReason,
) -> CoreRelativeUnavailableReason {
    match reason {
        FfiRelativeUnavailableReason::None => CoreRelativeUnavailableReason::None,
        FfiRelativeUnavailableReason::PolarDay => CoreRelativeUnavailableReason::PolarDay,
        FfiRelativeUnavailableReason::PolarNight => CoreRelativeUnavailableReason::PolarNight,
        FfiRelativeUnavailableReason::CrossesMidnight => {
            CoreRelativeUnavailableReason::CrossesMidnight
        }
        FfiRelativeUnavailableReason::NoEvents => CoreRelativeUnavailableReason::NoEvents,
        FfiRelativeUnavailableReason::SkippedDate => CoreRelativeUnavailableReason::SkippedDate,
        FfiRelativeUnavailableReason::ScheduleError => CoreRelativeUnavailableReason::ScheduleError,
        _ => CoreRelativeUnavailableReason::NoEvents,
    }
}

fn error_kind_token(kind: ErrorKind) -> String {
    core_error_kind(kind).as_str().to_string()
}

fn error_detail_token(detail: ErrorDetail) -> String {
    core_error_detail(detail).as_str().to_string()
}

fn availability_reason_token(reason: AvailabilityReason) -> String {
    core_reason(reason).as_str().to_string()
}

fn time_resolution_kind_token(kind: TimeResolutionKind) -> String {
    core_resolution_kind(kind).as_str().to_string()
}

fn local_occurrence_token(occurrence: LocalOccurrence) -> String {
    core_occurrence(occurrence).as_str().to_string()
}

fn window_id_token(id: WindowId) -> String {
    core_window_id(id).as_str().to_string()
}

fn declination_state_token(state: DeclinationState) -> String {
    core_declination_state(state).as_str().to_string()
}

fn relative_status_kind_token(kind: FfiRelativeStatusKind) -> String {
    core_relative_status_kind(kind).as_str().to_string()
}

fn relative_boundary_kind_token(kind: FfiRelativeBoundaryKind) -> String {
    core_relative_boundary_kind(kind).as_str().to_string()
}

fn relative_unavailable_reason_token(reason: FfiRelativeUnavailableReason) -> String {
    core_relative_unavailable_reason(reason)
        .as_str()
        .to_string()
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
