<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="de_DE">
<context>
    <name>AboutPage</name>
    <message>
        <source>About</source>
        <translation>Über</translation>
    </message>
    <message>
        <source>Offline sun position and photographic light planner</source>
        <translation>Offline-Sonnenstand und Lichtplaner für Fotografie</translation>
    </message>
    <message>
        <source>Solar Compass shows the sun&apos;s azimuth and elevation, sunrise and sunset times and bearings, and morning/evening blue and golden hour windows for a chosen place and local time. All calculations run offline and azimuths are relative to True North.</source>
        <translation>Sonnenkompass zeigt den Azimut und die Höhe der Sonne, Sonnenauf- und -untergangszeiten und -peilungen sowie die blauen und goldenen Stunden morgens und abends für einen gewählten Ort und eine lokale Uhrzeit. Alle Berechnungen laufen offline und die Azimute beziehen sich auf Wahr Nord.</translation>
    </message>
    <message>
        <source>Offline limits</source>
        <translation>Offline-Grenzen</translation>
    </message>
    <message>
        <source>City search covers an embedded gazetteer of about 570 major cities. Matching uses case folding only, without accent folding, so names such as Zürich or São Paulo require accents as written. GPS and saved locations cover any place.</source>
        <translation>Die Stadtsuche nutzt einen eingebetteten Ortskatalog mit etwa 570 Großstädten. Die Zuordnung ignoriert Groß-/Kleinschreibung, aber keine Akzente; Namen wie Zürich oder São Paulo müssen daher wie geschrieben mit Akzenten eingegeben werden. GPS und gespeicherte Orte decken jeden Ort ab.</translation>
    </message>
    <message>
        <source>Version</source>
        <translation>Version</translation>
    </message>
    <message>
        <source>Package</source>
        <translation>Paket</translation>
    </message>
    <message>
        <source>Privacy</source>
        <translation>Datenschutz</translation>
    </message>
    <message>
        <source>Solar Compass calculates offline, with no network access or telemetry, and does not log or transmit coordinates. Optional startup tracing (SOLARCOMPASS_TRACE_STARTUP=1) records startup events without coordinates. When no valid stored active location exists, startup may request a GPS fix automatically. GPS uses the device-configured time zone, which you may need to correct in Sailfish Settings. Active and saved locations are stored only locally in settings.ini.</source>
        <translation>Sonnenkompass berechnet offline, ohne Netzwerkzugriff oder Telemetrie, und protokolliert oder überträgt keine Koordinaten. Die optionale Startdiagnose (SOLARCOMPASS_TRACE_STARTUP=1) protokolliert Startereignisse ohne Koordinaten. Wenn kein gültiger gespeicherter aktiver Ort vorhanden ist, kann beim Start automatisch eine GPS-Position angefordert werden. GPS verwendet die in den Geräteeinstellungen konfigurierte Zeitzone, die Sie möglicherweise in den Sailfish-Einstellungen korrigieren müssen. Aktive und gespeicherte Orte werden nur lokal in settings.ini gespeichert.</translation>
    </message>
    <message>
        <source>Links</source>
        <translation>Links</translation>
    </message>
    <message>
        <source>Source code and releases (GitHub)</source>
        <translation>Quellcode und Veröffentlichungen (GitHub)</translation>
    </message>
    <message>
        <source>Roadmap and feedback (GitHub Issues)</source>
        <translation>Roadmap und Feedback (GitHub Issues)</translation>
    </message>
    <message>
        <source>Changelog</source>
        <translation>Änderungsprotokoll</translation>
    </message>
    <message>
        <source>  - Initial Sailfish Solar Compass MVP with offline solar position, sunrise/sunset bearings, and golden/blue hour windows</source>
        <translation>  - Erster Sailfish-Sonnenkompass-MVP mit Offline-Sonnenstand, Sonnenauf- und -untergangspeilungen sowie goldenen und blauen Stunden</translation>
    </message>
    <message>
        <source>License and attribution</source>
        <translation>Lizenz und Namensnennung</translation>
    </message>
    <message>
        <source>Solar Compass is released under the MIT License. Copyright (c) 2026 Timo Sulg.</source>
        <translation>Sonnenkompass wird unter der MIT-Lizenz veröffentlicht. Copyright (c) 2026 Timo Sulg.</translation>
    </message>
    <message>
        <source>Solar position formulas and the embedded city database are a minimal vendored subset of solunatus 0.2.0 (https://github.com/FunKite/solunatus), MIT License, Copyright (c) 2025 Michael A. McLarney. The subset is patched for this project. Full license and notice texts are packaged with the app.</source>
        <translation>Die Sonnenstandformeln und die eingebettete Städtedatenbank stammen aus einem minimalen, für dieses Projekt angepassten Auszug von solunatus 0.2.0 (https://github.com/FunKite/solunatus), MIT-Lizenz, Copyright (c) 2025 Michael A. McLarney. Die vollständigen Lizenz- und Hinweistexte sind in der App enthalten.</translation>
    </message>
</context>
<context>
    <name>CompassDial</name>
    <message>
        <source>below horizon</source>
        <translation>unter dem Horizont</translation>
    </message>
    <message>
        <source>above horizon</source>
        <translation>über dem Horizont</translation>
    </message>
    <message>
        <source>Loading…</source>
        <translation>Wird geladen…</translation>
    </message>
</context>
<context>
    <name>CompassPage</name>
    <message>
        <source>Sun always above threshold</source>
        <translation>Sonne immer über dem Schwellenwert</translation>
    </message>
    <message>
        <source>Sun always below threshold</source>
        <translation>Sonne immer unter dem Schwellenwert</translation>
    </message>
    <message>
        <source>Threshold not crossed</source>
        <translation>Schwellenwert nicht überschritten</translation>
    </message>
    <message>
        <source>Only touches threshold</source>
        <translation>Berührt Schwellenwert nur</translation>
    </message>
    <message>
        <source>Crosses midnight</source>
        <translation>Überschreitet Mitternacht</translation>
    </message>
    <message>
        <source>No daily solar noon</source>
        <translation>Kein täglicher Sonnenhöchststand</translation>
    </message>
    <message>
        <source>Unavailable</source>
        <translation>Nicht verfügbar</translation>
    </message>
    <message>
        <source>Morning blue hour</source>
        <translation>Morgendliche blaue Stunde</translation>
    </message>
    <message>
        <source>Morning golden hour</source>
        <translation>Morgendliche goldene Stunde</translation>
    </message>
    <message>
        <source>Evening golden hour</source>
        <translation>Abendliche goldene Stunde</translation>
    </message>
    <message>
        <source>Evening blue hour</source>
        <translation>Abendliche blaue Stunde</translation>
    </message>
    <message>
        <source>Select location</source>
        <translation>Ort auswählen</translation>
    </message>
    <message>
        <source>Switch date</source>
        <translation>Datum ändern</translation>
    </message>
    <message>
        <source>Jump to Now</source>
        <translation>Zum Jetzt springen</translation>
    </message>
    <message>
        <source>About</source>
        <translation>Über</translation>
    </message>
    <message>
        <source>Solar Compass</source>
        <translation>Sonnenkompass</translation>
    </message>
    <message>
        <source>Calculating solar schedule…</source>
        <translation>Sonnenzeitplan wird berechnet…</translation>
    </message>
    <message>
        <source>Selected time does not exist in this time zone; using %1 (%2)</source>
        <translation>Die gewählte Zeit existiert in dieser Zeitzone nicht; verwende %1 (%2)</translation>
    </message>
    <message>
        <source>Selected time occurs twice; using first occurrence %1 (%2)</source>
        <translation>Die gewählte Zeit kommt zweimal vor; verwende das erste Vorkommen %1 (%2)</translation>
    </message>
    <message>
        <source>Current time occurs twice; using first occurrence %1 (%2)</source>
        <translation>Die aktuelle Zeit kommt zweimal vor; verwende das erste Vorkommen %1 (%2)</translation>
    </message>
    <message>
        <source>Current time occurs twice; using second occurrence %1 (%2)</source>
        <translation>Die aktuelle Zeit kommt zweimal vor; verwende das zweite Vorkommen %1 (%2)</translation>
    </message>
    <message>
        <source>Live</source>
        <translation>Live</translation>
    </message>
    <message>
        <source>Live mode active</source>
        <translation>Live-Modus aktiv</translation>
    </message>
    <message>
        <source>Reset to Now</source>
        <translation>Auf Jetzt zurücksetzen</translation>
    </message>
    <message>
        <source>Time zone: %1</source>
        <translation>Zeitzone: %1</translation>
    </message>
    <message>
        <source>Time of day</source>
        <translation>Tageszeit</translation>
    </message>
    <message>
        <source>Schedule</source>
        <translation>Zeitplan</translation>
    </message>
    <message>
        <source>Sunrise</source>
        <translation>Sonnenaufgang</translation>
    </message>
    <message>
        <source>Sunset</source>
        <translation>Sonnenuntergang</translation>
    </message>
    <message>
        <source>Solar noon</source>
        <translation>Sonnenmittag</translation>
    </message>
    <message>
        <source>Azimuths relative to True North • Offline calculations</source>
        <translation>Azimut relativ zu Wahr Nord • Offline-Berechnungen</translation>
    </message>
</context>
<context>
    <name>CoverPage</name>
    <message>
        <source>Morning blue hour</source>
        <translation>Morgendliche blaue Stunde</translation>
    </message>
    <message>
        <source>Morning golden hour</source>
        <translation>Morgendliche goldene Stunde</translation>
    </message>
    <message>
        <source>Evening golden hour</source>
        <translation>Abendliche goldene Stunde</translation>
    </message>
    <message>
        <source>Evening blue hour</source>
        <translation>Abendliche blaue Stunde</translation>
    </message>
    <message>
        <source>Loading schedule…</source>
        <translation>Zeitplan wird geladen…</translation>
    </message>
    <message>
        <source>Schedule unavailable</source>
        <translation>Zeitplan nicht verfügbar</translation>
    </message>
    <message>
        <source>Now: %1</source>
        <translation>Jetzt: %1</translation>
    </message>
    <message>
        <source>Next: %1</source>
        <translation>Als Nächstes: %1</translation>
    </message>
    <message>
        <source>No light window today</source>
        <translation>Kein Lichtfenster heute</translation>
    </message>
    <message>
        <source>Solar Compass</source>
        <translation>Sonnenkompass</translation>
    </message>
    <message>
        <source>Choose a location</source>
        <translation>Ort auswählen</translation>
    </message>
    <message>
        <source>Live</source>
        <translation>Live</translation>
    </message>
    <message>
        <source>Selected</source>
        <translation>Ausgewählt</translation>
    </message>
    <message>
        <source>below horizon</source>
        <translation>unter dem Horizont</translation>
    </message>
    <message>
        <source>above horizon</source>
        <translation>über dem Horizont</translation>
    </message>
    <message>
        <source>Loading…</source>
        <translation>Wird geladen…</translation>
    </message>
    <message>
        <source>Sun unavailable</source>
        <translation>Sonnenstand nicht verfügbar</translation>
    </message>
</context>
<context>
    <name>LocationsPage</name>
    <message>
        <source>Location permission denied</source>
        <translation>Standortberechtigung verweigert</translation>
    </message>
    <message>
        <source>Location lookup timed out</source>
        <translation>Standortsuche hat das Zeitlimit überschritten</translation>
    </message>
    <message>
        <source>Location unavailable</source>
        <translation>Standort nicht verfügbar</translation>
    </message>
    <message>
        <source>Device time zone unavailable</source>
        <translation>Gerätezeitzone nicht verfügbar</translation>
    </message>
    <message>
        <source>Use current location (GPS)</source>
        <translation>Aktuellen Standort verwenden (GPS)</translation>
    </message>
    <message>
        <source>Save current location</source>
        <translation>Aktuellen Ort speichern</translation>
    </message>
    <message>
        <source>Reset saved locations</source>
        <translation>Gespeicherte Orte zurücksetzen</translation>
    </message>
    <message>
        <source>Select location</source>
        <translation>Ort auswählen</translation>
    </message>
    <message>
        <source>Current: %1 • %2</source>
        <translation>Aktuell: %1 • %2</translation>
    </message>
    <message>
        <source>Cancel</source>
        <translation>Abbrechen</translation>
    </message>
    <message>
        <source>Locating…</source>
        <translation>Ort wird bestimmt…</translation>
    </message>
    <message>
        <source>Search city offline, e.g. Berlin</source>
        <translation>Stadt offline suchen, z. B. Berlin</translation>
    </message>
    <message>
        <source>Searching cities…</source>
        <translation>Städte werden gesucht…</translation>
    </message>
    <message>
        <source>No matching cities. Search uses accents as written (e.g. Zürich).</source>
        <translation>Keine passenden Städte. Die Suche verlangt Akzente wie geschrieben (z. B. Zürich).</translation>
    </message>
    <message>
        <source>Saved locations</source>
        <translation>Gespeicherte Orte</translation>
    </message>
    <message>
        <source>Saved locations data is corrupt: </source>
        <translation>Daten der gespeicherten Orte sind beschädigt: </translation>
    </message>
    <message>
        <source>No saved locations yet. Save the current location from the menu.</source>
        <translation>Noch keine gespeicherten Orte. Speichern Sie den aktuellen Ort über das Menü.</translation>
    </message>
    <message>
        <source>Rename</source>
        <translation>Umbenennen</translation>
    </message>
    <message>
        <source>Delete</source>
        <translation>Löschen</translation>
    </message>
    <message>
        <source>Save</source>
        <translation>Speichern</translation>
    </message>
    <message>
        <source>Location name</source>
        <translation>Ortsname</translation>
    </message>
    <message>
        <source>e.g. My photopoint</source>
        <translation>z. B. Mein Fotopunkt</translation>
    </message>
    <message>
        <source>Rename location</source>
        <translation>Ort umbenennen</translation>
    </message>
    <message>
        <source>Reset</source>
        <translation>Zurücksetzen</translation>
    </message>
    <message>
        <source>This permanently removes all saved locations and replaces corrupt saved data with an empty list.</source>
        <translation>Dadurch werden alle gespeicherten Orte dauerhaft entfernt und beschädigte Daten durch eine leere Liste ersetzt.</translation>
    </message>
</context>
<context>
    <name>StartupLocationPage</name>
    <message>
        <source>Cancel</source>
        <translation>Abbrechen</translation>
    </message>
    <message>
        <source>Cancel location lookup</source>
        <translation>Standortsuche abbrechen</translation>
    </message>
    <message>
        <source>Choose a location first.</source>
        <translation>Bitte zuerst einen Ort auswählen.</translation>
    </message>
    <message>
        <source>Choose location</source>
        <translation>Ort auswählen</translation>
    </message>
    <message>
        <source>City search is unavailable. Try again or use another option below.</source>
        <translation>Die Stadtsuche ist nicht verfügbar. Versuchen Sie es erneut oder nutzen Sie eine andere Option unten.</translation>
    </message>
    <message>
        <source>Continue with Berlin</source>
        <translation>Mit Berlin fortfahren</translation>
    </message>
    <message>
        <source>Continue with Berlin as last resort</source>
        <translation>Als letzten Ausweg mit Berlin fortfahren</translation>
    </message>
    <message>
        <source>Could not save the location. Check available storage and try again.</source>
        <translation>Der Ort konnte nicht gespeichert werden. Prüfen Sie den verfügbaren Speicher und versuchen Sie es erneut.</translation>
    </message>
    <message>
        <source>Could not use this location. Try again or choose another location.</source>
        <translation>Dieser Ort konnte nicht verwendet werden. Versuchen Sie es erneut oder wählen Sie einen anderen Ort.</translation>
    </message>
    <message>
        <source>If you cannot determine a location, continue with Berlin. Berlin will be saved as your active location.</source>
        <translation>Wenn Sie keinen Ort bestimmen können, fahren Sie mit Berlin fort. Berlin wird als aktiver Ort gespeichert.</translation>
    </message>
    <message>
        <source>Last resort</source>
        <translation>Letzter Ausweg</translation>
    </message>
    <message>
        <source>Locating…</source>
        <translation>Ort wird bestimmt…</translation>
    </message>
    <message>
        <source>Location is unavailable. Check Positioning in Sailfish Settings, then tap Retry.</source>
        <translation>Der Standort ist nicht verfügbar. Prüfen Sie die Ortung in den Sailfish-Einstellungen und tippen Sie dann auf Wiederholen.</translation>
    </message>
    <message>
        <source>Location lookup cancelled. Tap Retry or choose a city below.</source>
        <translation>Die Standortsuche wurde abgebrochen. Tippen Sie auf Wiederholen oder wählen Sie unten eine Stadt.</translation>
    </message>
    <message>
        <source>Location lookup timed out. Tap Retry or choose a city below.</source>
        <translation>Die Standortsuche hat zu lange gedauert. Tippen Sie auf Wiederholen oder wählen Sie unten eine Stadt.</translation>
    </message>
    <message>
        <source>Location permission is denied. Enable Positioning for Solar Compass in Sailfish Settings, then tap Retry.</source>
        <translation>Die Standortberechtigung wurde verweigert. Aktivieren Sie Ortung für Sonnenkompass in den Sailfish-Einstellungen und tippen Sie dann auf Wiederholen.</translation>
    </message>
    <message>
        <source>No matching cities. Search uses accents as written (e.g. Zürich).</source>
        <translation>Keine passenden Städte. Die Suche verlangt Akzente wie geschrieben (z. B. Zürich).</translation>
    </message>
    <message>
        <source>No saved locations yet.</source>
        <translation>Noch keine gespeicherten Orte.</translation>
    </message>
    <message>
        <source>Retry</source>
        <translation>Wiederholen</translation>
    </message>
    <message>
        <source>Saved locations</source>
        <translation>Gespeicherte Orte</translation>
    </message>
    <message>
        <source>Saved locations could not be updated.</source>
        <translation>Gespeicherte Orte konnten nicht aktualisiert werden.</translation>
    </message>
    <message>
        <source>Saved locations data is corrupt. You can still choose a city, retry GPS, or continue with Berlin.</source>
        <translation>Die Daten der gespeicherten Orte sind beschädigt. Sie können trotzdem eine Stadt wählen, GPS erneut versuchen oder mit Berlin fortfahren.</translation>
    </message>
    <message>
        <source>Search city offline, e.g. Berlin</source>
        <translation>Stadt offline suchen, z. B. Berlin</translation>
    </message>
    <message>
        <source>Searching cities…</source>
        <translation>Städte werden gesucht…</translation>
    </message>
    <message>
        <source>Select or locate a place</source>
        <translation>Ort auswählen oder bestimmen</translation>
    </message>
    <message>
        <source>The device time zone is unavailable. Set a time zone in Sailfish Settings, then tap Retry.</source>
        <translation>Die Gerätezeitzone ist nicht verfügbar. Legen Sie eine Zeitzone in den Sailfish-Einstellungen fest und tippen Sie dann auf Wiederholen.</translation>
    </message>
    <message>
        <source>This location could not be used. Try again or choose another location.</source>
        <translation>Dieser Ort konnte nicht verwendet werden. Versuchen Sie es erneut oder wählen Sie einen anderen Ort.</translation>
    </message>
    <message>
        <source>Use current location (GPS)</source>
        <translation>Aktuellen Standort verwenden (GPS)</translation>
    </message>
    <message>
        <source>We try your current location first. You can also search offline, pick a saved location, or continue with Berlin as a last resort.</source>
        <translation>Wir versuchen zuerst, Ihren aktuellen Standort zu bestimmen. Sie können auch offline suchen, einen gespeicherten Ort wählen oder als letzten Ausweg mit Berlin fortfahren.</translation>
    </message>
</context>
</TS>
