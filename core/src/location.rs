use std::sync::OnceLock;

use serde::{Deserialize, Serialize};

use crate::error::{CoreError, CoreResult, ErrorDetail};
use crate::time::parse_tz;

#[derive(Debug, Clone, PartialEq, Serialize, Deserialize)]
pub struct Location {
    pub name: String,
    pub lat: f64,
    pub lon: f64,
    pub tz: String,
}

impl Location {
    pub fn new(name: &str, lat: f64, lon: f64, tz: &str) -> CoreResult<Self> {
        let name = name.trim();
        if name.is_empty() {
            return Err(CoreError::invalid_input_detail(
                ErrorDetail::EmptyName,
                "location name must not be empty",
            ));
        }
        if !lat.is_finite() || !(-90.0..=90.0).contains(&lat) {
            return Err(CoreError::invalid_input_detail(
                ErrorDetail::InvalidCoordinates,
                format!("latitude out of range: {lat}"),
            ));
        }
        if !lon.is_finite() || !(-180.0..=180.0).contains(&lon) {
            return Err(CoreError::invalid_input_detail(
                ErrorDetail::InvalidCoordinates,
                format!("longitude out of range: {lon}"),
            ));
        }
        let tz_trimmed = tz.trim();
        parse_tz(tz_trimmed)?;
        Ok(Self {
            name: name.to_string(),
            lat,
            lon,
            tz: tz_trimmed.to_string(),
        })
    }

    pub fn validate(&self) -> CoreResult<()> {
        Location::new(&self.name, self.lat, self.lon, &self.tz).map(|_| ())
    }
}

fn same_name(a: &str, b: &str) -> bool {
    a.trim().to_lowercase() == b.trim().to_lowercase()
}

fn contains_duplicate_names(saved: &[Location]) -> Option<&Location> {
    for (i, loc) in saved.iter().enumerate() {
        if saved[..i]
            .iter()
            .any(|other| same_name(&other.name, &loc.name))
        {
            return Some(loc);
        }
    }
    None
}

pub fn validate_saved_locations(saved: &[Location]) -> CoreResult<()> {
    for loc in saved {
        loc.validate()?;
    }
    if let Some(dup) = contains_duplicate_names(saved) {
        return Err(CoreError::invalid_saved_data_detail(
            ErrorDetail::DuplicateName,
            format!("duplicate saved location name: {}", dup.name),
        ));
    }
    Ok(())
}

pub fn add_saved_location(saved: &mut Vec<Location>, location: &Location) -> CoreResult<usize> {
    let location = Location::new(&location.name, location.lat, location.lon, &location.tz)?;
    if saved
        .iter()
        .any(|existing| same_name(&existing.name, &location.name))
    {
        return Err(CoreError::invalid_input_detail(
            ErrorDetail::DuplicateName,
            format!("saved location name already exists: {}", location.name),
        ));
    }
    saved.push(location);
    Ok(saved.len() - 1)
}

fn same_place(a: &Location, b: &Location) -> bool {
    a.name == b.name && a.lat == b.lat && a.lon == b.lon && a.tz == b.tz
}

pub fn rename_saved_location(
    saved: &mut [Location],
    active: &mut Location,
    index: usize,
    new_name: &str,
) -> CoreResult<()> {
    let old = saved
        .get(index)
        .cloned()
        .ok_or_else(|| CoreError::not_found(format!("saved location index: {index}")))?;
    let canonical_name = new_name.trim();
    if canonical_name.is_empty() {
        return Err(CoreError::invalid_input_detail(
            ErrorDetail::EmptyName,
            "location name must not be empty",
        ));
    }
    if saved
        .iter()
        .enumerate()
        .any(|(i, loc)| i != index && same_name(&loc.name, canonical_name))
    {
        return Err(CoreError::invalid_input_detail(
            ErrorDetail::DuplicateName,
            format!("saved location name already exists: {canonical_name}"),
        ));
    }
    let renamed = Location::new(canonical_name, old.lat, old.lon, &old.tz)?;
    if same_place(active, &old) {
        active.name = renamed.name.clone();
    }
    saved[index] = renamed;
    Ok(())
}

