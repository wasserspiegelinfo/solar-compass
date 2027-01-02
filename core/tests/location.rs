use solar_core::*;

#[test]
fn location_validation_trims_names_and_rejects_bad_values() {
    let loc = Location::new("  Berlin  ", 52.52, 13.405, " Europe/Berlin ").unwrap();
    assert_eq!(loc.name, "Berlin");
    assert_eq!(loc.tz, "Europe/Berlin");

    let err = Location::new("", 0.0, 0.0, "UTC").unwrap_err();
    assert_eq!(err.kind, ErrorKind::InvalidInput);
    assert_eq!(err.detail, ErrorDetail::EmptyName);
    let err = Location::new("X", 95.0, 0.0, "UTC").unwrap_err();
    assert_eq!(err.kind, ErrorKind::InvalidInput);
    assert_eq!(err.detail, ErrorDetail::InvalidCoordinates);
    assert_eq!(
        Location::new("X", 0.0, 0.0, "Not/AZone").unwrap_err().kind,
        ErrorKind::InvalidTimezone
    );
    assert_eq!(
        Location::new("X", 0.0, 0.0, "").unwrap_err().kind,
        ErrorKind::InvalidTimezone
    );
    assert_eq!(
        Location::new("X", 0.0, 0.0, "Factory").unwrap_err().kind,
        ErrorKind::InvalidTimezone
    );
    let err = Location::new("X", f64::NAN, 0.0, "UTC").unwrap_err();
    assert_eq!(err.kind, ErrorKind::InvalidInput);
    assert_eq!(err.detail, ErrorDetail::InvalidCoordinates);
    assert!(Location::new("X", 0.0, 0.0, "UTC").is_ok());
    assert!(Location::new("X", 0.0, 0.0, "Etc/UTC").is_ok());
}

#[test]
fn saved_locations_validate_uniqueness_rename_active_and_delete() {
    let berlin = Location::new("Berlin", 52.52, 13.405, "Europe/Berlin").unwrap();
    let tallinn = Location::new("Tallinn", 59.437, 24.7536, "Europe/Tallinn").unwrap();
    let mut saved = vec![berlin.clone()];
    let mut active = berlin.clone();

    let index = add_saved_location(&mut saved, &tallinn).unwrap();
    assert_eq!(index, 1);
    assert_eq!(saved.len(), 2);

    // Duplicate (case-insensitive, trimmed) rejected without changing list.
    let dup = Location::new(" tallinn ", 10.0, 10.0, "UTC").unwrap();
    let err = add_saved_location(&mut saved, &dup).unwrap_err();
    assert_eq!(err.kind, ErrorKind::InvalidInput);
    assert_eq!(err.detail, ErrorDetail::DuplicateName);
    assert_eq!(saved.len(), 2);

    // Rename active saved location updates both list and active display name.
    rename_saved_location(&mut saved, &mut active, 0, "  Home  ").unwrap();
    assert_eq!(saved[0].name, "Home");
    assert_eq!(active.name, "Home");

    // Rename to an existing name rejected.
    let err = rename_saved_location(&mut saved, &mut active, 0, "Tallinn").unwrap_err();
    assert_eq!(err.kind, ErrorKind::InvalidInput);
    assert_eq!(err.detail, ErrorDetail::DuplicateName);
    let err = rename_saved_location(&mut saved, &mut active, 0, " ").unwrap_err();
    assert_eq!(err.kind, ErrorKind::InvalidInput);
    assert_eq!(err.detail, ErrorDetail::EmptyName);
    assert_eq!(saved[0].name, "Home");

    // Delete non-active and active saved location; active remains valid.
    let deleted = delete_saved_location(&mut saved, 1).unwrap();
    assert_eq!(deleted.name, "Tallinn");
    assert_eq!(saved.len(), 1);
    let deleted = delete_saved_location(&mut saved, 0).unwrap();
    assert_eq!(deleted.name, "Home");
    assert!(saved.is_empty());
    assert_eq!(active.name, "Home");
    assert_eq!(active.lat, berlin.lat);
    assert_eq!(
        delete_saved_location(&mut saved, 0).unwrap_err().kind,
        ErrorKind::NotFound
    );
}

