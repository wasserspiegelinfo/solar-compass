<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1">
<context>
    <name>AboutPage</name>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="18"/>
        <source>About</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="19"/>
        <source>Offline sun position and photographic light planner</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="28"/>
        <source>Solar Compass shows the sun&apos;s azimuth and elevation, sunrise and sunset times and bearings, and morning/evening blue and golden hour windows for a chosen place and local time. All calculations run offline and azimuths are relative to True North.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="45"/>
        <source>Offline limits</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="54"/>
        <source>City search covers an embedded gazetteer of about 570 major cities. Matching uses case folding only, without accent folding, so names such as Zürich or São Paulo require accents as written. GPS and saved locations cover any place.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="58"/>
        <location filename="../qml/pages/AboutPage.qml" line="67"/>
        <source>Version</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="62"/>
        <source>Package</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="72"/>
        <source>Privacy</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="81"/>
        <source>Solar Compass calculates offline, with no network access or telemetry, and does not log or transmit coordinates. Optional startup tracing (SOLARCOMPASS_TRACE_STARTUP=1) records startup and compass sensor lifecycle events without coordinates, headings, or declination. Compass and tilt readings stay on-device and are not stored or logged. When no valid stored active location exists, startup may request a GPS fix automatically. GPS uses the device-configured time zone, which you may need to correct in Sailfish Settings. Active and saved locations are stored only locally in settings.ini.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="85"/>
        <source>Links</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="101"/>
        <source>Source code and releases (GitHub)</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="120"/>
        <source>Roadmap and feedback (GitHub Issues)</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="127"/>
        <source>Changelog</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="137"/>
        <source>  - Initial Sailfish Solar Compass MVP with offline solar position, sunrise/sunset bearings, and golden/blue hour windows</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="141"/>
        <source>License and attribution</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="150"/>
        <source>Solar Compass is released under the MIT License. Copyright (c) 2026 Timo Sulg.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="159"/>
        <source>Solar position formulas and the embedded city database are a minimal vendored subset of solunatus 0.2.0 (https://github.com/FunKite/solunatus), MIT License, Copyright (c) 2025 Michael A. McLarney. The subset is patched for this project. Magnetic declination uses the public-domain NOAA NCEI World Magnetic Model 2025 (WMM2025.COF, valid 2025–2029 UTC) developed by NGA and DGC; source and validity notes are included in the packaged notices.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="32"/>
        <source>Magnetic compass</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="41"/>
        <source>The moving magnetic needle uses the device compass locally and remains phone-relative magnetic north. Only the fixed MN tick and declination readout use the active location&apos;s model: offline WMM2025 for the current real instant, valid 2025-01-01 through 2029-12-31 (UTC), with blackout and weak-field caution limits. Solar azimuths remain relative to True North. Physical True North alignment requires the active location to be your current location; remote or saved planning locations give estimate-only declination. Compass and tilt sensor readings are processed on-device only, are not stored or logged, and any opt-in sensor lifecycle trace omits headings, coordinates, and declination.</source>
        <translation type="unfinished"></translation>
    </message>
</context>
<context>
    <name>CompassDial</name>
    <message>
        <location filename="../qml/components/CompassDial.qml" line="410"/>
        <source>below horizon</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/CompassDial.qml" line="410"/>
        <source>above horizon</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/CompassDial.qml" line="417"/>
        <source>Loading…</source>
        <translation type="unfinished"></translation>
    </message>
</context>
<context>
    <name>CompassPage</name>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="124"/>
        <source>Sun always above threshold</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="126"/>
        <source>Sun always below threshold</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="128"/>
        <source>Threshold not crossed</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="130"/>
        <source>Only touches threshold</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="132"/>
        <source>Crosses midnight</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="134"/>
        <source>No daily solar noon</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="135"/>
        <source>Unavailable</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="140"/>
        <source>Morning blue hour</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="142"/>
        <source>Morning golden hour</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="144"/>
        <source>Evening golden hour</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="146"/>
        <source>Evening blue hour</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="161"/>
        <source>Select location</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="165"/>
        <source>Switch date</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="175"/>
        <source>Jump to Now</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="179"/>
        <source>About</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="194"/>
        <source>Solar Compass</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="207"/>
        <source>Time zone: %1</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="218"/>
        <source>Calculating solar schedule…</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="357"/>
        <source>Live</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="360"/>
        <source>Live mode active</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="368"/>
        <location filename="../qml/pages/CompassPage.qml" line="369"/>
        <source>Reset to Now</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="382"/>
        <source>Time of day</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="427"/>
        <source>Selected time does not exist in this time zone; using %1 (%2)</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="431"/>
        <source>Selected time occurs twice; using first occurrence %1 (%2)</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="435"/>
        <source>Current time occurs twice; using second occurrence %1 (%2)</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="438"/>
        <source>Current time occurs twice; using first occurrence %1 (%2)</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="444"/>
        <source>Schedule</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="463"/>
        <source>Sunrise</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="493"/>
        <source>Sunset</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="524"/>
        <source>Solar noon</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="626"/>
        <source>Azimuths relative to True North • Offline calculations</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="64"/>
        <source>Compass sensor ready</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="70"/>
        <source>No compass sensor</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="72"/>
        <source>Compass sensor warming up</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="77"/>
        <source>Compass calibration good</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="79"/>
        <source>Calibrate compass</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="81"/>
        <source>Compass calibration not applicable</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="82"/>
        <source>Compass calibration warming up</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="87"/>
        <location filename="../qml/pages/CompassPage.qml" line="116"/>
        <source>Declination unavailable</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="91"/>
        <source>E</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="91"/>
        <source>W</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="103"/>
        <source>Uses the active location. Physical True North alignment requires the active location to be your current location.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="112"/>
        <source>Hold phone flat</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="114"/>
        <source>Tilt sensor unavailable</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="118"/>
        <source>Weak magnetic field — compass unreliable</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="288"/>
        <source>Sensor</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="305"/>
        <source>Calibration</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="67"/>
        <source>Compass readings stopped</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="69"/>
        <source>Invalid compass reading</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="99"/>
        <source>Magnetic north is %1 degrees clockwise from the top of the dial. Turn the phone until the moving needle overlaps the MN tick.</source>
        <translation type="unfinished"></translation>
    </message>
</context>
<context>
    <name>CoverPage</name>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="15"/>
        <source>Morning blue hour</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="17"/>
        <source>Morning golden hour</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="19"/>
        <source>Evening golden hour</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="21"/>
        <source>Evening blue hour</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="45"/>
        <source>Loading schedule…</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="47"/>
        <source>Schedule unavailable</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="50"/>
        <source>Now: %1</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="51"/>
        <source>Next: %1</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="53"/>
        <source>No light window today</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="89"/>
        <source>Solar Compass</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="98"/>
        <source>Choose a location</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="117"/>
        <source>Live</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="117"/>
        <source>Selected</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="137"/>
        <source>below horizon</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="138"/>
        <source>above horizon</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="149"/>
        <source>Loading…</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="150"/>
        <source>Sun unavailable</source>
        <translation type="unfinished"></translation>
    </message>
</context>
<context>
    <name>LocationsPage</name>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="12"/>
        <source>Location permission denied</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="14"/>
        <source>Location lookup timed out</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="16"/>
        <source>Location unavailable</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="18"/>
        <source>Device time zone unavailable</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="65"/>
        <location filename="../qml/pages/LocationsPage.qml" line="104"/>
        <source>Use current location (GPS)</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="69"/>
        <location filename="../qml/pages/LocationsPage.qml" line="320"/>
        <location filename="../qml/pages/LocationsPage.qml" line="334"/>
        <source>Save current location</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="73"/>
        <location filename="../qml/pages/LocationsPage.qml" line="237"/>
        <location filename="../qml/pages/LocationsPage.qml" line="387"/>
        <source>Reset saved locations</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="84"/>
        <source>Select location</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="93"/>
        <source>Current: %1 • %2</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="111"/>
        <source>Cancel</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="132"/>
        <source>Locating…</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="151"/>
        <source>Search city offline, e.g. Berlin</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="164"/>
        <source>Searching cities…</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="185"/>
        <source>No matching cities. Search uses accents as written (e.g. Zürich).</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="221"/>
        <source>Saved locations</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="231"/>
        <source>Saved locations data is corrupt: </source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="248"/>
        <source>No saved locations yet. Save the current location from the menu.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="302"/>
        <location filename="../qml/pages/LocationsPage.qml" line="362"/>
        <source>Rename</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="310"/>
        <source>Delete</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="335"/>
        <source>Save</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="341"/>
        <location filename="../qml/pages/LocationsPage.qml" line="368"/>
        <source>Location name</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="342"/>
        <source>e.g. My photopoint</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="361"/>
        <source>Rename location</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="388"/>
        <source>Reset</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="395"/>
        <source>This permanently removes all saved locations and replaces corrupt saved data with an empty list.</source>
        <translation type="unfinished"></translation>
    </message>
</context>
<context>
    <name>StartupLocationPage</name>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="103"/>
        <source>Cancel</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="104"/>
        <source>Cancel location lookup</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="28"/>
        <source>Choose a location first.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="74"/>
        <source>Choose location</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="165"/>
        <source>City search is unavailable. Try again or use another option below.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="300"/>
        <source>Continue with Berlin</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="301"/>
        <source>Continue with Berlin as last resort</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="24"/>
        <source>Could not save the location. Check available storage and try again.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="29"/>
        <source>Could not use this location. Try again or choose another location.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="295"/>
        <source>If you cannot determine a location, continue with Berlin. Berlin will be saved as your active location.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="286"/>
        <source>Last resort</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="94"/>
        <location filename="../qml/pages/StartupLocationPage.qml" line="125"/>
        <source>Locating…</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="20"/>
        <source>Location is unavailable. Check Positioning in Sailfish Settings, then tap Retry.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="18"/>
        <source>Location lookup cancelled. Tap Retry or choose a city below.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="16"/>
        <source>Location lookup timed out. Tap Retry or choose a city below.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="14"/>
        <source>Location permission is denied. Enable Positioning for Solar Compass in Sailfish Settings, then tap Retry.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="176"/>
        <source>No matching cities. Search uses accents as written (e.g. Zürich).</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="235"/>
        <source>No saved locations yet.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="95"/>
        <source>Retry</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="215"/>
        <source>Saved locations</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="246"/>
        <source>Saved locations could not be updated.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="225"/>
        <source>Saved locations data is corrupt. You can still choose a city, retry GPS, or continue with Berlin.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="142"/>
        <source>Search city offline, e.g. Berlin</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="155"/>
        <source>Searching cities…</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="75"/>
        <source>Select or locate a place</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="22"/>
        <source>The device time zone is unavailable. Set a time zone in Sailfish Settings, then tap Retry.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="26"/>
        <source>This location could not be used. Try again or choose another location.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="95"/>
        <source>Use current location (GPS)</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="84"/>
        <source>We try your current location first. You can also search offline, pick a saved location, or continue with Berlin as a last resort.</source>
        <translation type="unfinished"></translation>
    </message>
</context>
</TS>
