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
        <location filename="../qml/components/CompassDial.qml" line="431"/>
        <source>below horizon</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/CompassDial.qml" line="431"/>
        <source>above horizon</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/CompassDial.qml" line="438"/>
        <source>Loading…</source>
        <translation type="unfinished"></translation>
    </message>
</context>
<context>
    <name>CompassPage</name>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="124"/>
        <source>Select location</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="128"/>
        <source>Switch date</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="138"/>
        <source>Jump to Now</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="142"/>
        <source>About</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="157"/>
        <source>Solar Compass</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="169"/>
        <source>Time zone: %1</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="180"/>
        <source>Calculating solar schedule…</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="314"/>
        <source>Live</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="317"/>
        <source>Live mode active</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="327"/>
        <location filename="../qml/pages/CompassPage.qml" line="328"/>
        <source>Reset to Now</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="352"/>
        <source>Time of day</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="397"/>
        <source>Selected time does not exist in this time zone; using %1 (%2)</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="401"/>
        <source>Selected time occurs twice; using first occurrence %1 (%2)</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="405"/>
        <source>Current time occurs twice; using second occurrence %1 (%2)</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="408"/>
        <source>Current time occurs twice; using first occurrence %1 (%2)</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="414"/>
        <source>Schedule</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="445"/>
        <source>Sunrise</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="530"/>
        <source>Sunset</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="488"/>
        <source>Solar noon</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="634"/>
        <source>Azimuths relative to True North • Offline calculations</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="68"/>
        <source>Compass sensor ready</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="74"/>
        <source>No compass sensor</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="76"/>
        <source>Compass sensor warming up</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="81"/>
        <source>Compass calibration good</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="83"/>
        <source>Calibrate compass</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="85"/>
        <source>Compass calibration not applicable</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="86"/>
        <source>Compass calibration warming up</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="91"/>
        <source>Declination unavailable</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="95"/>
        <source>E</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="95"/>
        <source>W</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="108"/>
        <source>Uses the active location. Physical True North alignment requires the active location to be your current location.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="246"/>
        <source>Sensor</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="263"/>
        <source>Calibration</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="71"/>
        <source>Compass readings stopped</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="73"/>
        <source>Invalid compass reading</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="104"/>
        <source>Magnetic north is %1 degrees clockwise from the top of the dial. Turn the phone until the moving needle overlaps the MN tick.</source>
        <translation type="unfinished"></translation>
    </message>
</context>
<context>
    <name>CoverPage</name>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="22"/>
        <source>Loading schedule…</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="24"/>
        <source>Schedule unavailable</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="27"/>
        <source>Now: %1</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="28"/>
        <source>Next: %1</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="30"/>
        <source>No light window today</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="66"/>
        <source>Solar Compass</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="75"/>
        <source>Choose a location</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="94"/>
        <source>Live</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="94"/>
        <source>Selected</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="114"/>
        <source>below horizon</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="115"/>
        <source>above horizon</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="126"/>
        <source>Loading…</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="127"/>
        <source>Sun unavailable</source>
        <translation type="unfinished"></translation>
    </message>
</context>
<context>
    <name>LocationsPage</name>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="58"/>
        <location filename="../qml/pages/LocationsPage.qml" line="97"/>
        <source>Use current location (GPS)</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="62"/>
        <location filename="../qml/pages/LocationsPage.qml" line="322"/>
        <location filename="../qml/pages/LocationsPage.qml" line="336"/>
        <source>Save current location</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="66"/>
        <location filename="../qml/pages/LocationsPage.qml" line="239"/>
        <location filename="../qml/pages/LocationsPage.qml" line="389"/>
        <source>Reset saved locations</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="77"/>
        <source>Select location</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="86"/>
        <source>Current: %1 • %2</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="104"/>
        <source>Cancel</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="125"/>
        <source>Locating…</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="142"/>
        <source>Search city offline, e.g. Berlin</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="155"/>
        <source>Searching cities…</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="187"/>
        <source>No matching cities. Search uses accents as written (e.g. Zürich).</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="223"/>
        <source>Saved locations</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="250"/>
        <source>No saved locations yet. Save the current location from the menu.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="304"/>
        <location filename="../qml/pages/LocationsPage.qml" line="364"/>
        <source>Rename</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="312"/>
        <source>Delete</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="337"/>
        <source>Save</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="343"/>
        <location filename="../qml/pages/LocationsPage.qml" line="370"/>
        <source>Location name</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="344"/>
        <source>e.g. My photopoint</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="363"/>
        <source>Rename location</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="390"/>
        <source>Reset</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="397"/>
        <source>This permanently removes all saved locations and replaces corrupt saved data with an empty list.</source>
        <translation type="unfinished"></translation>
    </message>
