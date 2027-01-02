# Harbour packaging and Sailfish build notes

Reference for Sailfish OS (Harbour / Jolla Store) packaging and build constraints.

## RPM file naming

Format: `harbour-NAME-VERSION-RELEASE.ARCHITECTURE.rpm` (max 100 chars).
`NAME` lowercase `a-z0-9._-`, starts alphanumeric, prefixed `harbour-`.
`VERSION` digits/dots (`major[.minor][.patch]`); `RELEASE` digits/underscores/dots.
Architectures: `aarch64`, `armv7hl`, `i486`, `noarch`. MVP supports `aarch64` devices.

## App identity checklist

| What | Where |
| --- | --- |
| package name | `rpm/harbour-solarcompass.spec` → `Name: harbour-solarcompass` |
| binary name | `harbour-solarcompass.pro` → `TARGET = harbour-solarcompass` |
| main QML | `qml/harbour-solarcompass.qml` |
| desktop | `harbour-solarcompass.desktop` (`Exec`, `Icon`, `Name`, `[X-Sailjail]`) |
| icons | `icons/<size>/harbour-solarcompass.png` (86/108/128/172) |
| translations | `translations/harbour-solarcompass.ts`, `translations/harbour-solarcompass-de.ts`, `translations/harbour-solarcompass-de.qm` |
| app license | `LICENSE` (MIT, packaged as `/usr/share/harbour-solarcompass/LICENSE`) |
| About identity | `qml/pages/AboutPage.qml` package/version `harbour-solarcompass 0.1-1` and changelog matching spec `Version`/`Release` and `%changelog` |
| cover | `qml/cover/CoverPage.qml` wired as `ApplicationWindow.cover` and listed in `DISTFILES` |
| runtime org/app | `setOrganizationName("org.timgluz")`, `setApplicationName("harbour-solarcompass")` set **before** constructing `SolarController` |

`[X-Sailjail]` uses `OrganizationName=org.timgluz`,
`ApplicationName=harbour-solarcompass`, `Permissions=Location` only (no `Internet`).
`Permissions` is semicolon-separated when multiple; `Location` maps to Positioning.

## Build and validation

```sh
task deps            # host cargo fetch (network once)
task test            # cargo test --workspace --locked --offline
task lint            # cargo fmt --check + clippy -D warnings (offline)
task smoke           # host C++ bridge (ffi-test) + state tests + identifiers
task i18n            # offline translation and identifier checks
task engine:setup    # one-time SDK engine setup (Rust i686 host + aarch64 target + cross wrappers)
task engine:deps     # optional: warm engine Cargo cache (network once)
task engine:rust     # cross-build core + FFI staticlib for aarch64
task build           # sfdk build --prepare (clean git tree; commit first)
task check           # sfdk check (Harbour + rpmlint) after final RPM build
task deploy          # install RPM, kill/relaunch app on device
```

- CI (`.github/workflows/ci.yml`) runs the same host `task` commands and a
  two-step Sailfish platform SDK container build: `scripts/ci/build-rust.sh`
  cross-compiles the Rust FFI staticlib, then `scripts/ci/build-rpm.sh` runs
  `mb2` from `apps/sailfish/`, checks the `.ts` catalogs are unchanged, runs
  `rpmvalidation` on the RPM, and verifies the artifact. Container CI does not
  run the full `sfdk check` rpmspec suite; local `task check` remains the
  full-SDK Harbour + rpmlint + rpmspec validation path.
- `engine-build.sh` stages `Cargo.toml`, `Cargo.lock`, `core/`, and
  `apps/sailfish/rust/` into `/home/mersdk/ws-rust`, **preserving `$WS/target`**.
  It builds with `CARGO_TARGET_DIR=$WS/target` and copies
  `$WS/target/aarch64-unknown-linux-gnu/release/libsolar_sailfish_ffi.a` to
  `apps/sailfish/rust/target/aarch64-unknown-linux-gnu/release/` and
  `$WS/apps/sailfish/rust/include` (generated from
  `solar-sailfish-ffi/src/lib.rs.h`) to `apps/sailfish/rust/include/`.
- First engine build may fetch crates inside the engine; run `task engine:deps`
  once if you want to keep later builds offline-friendly.