pub fn delete_saved_location(saved: &mut Vec<Location>, index: usize) -> CoreResult<Location> {
    if index >= saved.len() {
        return Err(CoreError::not_found(format!(
            "saved location index: {index}"
        )));
    }
    Ok(saved.remove(index))
}

#[derive(Debug, Clone, Serialize, Deserialize)]
struct SavedPayload {
    version: u32,
    locations: Vec<Location>,
}

pub fn encode_saved_locations(saved: &[Location]) -> CoreResult<String> {
    validate_saved_locations(saved)?;
    serde_json::to_string(&SavedPayload {
        version: 1,
        locations: saved.to_vec(),
    })
    .map_err(|e| CoreError::internal(format!("encode saved locations: {e}")))
}

pub fn decode_saved_locations(json: &str) -> CoreResult<Vec<Location>> {
    let payload: SavedPayload = serde_json::from_str(json).map_err(|e| {
        CoreError::invalid_saved_data_detail(
            ErrorDetail::CorruptSavedData,
            format!("invalid saved locations JSON: {e}"),
        )
    })?;
    if payload.version != 1 {
        return Err(CoreError::invalid_saved_data_detail(
            ErrorDetail::CorruptSavedData,
            format!("unsupported saved locations version: {}", payload.version),
        ));
    }
    validate_saved_locations(&payload.locations)
        .map_err(|e| CoreError::invalid_saved_data_detail(e.detail, e.message))?;
    Ok(payload.locations)
}

#[derive(Debug, Clone, PartialEq, Serialize, Deserialize)]
pub struct City {
    pub name: String,
    pub lat: f64,
    pub lon: f64,
    pub tz: String,
    pub state: Option<String>,
    pub country: String,
}

static CITIES: OnceLock<Vec<City>> = OnceLock::new();

fn cities() -> &'static Vec<City> {
    CITIES.get_or_init(|| {
        serde_json::from_str(include_str!("../data/urban_areas.json"))
            .expect("embedded city database must be valid JSON")
    })
}

impl City {
    fn formatted_lower(&self) -> String {
        match &self.state {
            Some(state) => format!(
                "{}, {}, {}",
                self.name.to_lowercase(),
                state.to_lowercase(),
                self.country.to_lowercase()
            ),
            None => format!(
                "{}, {}",
                self.name.to_lowercase(),
                self.country.to_lowercase()
            ),
        }
    }

    pub fn to_location(&self) -> CoreResult<Location> {
        Location::new(&self.name, self.lat, self.lon, &self.tz)
    }
}

/// Offline deterministic city search: case folding only, no accent folding.
pub fn search_cities(query: &str) -> Vec<City> {
    let q = query.trim().to_lowercase();
    if q.is_empty() {
        return Vec::new();
    }

    let mut matches: Vec<(u8, String, String, String, City)> = Vec::new();
    for city in cities() {
        let name_lower = city.name.to_lowercase();
        let country_lower = city.country.to_lowercase();
        let state_lower = city.state.as_deref().unwrap_or("").to_lowercase();
        let formatted = city.formatted_lower();
        if !(formatted.contains(&q)
            || name_lower.contains(&q)
            || state_lower.contains(&q)
            || country_lower.contains(&q))
        {
            continue;
        }
        let score = if name_lower == q {
            0
        } else if name_lower.starts_with(&q) {
            1
        } else if formatted.starts_with(&q) {
            2
        } else {
            3
        };
        matches.push((score, name_lower, country_lower, state_lower, city.clone()));
    }

    matches.sort_by(|a, b| (a.0, &a.1, &a.2, &a.3).cmp(&(b.0, &b.1, &b.2, &b.3)));
    matches.into_iter().map(|(_, _, _, _, city)| city).collect()
}