#[test]
fn saved_json_roundtrips_and_rejects_corrupt_payloads_as_a_whole() {
    let saved = vec![
        Location::new("Berlin", 52.52, 13.405, "Europe/Berlin").unwrap(),
        Location::new("Tallinn", 59.437, 24.7536, "Europe/Tallinn").unwrap(),
    ];
    let json = encode_saved_locations(&saved).unwrap();
    assert!(json.contains("\"version\":1"));
    let decoded = decode_saved_locations(&json).unwrap();
    assert_eq!(decoded, saved);
    let err = decode_saved_locations("{}").unwrap_err();
    assert_eq!(err.kind, ErrorKind::InvalidSavedData);
    assert_eq!(err.detail, ErrorDetail::CorruptSavedData);
    let err = decode_saved_locations("not json").unwrap_err();
    assert_eq!(err.kind, ErrorKind::InvalidSavedData);
    assert_eq!(err.detail, ErrorDetail::CorruptSavedData);

    let bad_version = r#"{"version":2,"locations":[]}"#;
    let err = decode_saved_locations(bad_version).unwrap_err();
    assert_eq!(err.kind, ErrorKind::InvalidSavedData);
    assert_eq!(err.detail, ErrorDetail::CorruptSavedData);

    let bad_coord = r#"{"version":1,"locations":[{"name":"X","lat":99,"lon":0,"tz":"UTC"}]}"#;
    let err = decode_saved_locations(bad_coord).unwrap_err();
    assert_eq!(err.kind, ErrorKind::InvalidSavedData);
    assert_eq!(err.detail, ErrorDetail::InvalidCoordinates);

    let bad_tz = r#"{"version":1,"locations":[{"name":"X","lat":0,"lon":0,"tz":"Bad/Zone"}]}"#;
    assert_eq!(
        decode_saved_locations(bad_tz).unwrap_err().kind,
        ErrorKind::InvalidSavedData
    );

    let empty_name = r#"{"version":1,"locations":[{"name":" ","lat":0,"lon":0,"tz":"UTC"}]}"#;
    let err = decode_saved_locations(empty_name).unwrap_err();
    assert_eq!(err.kind, ErrorKind::InvalidSavedData);
    assert_eq!(err.detail, ErrorDetail::EmptyName);

    let duplicates = r#"{"version":1,"locations":[{"name":"A","lat":0,"lon":0,"tz":"UTC"},{"name":"a","lat":1,"lon":1,"tz":"UTC"}]}"#;
    let err = decode_saved_locations(duplicates).unwrap_err();
    assert_eq!(err.kind, ErrorKind::InvalidSavedData);
    assert_eq!(err.detail, ErrorDetail::DuplicateName);

    let mut dup = saved.clone();
    dup.push(Location::new("berlin", 1.0, 1.0, "UTC").unwrap());
    assert_eq!(
        encode_saved_locations(&dup).unwrap_err().kind,
        ErrorKind::InvalidSavedData
    );

    // No partial data on failure: invalid payload does not return valid neighbors.
    let one_bad = r#"{"version":1,"locations":[{"name":"Good","lat":0,"lon":0,"tz":"UTC"},{"name":"Bad","lat":999,"lon":0,"tz":"UTC"}]}"#;
    assert!(decode_saved_locations(one_bad).is_err());
}

#[test]
fn offline_city_search_is_case_folded_deterministic_and_context_rich() {
    let berlin = search_cities("Berlin");
    assert!(!berlin.is_empty());
    assert_eq!(berlin[0].name, "Berlin");
    assert_eq!(berlin[0].country, "DE");

    let tallinn = search_cities("  tallinn ");
    assert_eq!(tallinn[0].name, "Tallinn");
    assert_eq!(tallinn[0].tz, "Europe/Tallinn");

    let portlands = search_cities("Portland");
    assert!(portlands.len() >= 2);
    let contexts: Vec<(String, Option<String>, String)> = portlands
        .iter()
        .map(|c| (c.name.clone(), c.state.clone(), c.country.clone()))
        .collect();
    assert!(contexts.contains(&("Portland".into(), Some("OR".into()), "US".into())));
    assert!(contexts
        .iter()
        .any(|(_, state, country)| state.is_some() && country == "US"));

    let portland_or = search_cities("Portland, OR");
    assert!(portland_or.iter().all(|c| c.name == "Portland"));
    assert!(portland_or.iter().any(|c| c.state.as_deref() == Some("OR")));

    // Case folding only; no accent folding.
    assert!(search_cities("Zürich").iter().any(|c| c.name == "Zürich"));
    assert!(search_cities("zürich").iter().any(|c| c.name == "Zürich"));
    assert!(search_cities("Zurich").is_empty());

    assert!(search_cities("").is_empty());
    assert!(search_cities("   ").is_empty());
    assert!(search_cities("NoSuchCityNameXYZ").is_empty());

    // Deterministic repeated calls.
    assert_eq!(search_cities("Portland"), search_cities("Portland"));
}

#[test]
fn city_results_convert_to_valid_locations() {
    let city = search_cities("Tallinn").into_iter().next().unwrap();
    let loc = city.to_location().unwrap();
    assert_eq!(loc.name, "Tallinn");
    assert_eq!(loc.tz, "Europe/Tallinn");
    assert!((loc.lat - 59.437).abs() < 0.01);
}
