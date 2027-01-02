//! Platform-neutral solar astronomy and location core for Solar Compass.
//!
//! All calculations are offline. Elevation is geometric (unrefracted); azimuths
//! are degrees clockwise from True North in `[0, 360)`.

pub mod astronomy;
pub mod declination;
pub mod error;
pub mod location;
pub mod time;
pub mod vendor;

pub use astronomy::{
    compute_day, sun_position, sun_position_at_local, AvailabilityReason, DaySnapshot, EventTime,
    SunPosition, Window, WindowBoundary, WindowId, ELEV_EPS_DEG, MIN_WINDOW_MS,
};
pub use declination::{magnetic_declination, MagneticDeclination};
pub use error::{CoreError, CoreResult, ErrorDetail, ErrorKind};
pub use location::{
    add_saved_location, decode_saved_locations, delete_saved_location, encode_saved_locations,
    rename_saved_location, search_cities, validate_saved_locations, City, Location,
};
pub use time::{
    local_day_bounds, local_minute_of_day, parse_date, parse_tz, resolve_explicit_instant,
    resolve_local_minute, LocalOccurrence, ResolvedTime, TimeResolutionKind,
};
