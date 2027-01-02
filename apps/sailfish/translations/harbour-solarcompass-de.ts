<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="de_DE">
<context>
    <name>AboutPage</name>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="18"/>
        <source>About</source>
        <translation>Über</translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="19"/>
        <source>Offline sun position and photographic light planner</source>
        <translation>Offline-Sonnenstand und Lichtplaner für Fotografie</translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="28"/>
        <source>Solar Compass shows the sun&apos;s azimuth and elevation, sunrise and sunset times and bearings, and morning/evening blue and golden hour windows for a chosen place and local time. All calculations run offline and azimuths are relative to True North.</source>
        <translation>Sonnenkompass zeigt den Azimut und die Höhe der Sonne, Sonnenauf- und -untergangszeiten und -peilungen sowie die blauen und goldenen Stunden morgens und abends für einen gewählten Ort und eine lokale Uhrzeit. Alle Berechnungen laufen offline und die Azimute beziehen sich auf rechtweisend Nord.</translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="45"/>
        <source>Offline limits</source>
        <translation>Offline-Grenzen</translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="54"/>
        <source>City search covers an embedded gazetteer of about 570 major cities. Matching uses case folding only, without accent folding, so names such as Zürich or São Paulo require accents as written. GPS and saved locations cover any place.</source>
        <translation>Die Stadtsuche nutzt einen eingebetteten Ortskatalog mit etwa 570 Großstädten. Die Zuordnung ignoriert Groß-/Kleinschreibung, aber keine Akzente; Namen wie Zürich oder São Paulo müssen daher wie geschrieben mit Akzenten eingegeben werden. GPS und gespeicherte Orte decken jeden Ort ab.</translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="58"/>
        <location filename="../qml/pages/AboutPage.qml" line="67"/>
        <source>Version</source>
        <translation>Version</translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="62"/>
        <source>Package</source>
        <translation>Paket</translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="72"/>
        <source>Privacy</source>
        <translation>Datenschutz</translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="81"/>
        <source>Solar Compass calculates offline, with no network access or telemetry, and does not log or transmit coordinates. Optional startup tracing (SOLARCOMPASS_TRACE_STARTUP=1) records startup and compass sensor lifecycle events without coordinates, headings, or declination. Compass and tilt readings stay on-device and are not stored or logged. When no valid stored active location exists, startup may request a GPS fix automatically. GPS uses the device-configured time zone, which you may need to correct in Sailfish Settings. Active and saved locations are stored only locally in settings.ini.</source>
        <translation>Sonnenkompass berechnet offline, ohne Netzwerkzugriff oder Telemetrie, und protokolliert oder überträgt keine Koordinaten. Die optionale Startdiagnose (SOLARCOMPASS_TRACE_STARTUP=1) protokolliert Start- und Kompasssensor-Lebenszyklusereignisse ohne Koordinaten, Kurse oder Deklination. Kompass- und Neigungswerte bleiben auf dem Gerät und werden nicht gespeichert oder protokolliert. Wenn kein gültiger gespeicherter aktiver Ort vorhanden ist, kann beim Start automatisch eine GPS-Position angefordert werden. GPS verwendet die in den Geräteeinstellungen konfigurierte Zeitzone, die Sie möglicherweise in den Sailfish-Einstellungen korrigieren müssen. Aktive und gespeicherte Orte werden nur lokal in settings.ini gespeichert.</translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="85"/>
        <source>Links</source>
        <translation>Links</translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="101"/>
        <source>Source code and releases (GitHub)</source>
        <translation>Quellcode und Veröffentlichungen (GitHub)</translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="120"/>
        <source>Roadmap and feedback (GitHub Issues)</source>
        <translation>Roadmap und Feedback (GitHub Issues)</translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="127"/>
        <source>Changelog</source>
        <translation>Änderungsprotokoll</translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="137"/>
        <source>  - Initial Sailfish Solar Compass MVP with offline solar position, sunrise/sunset bearings, and golden/blue hour windows</source>
        <translation>  - Erster Sailfish-Sonnenkompass-MVP mit Offline-Sonnenstand, Sonnenauf- und -untergangspeilungen sowie goldenen und blauen Stunden</translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="141"/>
        <source>License and attribution</source>
        <translation>Lizenz und Namensnennung</translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="150"/>
        <source>Solar Compass is released under the MIT License. Copyright (c) 2026 Timo Sulg.</source>
        <translation>Sonnenkompass wird unter der MIT-Lizenz veröffentlicht. Copyright (c) 2026 Timo Sulg.</translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="159"/>
        <source>Solar position formulas and the embedded city database are a minimal vendored subset of solunatus 0.2.0 (https://github.com/FunKite/solunatus), MIT License, Copyright (c) 2025 Michael A. McLarney. The subset is patched for this project. Magnetic declination uses the public-domain NOAA NCEI World Magnetic Model 2025 (WMM2025.COF, valid 2025–2029 UTC) developed by NGA and DGC; source and validity notes are included in the packaged notices.</source>
        <translation>Die Sonnenstandformeln und die eingebettete Städtedatenbank stammen aus einem minimalen, für dieses Projekt angepassten Auszug von solunatus 0.2.0 (https://github.com/FunKite/solunatus), MIT-Lizenz, Copyright (c) 2025 Michael A. McLarney. Die magnetische Deklination nutzt das gemeinfreie NOAA-NCEI-World-Magnetic-Model-2025 (WMM2025.COF, gültig 2025–2029 UTC) von NGA und DGC; Quell- und Gültigkeitshinweise sind in den mitgelieferten Hinweisen enthalten.</translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="32"/>
        <source>Magnetic compass</source>
        <translation>Magnetkompass</translation>
    </message>
    <message>
        <location filename="../qml/pages/AboutPage.qml" line="41"/>
        <source>The moving magnetic needle uses the device compass locally and remains phone-relative magnetic north. Only the fixed MN tick and declination readout use the active location&apos;s model: offline WMM2025 for the current real instant, valid 2025-01-01 through 2029-12-31 (UTC), with blackout and weak-field caution limits. Solar azimuths remain relative to True North. Physical True North alignment requires the active location to be your current location; remote or saved planning locations give estimate-only declination. Compass and tilt sensor readings are processed on-device only, are not stored or logged, and any opt-in sensor lifecycle trace omits headings, coordinates, and declination.</source>
        <translation>Die bewegte Magnetnadel nutzt den Gerätekompass lokal und bleibt magnetisch Nord relativ zum Telefon. Nur die feste MN-Marke und die Deklinationsanzeige verwenden das Modell des aktiven Orts: offline WMM2025 für den aktuellen realen Zeitpunkt, gültig vom 01.01.2025 bis 31.12.2029 (UTC), mit Blackout-Zonen- und Schwachfeld-Warngrenzen. Sonnenazimute beziehen sich weiterhin auf rechtweisend Nord. Die physische Ausrichtung nach rechtweisend Nord erfordert, dass der aktive Ort Ihr aktueller Standort ist; entfernte oder gespeicherte Planungsorte liefern nur eine geschätzte Deklination. Kompass- und Neigungssensorwerte werden ausschließlich auf dem Gerät verarbeitet, nicht gespeichert oder protokolliert; eine optionale Sensor-Lebenszyklusdiagnose enthält keine Kurse, Koordinaten oder Deklination.</translation>
    </message>
</context>
<context>
    <name>CompassDial</name>
    <message>
        <location filename="../qml/components/CompassDial.qml" line="431"/>
        <source>below horizon</source>
        <translation>unter dem Horizont</translation>
    </message>
    <message>
        <location filename="../qml/components/CompassDial.qml" line="431"/>
        <source>above horizon</source>
        <translation>über dem Horizont</translation>
    </message>
    <message>
        <location filename="../qml/components/CompassDial.qml" line="438"/>
        <source>Loading…</source>
        <translation>Wird geladen…</translation>
    </message>
</context>
<context>
    <name>CompassPage</name>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="124"/>
        <source>Select location</source>
        <translation>Ort auswählen</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="128"/>
        <source>Switch date</source>
        <translation>Datum ändern</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="138"/>
        <source>Jump to Now</source>
        <translation>Zum Jetzt springen</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="142"/>
        <source>About</source>
        <translation>Über</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="157"/>
        <source>Solar Compass</source>
        <translation>Sonnenkompass</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="180"/>
        <source>Calculating solar schedule…</source>
        <translation>Sonnenzeitplan wird berechnet…</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="397"/>
        <source>Selected time does not exist in this time zone; using %1 (%2)</source>
        <translation>Die gewählte Zeit existiert in dieser Zeitzone nicht; verwende %1 (%2)</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="401"/>
        <source>Selected time occurs twice; using first occurrence %1 (%2)</source>
        <translation>Die gewählte Zeit kommt zweimal vor; verwende das erste Vorkommen %1 (%2)</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="408"/>
        <source>Current time occurs twice; using first occurrence %1 (%2)</source>
        <translation>Die aktuelle Zeit kommt zweimal vor; verwende das erste Vorkommen %1 (%2)</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="405"/>
        <source>Current time occurs twice; using second occurrence %1 (%2)</source>
        <translation>Die aktuelle Zeit kommt zweimal vor; verwende das zweite Vorkommen %1 (%2)</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="314"/>
        <source>Live</source>
        <translation>Live</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="317"/>
        <source>Live mode active</source>
        <translation>Live-Modus aktiv</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="327"/>
        <location filename="../qml/pages/CompassPage.qml" line="328"/>
        <source>Reset to Now</source>
        <translation>Auf Jetzt zurücksetzen</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="169"/>
        <source>Time zone: %1</source>
        <translation>Zeitzone: %1</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="352"/>
        <source>Time of day</source>
        <translation>Tageszeit</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="414"/>
        <source>Schedule</source>
        <translation>Zeitplan</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="445"/>
        <source>Sunrise</source>
        <translation>Sonnenaufgang</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="530"/>
        <source>Sunset</source>
        <translation>Sonnenuntergang</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="488"/>
        <source>Solar noon</source>
        <translation>Sonnenmittag</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="634"/>
        <source>Azimuths relative to True North • Offline calculations</source>
        <translation>Azimut relativ zu rechtweisend Nord • Offline-Berechnungen</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="68"/>
        <source>Compass sensor ready</source>
        <translation>Kompasssensor bereit</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="74"/>
        <source>No compass sensor</source>
        <translation>Kein Kompasssensor</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="76"/>
        <source>Compass sensor warming up</source>
        <translation>Kompasssensor wird vorbereitet</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="81"/>
        <source>Compass calibration good</source>
        <translation>Kompasskalibrierung gut</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="83"/>
        <source>Calibrate compass</source>
        <translation>Kompass kalibrieren</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="85"/>
        <source>Compass calibration not applicable</source>
        <translation>Kompasskalibrierung nicht anwendbar</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="86"/>
        <source>Compass calibration warming up</source>
        <translation>Kompasskalibrierung wird vorbereitet</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="91"/>
        <source>Declination unavailable</source>
        <translation>Deklination nicht verfügbar</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="95"/>
        <source>E</source>
        <translation>O</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="95"/>
        <source>W</source>
        <translation>W</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="108"/>
        <source>Uses the active location. Physical True North alignment requires the active location to be your current location.</source>
        <translation>Verwendet den aktiven Ort. Die physische Ausrichtung nach rechtweisend Nord erfordert, dass der aktive Ort Ihr aktueller Standort ist.</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="246"/>
        <source>Sensor</source>
        <translation>Sensor</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="263"/>
        <source>Calibration</source>
        <translation>Kalibrierung</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="71"/>
        <source>Compass readings stopped</source>
        <translation>Kompasswerte bleiben aus</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="73"/>
        <source>Invalid compass reading</source>
        <translation>Ungültiger Kompasswert</translation>
    </message>
    <message>
        <location filename="../qml/pages/CompassPage.qml" line="104"/>
        <source>Magnetic north is %1 degrees clockwise from the top of the dial. Turn the phone until the moving needle overlaps the MN tick.</source>
        <translation>Magnetisch Nord liegt %1 Grad im Uhrzeigersinn von der Oberseite der Skala. Drehen Sie das Telefon, bis die bewegte Nadel die MN-Marke überdeckt.</translation>
    </message>
</context>
<context>
    <name>CoverPage</name>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="22"/>
        <source>Loading schedule…</source>
        <translation>Zeitplan wird geladen…</translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="24"/>
        <source>Schedule unavailable</source>
        <translation>Zeitplan nicht verfügbar</translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="27"/>
        <source>Now: %1</source>
        <translation>Jetzt: %1</translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="28"/>
        <source>Next: %1</source>
        <translation>Als Nächstes: %1</translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="30"/>
        <source>No light window today</source>
        <translation>Kein Lichtfenster heute</translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="66"/>
        <source>Solar Compass</source>
        <translation>Sonnenkompass</translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="75"/>
        <source>Choose a location</source>
        <translation>Ort auswählen</translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="94"/>
        <source>Live</source>
        <translation>Live</translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="94"/>
        <source>Selected</source>
        <translation>Ausgewählt</translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="114"/>
        <source>below horizon</source>
        <translation>unter dem Horizont</translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="115"/>
        <source>above horizon</source>
        <translation>über dem Horizont</translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="126"/>
        <source>Loading…</source>
        <translation>Wird geladen…</translation>
    </message>
    <message>
        <location filename="../qml/cover/CoverPage.qml" line="127"/>
        <source>Sun unavailable</source>
        <translation>Sonnenstand nicht verfügbar</translation>
    </message>
</context>
<context>
    <name>LocationsPage</name>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="58"/>
        <location filename="../qml/pages/LocationsPage.qml" line="97"/>
        <source>Use current location (GPS)</source>
        <translation>Aktuellen Standort verwenden (GPS)</translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="62"/>
        <location filename="../qml/pages/LocationsPage.qml" line="322"/>
        <location filename="../qml/pages/LocationsPage.qml" line="336"/>
        <source>Save current location</source>
        <translation>Aktuellen Ort speichern</translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="66"/>
        <location filename="../qml/pages/LocationsPage.qml" line="239"/>
        <location filename="../qml/pages/LocationsPage.qml" line="389"/>
        <source>Reset saved locations</source>
        <translation>Gespeicherte Orte zurücksetzen</translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="77"/>
        <source>Select location</source>
        <translation>Ort auswählen</translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="86"/>
        <source>Current: %1 • %2</source>
        <translation>Aktuell: %1 • %2</translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="104"/>
        <source>Cancel</source>
        <translation>Abbrechen</translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="125"/>
        <source>Locating…</source>
        <translation>Ort wird bestimmt…</translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="142"/>
        <source>Search city offline, e.g. Berlin</source>
        <translation>Stadt offline suchen, z. B. Berlin</translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="155"/>
        <source>Searching cities…</source>
        <translation>Städte werden gesucht…</translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="187"/>
        <source>No matching cities. Search uses accents as written (e.g. Zürich).</source>
        <translation>Keine passenden Städte. Die Suche verlangt Akzente wie geschrieben (z. B. Zürich).</translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="223"/>
        <source>Saved locations</source>
        <translation>Gespeicherte Orte</translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="250"/>
        <source>No saved locations yet. Save the current location from the menu.</source>
        <translation>Noch keine gespeicherten Orte. Speichern Sie den aktuellen Ort über das Menü.</translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="304"/>
        <location filename="../qml/pages/LocationsPage.qml" line="364"/>
        <source>Rename</source>
        <translation>Umbenennen</translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="312"/>
        <source>Delete</source>
        <translation>Löschen</translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="337"/>
        <source>Save</source>
        <translation>Speichern</translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="343"/>
        <location filename="../qml/pages/LocationsPage.qml" line="370"/>
        <source>Location name</source>
        <translation>Ortsname</translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="344"/>
        <source>e.g. My photopoint</source>
        <translation>z. B. Mein Fotopunkt</translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="363"/>
        <source>Rename location</source>
        <translation>Ort umbenennen</translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="390"/>
        <source>Reset</source>
        <translation>Zurücksetzen</translation>
    </message>
    <message>
        <location filename="../qml/pages/LocationsPage.qml" line="397"/>
        <source>This permanently removes all saved locations and replaces corrupt saved data with an empty list.</source>
        <translation>Dadurch werden alle gespeicherten Orte dauerhaft entfernt und beschädigte Daten durch eine leere Liste ersetzt.</translation>
    </message>
</context>
<context>
    <name>SolarText</name>
    <message>
        <location filename="../qml/components/SolarText.qml" line="12"/>
        <source>Morning blue hour</source>
        <translation>Morgendliche blaue Stunde</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="14"/>
        <source>Morning golden hour</source>
        <translation>Morgendliche goldene Stunde</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="16"/>
        <source>Evening golden hour</source>
        <translation>Abendliche goldene Stunde</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="18"/>
        <source>Evening blue hour</source>
        <translation>Abendliche blaue Stunde</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="24"/>
        <source>Sunrise</source>
        <translation>Sonnenaufgang</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="26"/>
        <source>Sunset</source>
        <translation>Sonnenuntergang</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="28"/>
        <source>Solar noon</source>
        <translation>Sonnenmittag</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="46"/>
        <source>less than a minute</source>
        <translation>weniger als eine Minute</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="62"/>
        <source>Calculating solar events…</source>
        <translation>Solarereignisse werden berechnet…</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="65"/>
        <source>Sun stays above the horizon all day</source>
        <translation>Die Sonne bleibt den ganzen Tag über dem Horizont.</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="67"/>
        <source>Sun stays below the horizon all day</source>
        <translation>Die Sonne bleibt den ganzen Tag unter dem Horizont.</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="70"/>
        <source>No usable light events today; check the next day</source>
        <translation>Heute keine nutzbaren Lichtereignisse; prüfen Sie den nächsten Tag.</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="74"/>
        <source>Solar events unavailable for this date.</source>
        <translation>Solarereignisse sind für dieses Datum nicht verfügbar.</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="77"/>
        <source>%1 ends in %2</source>
        <translation>%1 endet in %2</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="82"/>
        <location filename="../qml/components/SolarText.qml" line="85"/>
        <source>%1 in %2</source>
        <translation>%1 in %2</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="92"/>
        <source>%1 just ended</source>
        <translation>%1 endete gerade</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="93"/>
        <source>%1 ended %2 ago</source>
        <translation>%1 endete vor %2</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="98"/>
        <source>%1 just now</source>
        <translation>%1 gerade eben</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="99"/>
        <source>%1 %2 ago</source>
        <translation>%1 vor %2</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="118"/>
        <source>Sun always above threshold</source>
        <translation>Sonne immer über dem Schwellenwert</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="120"/>
        <source>Sun always below threshold</source>
        <translation>Sonne immer unter dem Schwellenwert</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="122"/>
        <source>Threshold not crossed</source>
        <translation>Schwellenwert nicht überschritten</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="124"/>
        <source>Only touches threshold</source>
        <translation>Berührt Schwellenwert nur</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="126"/>
        <source>Crosses midnight</source>
        <translation>Überschreitet Mitternacht</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="128"/>
        <source>No daily solar noon</source>
        <translation>Kein täglicher Sonnenhöchststand</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="129"/>
        <source>Unavailable</source>
        <translation>Nicht verfügbar</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="134"/>
        <source>Hold phone flat</source>
        <translation>Telefon flach halten</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="136"/>
        <source>Tilt sensor unavailable</source>
        <translation>Neigungssensor nicht verfügbar</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="138"/>
        <source>Declination unavailable</source>
        <translation>Deklination nicht verfügbar</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="140"/>
        <source>Weak magnetic field — compass unreliable</source>
        <translation>Schwaches Magnetfeld — Kompass unzuverlässig</translation>
    </message>
    <message numerus="yes">
        <location filename="../qml/components/SolarText.qml" line="144"/>
        <source>Results: %n</source>
        <translation>
            <numerusform>Ergebnis: %n</numerusform>
            <numerusform>Ergebnisse: %n</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="149"/>
        <source>Enter a location name.</source>
        <translation>Geben Sie einen Ortsnamen ein.</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="151"/>
        <source>A saved location with this name already exists.</source>
        <translation>Ein gespeicherter Ort mit diesem Namen existiert bereits.</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="153"/>
        <source>The location coordinates are invalid.</source>
        <translation>Die Koordinaten des Orts sind ungültig.</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="155"/>
        <source>The selected date is invalid.</source>
        <translation>Das ausgewählte Datum ist ungültig.</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="156"/>
        <source>This location could not be used. Try again or choose another location.</source>
        <translation>Dieser Ort konnte nicht verwendet werden. Versuchen Sie es erneut oder wählen Sie einen anderen Ort.</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="162"/>
        <source>This date does not exist in the selected time zone.</source>
        <translation>Dieses Datum existiert in der ausgewählten Zeitzone nicht.</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="164"/>
        <location filename="../qml/components/SolarText.qml" line="177"/>
        <location filename="../qml/components/SolarText.qml" line="189"/>
        <source>The time zone is unavailable.</source>
        <translation>Die Zeitzone ist nicht verfügbar.</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="167"/>
        <source>The selected date is outside the supported range.</source>
        <translation>Das ausgewählte Datum liegt außerhalb des unterstützten Bereichs.</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="169"/>
        <source>Solar data is unavailable for this time and place.</source>
        <translation>Für diese Zeit und diesen Ort sind keine Sonnendaten verfügbar.</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="170"/>
        <source>Could not calculate the solar schedule.</source>
        <translation>Der Sonnenverlauf konnte nicht berechnet werden.</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="180"/>
        <source>City search is unavailable. Try again.</source>
        <translation>Die Stadtsuche ist nicht verfügbar. Versuchen Sie es erneut.</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="185"/>
        <source>Saved locations data is corrupt. Reset saved locations before making changes.</source>
        <translation>Die Daten der gespeicherten Orte sind beschädigt. Setzen Sie die gespeicherten Orte zurück, bevor Sie Änderungen vornehmen.</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="179"/>
        <location filename="../qml/components/SolarText.qml" line="191"/>
        <location filename="../qml/components/SolarText.qml" line="211"/>
        <location filename="../qml/components/SolarText.qml" line="231"/>
        <source>Could not save the location. Check available storage and try again.</source>
        <translation>Der Ort konnte nicht gespeichert werden. Prüfen Sie den verfügbaren Speicher und versuchen Sie es erneut.</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="6"/>
        <source>Current location</source>
        <translation>Aktueller Standort</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="34"/>
        <source>1 hour</source>
        <translation>1 Stunde</translation>
    </message>
    <message numerus="yes">
        <location filename="../qml/components/SolarText.qml" line="35"/>
        <source>%n hours</source>
        <translation>
            <numerusform>%n Stunde</numerusform>
            <numerusform>%n Stunden</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="40"/>
        <source>1 minute</source>
        <translation>1 Minute</translation>
    </message>
    <message numerus="yes">
        <location filename="../qml/components/SolarText.qml" line="41"/>
        <source>%n minutes</source>
        <translation>
            <numerusform>%n Minute</numerusform>
            <numerusform>%n Minuten</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="193"/>
        <location filename="../qml/components/SolarText.qml" line="213"/>
        <location filename="../qml/components/SolarText.qml" line="233"/>
        <source>Choose a location first.</source>
        <translation>Bitte zuerst einen Ort auswählen.</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="195"/>
        <source>The saved location could not be found.</source>
        <translation>Der gespeicherte Ort wurde nicht gefunden.</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="196"/>
        <source>Saved locations could not be updated.</source>
        <translation>Gespeicherte Orte konnten nicht aktualisiert werden.</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="201"/>
        <source>Location permission denied</source>
        <translation>Standortberechtigung verweigert</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="203"/>
        <source>Location lookup timed out</source>
        <translation>Standortsuche hat das Zeitlimit überschritten</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="205"/>
        <location filename="../qml/components/SolarText.qml" line="216"/>
        <source>Location unavailable</source>
        <translation>Standort nicht verfügbar</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="207"/>
        <source>Device time zone unavailable</source>
        <translation>Gerätezeitzone nicht verfügbar</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="209"/>
        <source>Location lookup cancelled</source>
        <translation>Standortsuche abgebrochen</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="221"/>
        <source>Location permission is denied. Enable Positioning for Solar Compass in Sailfish Settings, then tap Retry.</source>
        <translation>Die Standortberechtigung wurde verweigert. Aktivieren Sie Ortung für Sonnenkompass in den Sailfish-Einstellungen und tippen Sie dann auf Wiederholen.</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="223"/>
        <source>Location lookup timed out. Tap Retry or choose a city below.</source>
        <translation>Die Standortsuche hat zu lange gedauert. Tippen Sie auf Wiederholen oder wählen Sie unten eine Stadt.</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="225"/>
        <source>Location lookup cancelled. Tap Retry or choose a city below.</source>
        <translation>Die Standortsuche wurde abgebrochen. Tippen Sie auf Wiederholen oder wählen Sie unten eine Stadt.</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="227"/>
        <source>Location is unavailable. Check Positioning in Sailfish Settings, then tap Retry.</source>
        <translation>Der Standort ist nicht verfügbar. Prüfen Sie die Ortung in den Sailfish-Einstellungen und tippen Sie dann auf Wiederholen.</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="229"/>
        <source>The device time zone is unavailable. Set a time zone in Sailfish Settings, then tap Retry.</source>
        <translation>Die Gerätezeitzone ist nicht verfügbar. Legen Sie eine Zeitzone in den Sailfish-Einstellungen fest und tippen Sie dann auf Wiederholen.</translation>
    </message>
    <message>
        <location filename="../qml/components/SolarText.qml" line="236"/>
        <source>Could not use this location. Try again or choose another location.</source>
        <translation>Dieser Ort konnte nicht verwendet werden. Versuchen Sie es erneut oder wählen Sie einen anderen Ort.</translation>
    </message>
</context>
<context>
    <name>StartupLocationPage</name>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="91"/>
        <source>Cancel</source>
        <translation>Abbrechen</translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="92"/>
        <source>Cancel location lookup</source>
        <translation>Standortsuche abbrechen</translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="62"/>
        <source>Choose location</source>
        <translation>Ort auswählen</translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="299"/>
        <source>Continue with Berlin</source>
        <translation>Mit Berlin fortfahren</translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="300"/>
        <source>Continue with Berlin as last resort</source>
        <translation>Als letzten Ausweg mit Berlin fortfahren</translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="294"/>
        <source>If you cannot determine a location, continue with Berlin. Berlin will be saved as your active location.</source>
        <translation>Wenn Sie keinen Ort bestimmen können, fahren Sie mit Berlin fort. Berlin wird als aktiver Ort gespeichert.</translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="285"/>
        <source>Last resort</source>
        <translation>Letzter Ausweg</translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="82"/>
        <location filename="../qml/pages/StartupLocationPage.qml" line="113"/>
        <source>Locating…</source>
        <translation>Ort wird bestimmt…</translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="175"/>
        <source>No matching cities. Search uses accents as written (e.g. Zürich).</source>
        <translation>Keine passenden Städte. Die Suche verlangt Akzente wie geschrieben (z. B. Zürich).</translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="234"/>
        <source>No saved locations yet.</source>
        <translation>Noch keine gespeicherten Orte.</translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="83"/>
        <source>Retry</source>
        <translation>Wiederholen</translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="214"/>
        <source>Saved locations</source>
        <translation>Gespeicherte Orte</translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="224"/>
        <source>Saved locations data is corrupt. You can still choose a city, retry GPS, or continue with Berlin.</source>
        <translation>Die Daten der gespeicherten Orte sind beschädigt. Sie können trotzdem eine Stadt wählen, GPS erneut versuchen oder mit Berlin fortfahren.</translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="130"/>
        <source>Search city offline, e.g. Berlin</source>
        <translation>Stadt offline suchen, z. B. Berlin</translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="143"/>
        <source>Searching cities…</source>
        <translation>Städte werden gesucht…</translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="63"/>
        <source>Select or locate a place</source>
        <translation>Ort auswählen oder bestimmen</translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="83"/>
        <source>Use current location (GPS)</source>
        <translation>Aktuellen Standort verwenden (GPS)</translation>
    </message>
    <message>
        <location filename="../qml/pages/StartupLocationPage.qml" line="72"/>
        <source>We try your current location first. You can also search offline, pick a saved location, or continue with Berlin as a last resort.</source>
        <translation>Wir versuchen zuerst, Ihren aktuellen Standort zu bestimmen. Sie können auch offline suchen, einen gespeicherten Ort wählen oder als letzten Ausweg mit Berlin fortfahren.</translation>
    </message>
</context>
</TS>