- `harbour-solarcompass.pro` links the prebuilt staticlib with
  `-ldl -lpthread -lrt -lm` and includes `rust/include`. All QML files must be
  listed in `DISTFILES`. `sailfishapp_i18n` runs `lupdate` during builds and may
  dirty `.ts` files; final German translations must contain real strings and no
  `type="unfinished"`.
- **Nested monorepo build risk:** `sfdk build --prepare` is run from
  `apps/sailfish/`. If the SDK archives the git root instead of this directory and
  breaks `%setup -q -n %{name}-%{version}` or qmake paths, apply the documented
  fallback: adjust the spec `%setup`/subdirectory or add an explicit archive
  staging step so the nested project builds deterministically, then update these
  notes and task 4.5/7.2.
- The spec packages the app `LICENSE` plus `THIRD_PARTY_NOTICES.md` and
  `LICENSE-SOLUNATUS` (sourced from files in `apps/sailfish/`, the nested
  archive directory) under `%{_datadir}/harbour-solarcompass/` for MIT
  attribution. Do not add sibling leftovers (`libkeepalive`, `WASSERSPIEGEL_API`).
- About page release upkeep: bump spec `Version`/`Release` and `%changelog`
  together with the package/version and changelog text in
  `qml/pages/AboutPage.qml`; final checks compare the displayed identity and
  newest highlights with the built RPM. External links use
  `Qt.openUrlExternally` under `Permissions=Location` only; verify both exact
  URLs from a normal launcher start of the installed RPM under Sailjail.
- Qt target is 5.6.3: avoid Qt 5.7+ APIs and cast 64-bit FFI epoch integers to
  `qlonglong` before wrapping in `QVariant`/`QVariantMap`.

## Localization and identifier maintenance

- User-facing text is QML `qsTr` only; `components/SolarText.qml` owns shared
  reason/warning/window/error mappings and the plural search-count label. Raw
  Rust/C++ diagnostic `error_message` text is never bound to QML.
- Stable tokens, settings keys, trace events, model fields, colors, and theme
  icon URLs are centralized in `src/solarids.h/.cpp` and exposed to QML via the
  `appConstants` context property. `task smoke` builds and runs
  `identifiers_smoke` with `-Wswitch-enum -Werror=switch-enum`; keep existing
  token/key values byte-identical for settings and wire compatibility.
- Refresh both tracked catalogs in the SDK/Qt environment from `apps/sailfish`
  with `lupdate -no-obsolete qml -ts translations/harbour-solarcompass.ts translations/harbour-solarcompass-de.ts`;
  keep real German formal *Sie* translations including `<numerusform>` plural
  forms and zero `unfinished` markers in the German catalog. The base catalog
  remains the unfinished source template.
- Run offline `task i18n` (checker `--self-test` plus repository check): it
  rejects hard-coded QML/C++ user text, raw `error_message` bindings, inline
  status/window/icon/color literals, `toFixed` display formatting, unfinished or
  empty German translations, missing plural forms, and catalog/source drift.
- After committing catalogs, a clean `task build` must leave both `.ts` files
  unchanged; verify English and German UI on device including both cover sizes
  and existing `settings.ini` reload compatibility.

## Cover page notes

- `harbour-solarcompass.qml` sets `cover: Qt.resolvedUrl("cover/CoverPage.qml")`.
  The cover selects light windows by UTC instants (`startEpochMs`/`endEpochMs`
  and `selectedEpochMs`; current `[start, end)` then earliest later start) via
  the Qt-free `solarstate` helper and `state_smoke` boundary/DST tests.
- `Cover.Active` calls `refreshLiveForCover()` for a live snapshot without
  KeepAlive or a background timer; scrubbed state is preserved. The no-location
  placeholder precedes all solar content, and loading/error/no-window states are
  distinct. The reset cover action is enabled only when resolved and scrubbed,
  resets in place, and keeps the live timer stopped until foreground resume.
- Keep `Permissions=Location` only; the cover is offline and adds no persistence
  or runtime dependency.

## Signing and deploy