</context>
<context>
    <name>SolarText</name>
    <message>
        <location filename="../qml/components/SolarText.qml" line="12"/>
        <source>Morning blue hour</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="14"/>
        <source>Morning golden hour</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="16"/>
        <source>Evening golden hour</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="18"/>
        <source>Evening blue hour</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="24"/>
        <source>Sunrise</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="26"/>
        <source>Sunset</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="28"/>
        <source>Solar noon</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="46"/>
        <source>less than a minute</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="62"/>
        <source>Calculating solar events…</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="65"/>
        <source>Sun stays above the horizon all day</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="67"/>
        <source>Sun stays below the horizon all day</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="70"/>
        <source>No usable light events today; check the next day</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="74"/>
        <source>Solar events unavailable for this date.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="77"/>
        <source>%1 ends in %2</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="82"/>
        <location filename="../qml/components/SolarText.qml" line="85"/>
        <source>%1 in %2</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="92"/>
        <source>%1 just ended</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="93"/>
        <source>%1 ended %2 ago</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="98"/>
        <source>%1 just now</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="99"/>
        <source>%1 %2 ago</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="118"/>
        <source>Sun always above threshold</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="120"/>
        <source>Sun always below threshold</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="122"/>
        <source>Threshold not crossed</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="124"/>
        <source>Only touches threshold</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="126"/>
        <source>Crosses midnight</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="128"/>
        <source>No daily solar noon</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="129"/>
        <source>Unavailable</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="134"/>
        <source>Hold phone flat</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="136"/>
        <source>Tilt sensor unavailable</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="138"/>
        <source>Declination unavailable</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="140"/>
        <source>Weak magnetic field — compass unreliable</source>
        <translation type="unfinished"></translation>
    </message>
    <message numerus="yes">
        <location filename="../qml/components/SolarText.qml" line="144"/>
        <source>Results: %n</source>
        <translation type="unfinished">
            <numerusform></numerusform>
        </translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="149"/>
        <source>Enter a location name.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="151"/>
        <source>A saved location with this name already exists.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="153"/>
        <source>The location coordinates are invalid.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="155"/>
        <source>The selected date is invalid.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="156"/>
        <source>This location could not be used. Try again or choose another location.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="162"/>
        <source>This date does not exist in the selected time zone.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="164"/>
        <location filename="../qml/components/SolarText.qml" line="177"/>
        <location filename="../qml/components/SolarText.qml" line="189"/>
        <source>The time zone is unavailable.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="167"/>
        <source>The selected date is outside the supported range.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="169"/>
        <source>Solar data is unavailable for this time and place.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="170"/>
        <source>Could not calculate the solar schedule.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="180"/>
        <source>City search is unavailable. Try again.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="185"/>
        <source>Saved locations data is corrupt. Reset saved locations before making changes.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="179"/>
        <location filename="../qml/components/SolarText.qml" line="191"/>
        <location filename="../qml/components/SolarText.qml" line="211"/>
        <location filename="../qml/components/SolarText.qml" line="231"/>
        <source>Could not save the location. Check available storage and try again.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="6"/>
        <source>Current location</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="34"/>
        <source>1 hour</source>
        <translation type="unfinished"></translation>
    </message>
    <message numerus="yes">
        <location filename="../qml/components/SolarText.qml" line="35"/>
        <source>%n hours</source>
        <translation type="unfinished">
            <numerusform></numerusform>
        </translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="40"/>
        <source>1 minute</source>
        <translation type="unfinished"></translation>
    </message>
    <message numerus="yes">
        <location filename="../qml/components/SolarText.qml" line="41"/>
        <source>%n minutes</source>
        <translation type="unfinished">
            <numerusform></numerusform>
        </translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="193"/>
        <location filename="../qml/components/SolarText.qml" line="213"/>
        <location filename="../qml/components/SolarText.qml" line="233"/>
        <source>Choose a location first.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="195"/>
        <source>The saved location could not be found.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="196"/>
        <source>Saved locations could not be updated.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="201"/>
        <source>Location permission denied</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="203"/>
        <source>Location lookup timed out</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="205"/>
        <location filename="../qml/components/SolarText.qml" line="216"/>
        <source>Location unavailable</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="207"/>
        <source>Device time zone unavailable</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="209"/>
        <source>Location lookup cancelled</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="221"/>
        <source>Location permission is denied. Enable Positioning for Solar Compass in Sailfish Settings, then tap Retry.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="223"/>
        <source>Location lookup timed out. Tap Retry or choose a city below.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="225"/>
        <source>Location lookup cancelled. Tap Retry or choose a city below.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="227"/>
        <source>Location is unavailable. Check Positioning in Sailfish Settings, then tap Retry.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="229"/>
        <source>The device time zone is unavailable. Set a time zone in Sailfish Settings, then tap Retry.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="236"/>
        <source>Could not use this location. Try again or choose another location.</source>
        <translation type="unfinished"></translation>
    </message>
</context>
<context>
    <name>StartupLocationPage</name>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="91"/>
        <source>Cancel</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="92"/>
        <source>Cancel location lookup</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="62"/>
        <source>Choose location</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="299"/>
        <source>Continue with Berlin</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="300"/>
        <source>Continue with Berlin as last resort</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="294"/>
        <source>If you cannot determine a location, continue with Berlin. Berlin will be saved as your active location.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="285"/>
        <source>Last resort</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="82"/>
        <location filename="../qml/pages/StartupLocationPage.qml" line="113"/>
        <source>Locating…</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="175"/>
        <source>No matching cities. Search uses accents as written (e.g. Zürich).</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="234"/>
        <source>No saved locations yet.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="83"/>
        <source>Retry</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="214"/>
        <source>Saved locations</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="224"/>
        <source>Saved locations data is corrupt. You can still choose a city, retry GPS, or continue with Berlin.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="130"/>
        <source>Search city offline, e.g. Berlin</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="143"/>
        <source>Searching cities…</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="63"/>
        <source>Select or locate a place</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="83"/>
        <source>Use current location (GPS)</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="72"/>
        <source>We try your current location first. You can also search offline, pick a saved location, or continue with Berlin as a last resort.</source>
        <translation type="unfinished"></translation>
    </message>
</context>
</TS>