Use a 3072-bit RSA GPG key (the SDK engine's gpg2 2.0.4 cannot use ed25519).
Import the signing key into the build engine container, configure
`package.signing-user` and optional passphrase file via `sfdk config`, then:

```sh
sfdk -c no-fix-version build --prepare --sign
rpm -K RPMS/harbour-solarcompass-*.rpm
```

`task deploy` copies the RPM to the device, installs via `pkcon install-local`,
kills the old process, and launches with `invoker`. After installing any new
Sailjail permission, relaunch the app; after `pkcon install-local`, never assume
the old process was replaced (single-instance invoker). Set `DEVICE` or
`JOLLA_SSH_PASSWORD` via environment, never commit secrets.

GitHub releases are built and published by `.github/workflows/release.yml` on
`v*` tags or manual dispatch. The workflow validates the tag against
`apps/sailfish/rpm/harbour-solarcompass.spec`, builds and Harbour-validates the
RPM in the pinned SDK container, signs it when the `HARBOUR_SIGNING_KEY`
Actions secret is configured, uploads the RPM artifact, and creates/updates a
`Solar Compass X.Y.Z` release with notes from `%changelog`. Without the secret
the package is published unsigned.

See also: https://docs.sailfishos.org/Develop/Apps/Harbour/

## Verified build & device notes (2026-12-31)

- Nested `task -d apps/sailfish build` (`sfdk build --prepare` from `apps/sailfish`)
  works with this monorepo layout; it archives the nested app directory and finds the
  prebuilt `rust/target/aarch64-unknown-linux-gnu/release/libsolar_sailfish_ffi.a` and
  `rust/include/` (gitignored). Keep the fallback above documented for other SDK versions.
- First build/check passed: `RPMS/harbour-solarcompass-0.1-1.aarch64.rpm`,
  Harbour validation + rpmlint 0 errors/0 warnings, 50 German translations finished
  (0 unfinished).
- Device deploy (`defaultuser@192.168.2.15`, aarch64) installs, relaunches via
  `invoker -n --type=silica-qt5 /usr/bin/harbour-solarcompass`, and runs with no QML
  errors in journalctl.
- A deliberately corrupt `settings.ini` (invalid active location + non-JSON
  `saved_locations_json`) was left byte-identical after launch (SHA-256 unchanged), and
  the app still launched without QML errors; this historical Berlin fallback is now
  superseded by the GPS-first startup flow below (corrupt saved data is still preserved
  until explicit reset).
- QML gotcha found on device: `DatePickerDialog` in `Sailfish.Silica 1.0` has no
  `title` property and `year`/`month`/`day` are read-only; set writable `date` to a
  local-noon JS Date for the initial selection, and read `year`/`month`/`day` on accept.

## Device UI acceptance checks (2026-12-31, unlocked Jolla Phone 2026)

Verified by touch injection and screenshots on device:
- Main dial renders cardinal ticks, four light-window wedges, radial sun indicator
  (solid above horizon, manually dashed when below horizon), center azimuth/elevation,
  slider, schedule with sunrise/sunset bearings, solar noon, all four windows and True North
  footer; vertical scrolling works.
- Slider drag updates time, azimuth/elevation, below-horizon style, and leaves schedule
  unchanged; horizontal slider drag vs flickable works.
- Pull-down menu opens; `Select location`, `Switch date` and `Jump to Now` work.
- Locations page: GPS request shows disabled button + Cancel + Locating and adopted a fix
  (device zone `Europe/Berlin`, active location persisted); offline search for `Berlin`
  returns `Berlin, DE / Europe/Berlin` and selects/pops back; save current location dialog
  works, saved list shows edit/delete icon buttons, rename (including active saved name)
  and delete update `settings.ini`; saved selection pops back and updates header.
- DatePickerDialog opens at current selected date, selecting Dec 30 + Accept updates header
  date and schedule while keeping selected minute; Jump to Now restores current date/time.
- Keyboard hides after dialog accept once field focus is cleared.
- Restart restores active location from `settings.ini`; corrupt settings file remained
  byte-identical and app launched safely (see earlier note).

Not automated/remaining for manual pass: GPS permission-denied, lookup timeout and
in-flight page-exit cancellation paths, and toggling airplane mode on the device.

## Review hardening notes (2026-12-31)

- Settings now write a complete temp INI (`settings.ini.tmp`) and atomically
  rename it over `settings.ini`; active + saved changes commit together, failed
  writes leave in-memory state unchanged, and selecting a location keeps the
  picker open on write failure. Malformed/missing active coordinates now open the
  GPS-first startup flow instead of silently falling back to Berlin.
- DST notices distinguish spring-forward gaps, fall-back ambiguous times, and
  Jump to Now explicit instants; each shows the resolved local time and UTC offset.
- `task deploy` selects the latest non-debug RPM, pipes `JOLLA_SSH_PASSWORD` via
  stdin, matches `/usr/bin/harbour-solarcompass` by anchored command line (not the
  15-char process name), and verifies the old process exited before launch.
- Engine scripts create `cross-tools/bin`, chown workspace parent dirs, handle
  `grep` under `pipefail`, and `engine:rust` verifies setup in the engine.

## Live current-time mode device checks (2026-12-31)

Verified on device:
- Fresh launch enters live mode (`• Live` visible) at active location's current time.
- Minute timer tick advanced 13:26 → 13:27 and updated sun azimuth/elevation while live.
- Tapping/dragging slider exits live mode: `Live` hides and inline `Reset to Now` button appears; tapping Reset returns to current time (13:26) with `Live` restored.
- Background/resume while live refreshed to current time (13:27 → 13:28) with timer paused while inactive.
- Location change while live (Berlin → Tokyo) jumped to Tokyo's current local date/time (21:28) and schedule with Live retained.
- Location change while scrubbed (Tokyo → Berlin) preserved selected wall-clock time (14:36), recalculated Berlin schedule, and kept Reset to Now visible.
- DST occurrence metadata (unique vs first/second overlap) and skipped-date errors are covered by core/FFI host tests; German translation catalog has 0 unfinished entries. Manual device date-flip for DST overlap/German locale was not exercised.


## GPS-first startup device checks (2026-12-31)

Verified on device:
- Fresh launch with no `settings.ini` opened `StartupLocationPage` (no dial or Berlin
  calculations) and auto-requested GPS once when the page was visible/active. A fresh
  fix persisted `Current location` + device zone, entered live main mode, and issued one
  day request/timer. Trace: `gps_request_start auto`, `day_request`, `live_timer_start`,
  `gps_request_result success`.
- Stored Berlin relaunch opened live main directly; trace showed `day_request` and
  `live_timer_start` with no `gps_request_start`.
- Temporarily disabling the GeoClue D-Bus services produced localized
  `Location is unavailable...` error with Retry/fallbacks. Restoring the provider and
  tapping Retry started a fresh request and completed into live main mode.
- Saved Tallinn entry appeared under Saved locations without an active location,
  selection persisted Tallinn + `Europe/Tallinn` and entered live main mode, preserving
  the saved JSON. Corrupt active data still showed the saved list; corrupt saved JSON
  stayed `not-json` while Continue with Berlin persisted Berlin as active.
- Backgrounding during pending startup GPS via the home gesture cancelled the request;
  returning showed localized `Location lookup cancelled...` + Retry with no settings
  persisted and no automatic retry.
- `Continue with Berlin` persisted Berlin (`52.52, 13.405`, `Europe/Berlin`) and
  entered live main mode; next launch used stored Berlin directly.
- Failed write (temporarily read-only config directory) stayed on the startup page with
  localized `Could not save the location...` + Retry; trace showed `persist_failure`
  and no day/timer events. Directory permissions restored; relaunch still opened
  startup flow.
- Startup header description was shortened to fit Silica `PageHeader` without clipping;
  German catalog has 0 unfinished entries.
- Explicit `Cancel` during a pending startup GPS lookup left the startup page open with
  localized `Location lookup cancelled...` + Retry and no settings persisted.
- Temporarily revoking the `Location` grant through `org.sailfishos.sailjaild1`
  (`SetGrantedPermissions`) and relaunching produced localized Settings/Retry guidance
  without crashing; restoring the grant and relaunching auto-GPS success persisted
  `Current location` again. (Permission changes require relaunch because the running
  Sailjail profile keeps the old grant.)
- Startup offline search with the on-screen keyboard open worked (typed `v`, selected
  `Vancouver, WA, US` from results); keyboard hid after page transition and active
  location/time zone persisted. German locale startup and main screens were verified
  visually (`Ort auswählen`, formal `Sie` labels, `Sonnenkompass`).
- Manual LocationsPage regression: pull-down `Select location` opened normally, empty
  saved list displayed cleanly after the empty `saved_locations_json` fix (previously
  empty QSettings value was misclassified as corrupt), and manual `Use current location
  (GPS)` completed/persisted. Saved selection and search share the controller APIs.

Not manually exercised: fresh Sailjail permission prompt (grant via system prompt) and
screen-reader accessibility activation. Device trace output used
`SOLARCOMPASS_TRACE_STARTUP=1` with direct `sailjail -- /usr/bin/harbour-solarcompass
>/tmp/trace.log 2>&1 &`; `qInfo` output was not visible through the invoker/booster
launch path, so trace uses flushed `stderr`.

## About page build and device checks (2026-12-31)

- `task -d apps/sailfish build` produced `harbour-solarcompass-0.1-1.aarch64.rpm`;
  `task check` passed Harbour validation and rpmlint with 0 errors/0 warnings.
  Packaged `/usr/share/harbour-solarcompass/` contains `LICENSE`,
  `THIRD_PARTY_NOTICES.md`, `LICENSE-SOLUNATUS`, `qml/pages/AboutPage.qml`, and
  `translations/harbour-solarcompass-de.qm`; packaged desktop keeps
  `Permissions=Location` only; packaged identity `harbour-solarcompass 0.1-1`
  and `%changelog` match the About page.
- `lupdate` updated both tracked catalogs during the build and left them
  unchanged in the clean tree; German catalog has 0 unfinished entries.
- Deployed with `task deploy` (via direnv-loaded `JOLLA_SSH_PASSWORD`), launched
  from the home-screen icon under Sailjail (Base + Location profiles only).
  Pull-down menu shows `About`; About page renders description, offline limits,
  `harbour-solarcompass 0.1-1`, privacy, links, changelog, and attribution.
- Live-mode Back: opened About at 17:30 and returned with the inner back swipe at
  17:32; main stayed `Live` with current local time and same location.
- Scrubbed Back: slider set to 08:24 (`Reset to Now` visible), opened About and
  returned; screenshot was byte-identical with same date/time/location.
- Links: `Source code and releases (GitHub)` opened the external browser at
  `github.com/wasserspiegelinfo/solar-compass`; `Roadmap and feedback (GitHub
  Issues)` opened the repository Issues page, with `Permissions=Location` only.
- German locale (`LANG=de_DE.UTF-8 LANGUAGE=de` via `sailjail --`) showed `Über`,
  `Offline-Grenzen`, `Datenschutz`, `Änderungsprotokoll`, and translated
  attribution/privacy text with no unfinished placeholders.
- Follow-up issue #23 notes that the minimized app still shows the generic
  `Default cover` placeholder; no cover page is included in this change.

## Cover page device checks (2026-12-31)

- `task -d apps/sailfish build` and `task check` passed (Harbour + rpmlint 0
  errors/0 warnings); RPM contains `qml/cover/CoverPage.qml`, desktop keeps
  `Permissions=Location` only, and both tracked translation catalogs are
  unchanged after the build.
- Cover replaces `Default cover`: verified at the large app-switcher/card cover
  size and the small home cover size. With resolved location it shows location,
  date, time + `Live`/`Selected`, sun azimuth/elevation with above/below-horizon
  wording, current/next window (color swatch + title + time range) or
  `No light window today`; at 08:24 it showed `Now: Morning golden hour`
  `07:58 – 09:18`, and at 09:31 on Longyearbyen `2026-02-10` it showed
  `Jetzt: Morgendliche blaue Stunde` `09:07 – 10:13` (wrapped without clipping).
- Live activation refresh: minimized at 18:13 `Live`; activated the cover again
  at 18:14 without foregrounding the app and the snapshot updated to `18:14 · Live`
  with `251.9° · -15.0°`. Startup trace showed no extra `live_timer_start` on
  cover activation.
- Scrubbed state preserved: slider set to `08:24` (`Selected`), cover showed
  `08:24 · Selected` and the reset action; tapping the cover action reset in
  place to live/current time, disabled the action, did not foreground the app,
  and trace showed no timer start while minimized; foreground resume started the
  live timer and returned to live mode.
- No-location startup placeholder: backed up/removed `settings.ini`, launched
  through the app grid (GPS-first startup page), minimized and opened the cover;
  cover showed `Solar Compass` + `Choose a location` with no solar/window values.
  Settings restored afterward.
- German locale: verified `Sonnenkompass`, `Ausgewählt`, `Live`, `unter dem
  Horizont`, `Kein Lichtfenster heute`, and polar/main-schedule labels;
  `2026-02-10` Longyearbyen showed sunrise/sunset `Sonne immer unter dem
  Schwellenwert` with the morning blue window available.
- Polar checks via offline Longyearbyen: `2026-06-21` showed above-horizon sun
  and `always_above` reasons with cover `Kein Lichtfenster heute`; `2026-12-31`
  showed below-horizon sun and `always_below` with cover no-light-window;
  `2026-02-10` showed sunrise/sunset `always_below` while morning blue was
  available (cover shows the current window when scrubbed inside it). Exact-pole
  behavior remains covered by host fixtures (no manual coordinate entry UI).
- Local-date rollover: temporarily moved the device clock to cross local midnight
  while minimized (no foregrounding); cover activation triggered
  `day_request 2027-01-01` and displayed `2027-01-01 00:59 · Live` with new sun
  values, no stale window, and no timer start; device clock and original
  `settings.ini` restored afterward.
- Loading/error cover states were not separately captured on device because
  local day computation is near-instant; no-window was verified on polar dates.

## Live magnetic compass device probe and checks (2027-01-02)

- `task engine:rust`, `task build`, and `task check` passed for
  `harbour-solarcompass-0.1-1.aarch64.rpm`; Harbour + rpmlint reported 0 errors/0
  warnings, both tracked translation catalogs were unchanged after the clean
  rebuild (140 finished German strings, 0 unfinished), RPM `Requires` includes
  `qt5-qtdeclarative-import-sensors`, packaged desktop keeps
  `Permissions=Location` only, and packaged notices include WMM2025 attribution.
- Temporary probe run under Sailjail with `Permissions=Location` only (not
  shipped): `Compass` and `Accelerometer` are available. Stationary flat
  calibration started at `0.0000`; after a flat figure-8/rotation it rose to
  `0.6667` and the needle appeared with both `Sensor` and `Calibration` green.
  Relaunching a fresh process reset calibration to `0.0000` until movement
  again. Face-up flat accelerometer was about `(0.2, 1.5, 9.65)` m/s² (z
  positive, ~9° tilt); an upright ~56° posture was rejected by the 30° tilt
  threshold.
- Orientation handling uses `QScreen::angleBetween(primaryOrientation(),
  focusedWindow.contentOrientation())` (falling back to screen orientation) as
  the page-rotation correction, because QtSensors/sensorfw reports azimuth
  relative to the primary portrait top and an orientation-locked page must use
  its rendered content rotation. Final flat portrait north aligned the needle
  near the top/`MN` tick with Sensor/Calibration green. Tilting upright showed
  `Hold phone flat`, hid the needle, and kept layout stable; flat recovery
  restored the needle. Both 90° physical landscape rotations (UI orientation
  lock active) rotated the needle right/left consistently, and returning to
  portrait restored it near the top. A second-phone check earlier showed that a
  phone on a metal stand/near electronics can report a large azimuth skew even
  after figure-8; moving off the stand and recalibrating brought it close.
  Portrait and German locale (`Sonnenkompass`, `über dem Horizont`,
  `Kalibrierung`, `MN +3.7° O`, `Zeitplan`) were verified visually by
  screenshot; needle, 30° labels, sun glyph, wedges, status row, declination
  readout, and schedule render cleanly in dark ambience.
- Light ambience (Snow White) was verified: theme repaint updates the dial, sun
  glyph stays readable with its dark outline, and the MN tag/needle remain
  distinct. A blackout test location (89°, -121°) hid the MN tick/needle and
  showed `Declination unavailable`; a caution test location (82°, 87°) showed
  `MN +60.0° E` in highlight color with the MN tick/tag near 60° without
  colliding with the 60° bearing label and kept the needle hidden.
- Foreground lifecycle trace verified `compass_sensor_start`; navigating to
  About emitted `compass_sensor_stop` and returning to the main page emitted
  `compass_sensor_start`; backgrounding/app switcher also left the sensor
  stopped and showed the Solar Compass cover. No background sensor timer was
  started. About page visually verified the magnetic-compass scope, WMM2025
  validity window, local-sensor privacy, and remote-location alignment
  limitation. The probe/settings were restored after each test (original active
  location: 49.4826, 8.4468, Europe/Berlin).
- All planned device acceptance checks are recorded; calibration help/
  re-calibration diagnostics and nearby-metal guidance remain the documented
  follow-up change.

## Localization and identifier device checks (2027-01-02)

- `task test`, `task lint`, `task smoke` (bridge/state/identifiers), and `task i18n`
  (self-test + repository check) passed offline. `task build` and `task check`
  passed with 0 errors/0 warnings; lupdate/lrelease reported 153 finished German
  translations and 0 unfinished; a clean rebuild left both tracked catalogs
  unchanged; RPM contains `qml/components/SolarText.qml` and the German `.qm`,
  and packaged desktop keeps `Permissions=Location` only.
- English locale (`en_US.utf8`): main dial/schedule showed `1/2/27`, `1:46 PM`,
  `12:00 AM`/`11:59 PM`, `8:22 AM`, `198.1°`/`+15.7°`, `MN +3.7° E`; home cover
  card showed `1:50 PM`, `1/2/27`, `3:42 PM`,
  `Next: Evening golden hour`, localized `above horizon` and `Live`.
- German locale (`LANG=de_DE.UTF-8 LANGUAGE=de`): main dial/schedule showed
  `Sonnenkompass`, `02.01.27`, `13:47`, `00:00`/`23:59`, `08:22`, decimal comma
  (`198,3°`, `+15,6°`, `49,4826, 8,4468`), `MN +3,7° O`, `über dem Horizont`,
  `Sensor`/`Kalibrierung`, `Zeitplan`; home cover card showed
  `Als Nächstes: Abendliche goldene Stunde` wrapped in German and localized
  date/time/sun values.
- Locations search in German showed singular `Ergebnis: 1` (Berlin) and plural
  `Ergebnisse: 436` (query `a`); corrupt saved-locations data showed the
  localized `Die Daten der gespeicherten Orte sind beschädigt...` message and
  `Gespeicherte Orte zurücksetzen`; startup flow showed German locating/cancel/
  search/saved/last-resort labels; About page retained all German content.
  Existing `settings.ini` active/saved data loaded unchanged and was restored
  byte-identical after tests; no QML/runtime errors were logged.
- Tests altered the device settings/launch locale only temporarily; original
  `settings.ini` and normal app launch were restored.

## Move presentation logic to core device checks (2027-01-02)

- `task test`, `task lint`, `task smoke` (bridge/state/identifiers), `task i18n`
  (self-test + repository check), and `openspec validate
  move-presentation-logic-to-core --strict` passed offline. Clean `task build`
  after commit regenerated the aarch64 staticlib and RPM with `lupdate`/`lrelease`
  reporting 169 finished German translations and 0 unfinished; both tracked
  catalogs stayed byte-identical after the clean build. `task check` passed with
  validation succeeded and rpmlint 0 errors/0 warnings.
- English main/Locations/cover verified on device: `1/2/27`, `6:38 PM`, `12:00
  AM`/`11:59 PM`, `8:22 AM`/`4:38 PM` schedule, saved Berlin coordinates
  `52.5200, 13.4050` on LocationsPage, current coordinates
  `49.4826, 8.4468`, `MN +3.7° E`; cover showed `1/2/27`, `6:38 PM`,
  `260.8° · -22.2°`, `below horizon`, `No light window today`.
- German main/Locations/Startup/cover verified: `02.01.27`, `18:38`, `00:00`/
  `23:59`, `08:22` schedule, `52,5200, 13,4050` on LocationsPage and
  StartupLocationPage, `MN +3,7° O`, `unter dem Horizont`; cover showed
  `02.01.27`, `18:38`, `260,8° · -22,1°`, `unter dem Horizont`,
  `Kein Lichtfenster heute`.
- Dial visuals matched prior behavior in English and German: day/night arc,
  stars only in the night sector, weighted wedge colors/arrows, sun glyph,
  magnetic needle/MN tick, center readout, schedule icons, and status row all
  rendered; no QML runtime errors were logged.
- Same-day scrubbing test with `SOLARCOMPASS_TRACE_STARTUP=1`: the trace logged
  one `day_request 2027-01-02`; dragging the slider from 6:32 PM to 6:47 AM
  moved the sun marker from 255.0° to 108.4°, changed elevation/status to
  `Morning blue hour in 58 minutes`, and issued no additional day request.
- Independent declination refresh test (temporary clock, restored afterward):
  at 2029-12-31 23:40 UTC (local 2030-01-01 00:40) `MN +5.6° E` was shown; after
  moving to 2030-01-01 00:10 UTC (same local date 2030-01-01) the MN tick
  disappeared and the readout became `Declination unavailable` while the day,
  sun, and status stayed unchanged and the trace still had only the initial
  `day_request`.
- Edge states verified on device: Longyearbyen polar night showed a starry
  no-day-arc dial, solar noon plus untimed sunrise/sunset, and `Sun stays below
  the horizon all day`; Apia 2011-12-30 skipped date after date-picker selection
  showed `This date does not exist in the selected time zone.` in the error and
  status areas. Loading/rolled-over/empty-schedule gating transitions are covered
  by `state_smoke` and the Rust selection tests.
- Tests temporarily replaced `settings.ini` and the device clock (including a
  saved Berlin location for location-page checks); the original settings backup
  and current UTC clock were restored, the app relaunched normally, and no test
  settings/clock changes remain.

## Relative event status device checks (2027-01-02)

- `task test`, `task lint`, `task smoke` (bridge/state/identifiers), and
  `task i18n` passed offline; `task build` and `task check` passed with 0
  errors/0 warnings; lupdate/lrelease reported 171 finished German translations
  and 0 unfinished; a clean rebuild left both tracked catalogs unchanged; RPM
  contains `qml/components/ScheduleIcon.qml`.
- Live main screen showed the current window name with remaining time without a
  prefix (`Evening golden hour ends in 24 minutes` / `Abendliche goldene Stunde
  endet in 24 Minuten`), the `Live` indicator on
  the clock-time row, and Sensor/Calibration/declination compacted onto one row
  (long `Declination unavailable` also fits without clipping). The status row
  stays visible in live and scrubbed modes.
- Scrubbing updated the status live: `Morning golden hour` while inside the
  window, `Morning blue hour in 15 minutes` / `Morgendliche blaue Stunde in 15
  Minuten` before it, `Solar noon in 2 hours 31 minutes` at 09:59, `Solar noon
  in 1 minute` singular form, and `Evening blue hour ended 4 hours 46 minutes
  ago` late evening; tapping Reset returned to live. Live minute refresh moved
  4:28 PM to 4:29 PM while staying `Live` with the status updated.
- Inner dial day/night sky verified on device: the sunrise-to-sunset azimuth
  sector (passing through solar noon, here 125.6°→234.4° through south) is a
  yellow/gold gradient toward the inner-circle edge with no stars; the remaining
  night sector is dark navy with deterministic stars, while center readout
  contrast stays readable. Polar day/night fallback fills the whole circle with
  day/night sky when sunrise/sunset arcs are unavailable.
- Schedule rows are ordered Sunrise → Solar noon → Sunset with aligned icon/swatch
  and text columns, theme-aware mono icons, and solar-noon bearing shown as
  `180.0°` (core now includes solar-noon azimuth; host fixture verifies it
  matches sun position at the refined noon instant).
- Longyearbyen polar night (current date) showed `Die Sonne bleibt den ganzen
  Tag unter dem Horizont.`; temporarily moving the device clock to 2026-06-21
  showed polar day `Die Sonne bleibt den ganzen Tag über dem Horizont.` even
  with solar noon available. Setting location to Apia, clock to 2011-12-29, and
  selecting 2011-12-30 via the date picker showed `This date does not exist in
  the selected time zone.` All device clock/settings changes were restored
  afterwards (original active location and current time).
- DST checks on the installed app: spring-forward 2026-03-29 at 03:10 CEST showed
  `Morning blue hour in 3 hours 28 minutes`; scrubbing to 02:29 showed the
  gap notice resolving to `03:00 AM (UTC+02:00)` and status `in 3 hours 38
  minutes` (10 minutes later selected instant). Fall-back 2026-10-25 showed
  `2:30 AM` for both occurrences: first occurrence `UTC+02:00` had
  `Morning blue hour in 5 hours`, second occurrence `UTC+01:00` had
  `Morning blue hour in 4 hours`, confirming UTC-instant countdown changes
  despite identical wall time. Device clock was restored afterward.
- The `noEvents`/crosses-midnight-only unavailable wording is not reachable from
  real core day data on device (poles classify as polar day/night; other days
  have solar noon or an available event/window), so that synthetic reason is
  covered by `state_smoke`; device unavailable states were verified via polar
  day/night and skipped-date messages.
