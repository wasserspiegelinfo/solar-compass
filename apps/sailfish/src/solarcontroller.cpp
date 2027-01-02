#include "solarcontroller.h"
#include "solarids.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGeoCoordinate>
#include <QCoreApplication>
#include <QGeoPositionInfoSource>
#include <QGuiApplication>
#include <QLocale>
#include <QScreen>
#include <QStandardPaths>
#include <QTime>
#include <QTimeZone>
#include <QTimer>
#include <QWindow>
#include <QVariantMap>
#include <QtConcurrent>

#include <array>
#include <cmath>
#include <cstdio>

using namespace solarcompass;

namespace {

const int kGpsTimeoutMs = 15000;
const int kGpsRetryDelayMs = 500;
const qint64 kGpsMaxFixAgeMs = 30000;
const qint64 kGpsMaxFutureSkewMs = 5000;

QString fromRust(const rust::String &s) {
    return QString::fromStdString(std::string(s));
}

rust::String toRust(const QString &s) {
    return rust::String(s.toStdString());
}

QString fromToken(const char *token) {
    return QString::fromLatin1(token);
}

QString errorKindString(ErrorKind kind) {
    return fromToken(solarids::errorKindToken(kind));
}

QString errorDetailString(ErrorDetail detail) {
    return fromToken(solarids::errorDetailToken(detail));
}

QString indicatorString(TrustIndicator indicator) {
    return fromToken(solarids::trustIndicatorToken(indicator));
}

QString sensorReasonString(CompassSensorReason reason) {
    return fromToken(solarids::sensorReasonToken(reason));
}

QString warningString(CompassWarning warning) {
    return fromToken(solarids::warningToken(warning));
}

QString reasonString(AvailabilityReason reason) {
    return fromToken(solarids::availabilityReasonToken(reason));
}

QString resolutionKindString(TimeResolutionKind kind) {
    return fromToken(solarids::resolutionKindToken(kind));
}

QString occurrenceKindString(LocalOccurrence occurrence) {
    return fromToken(solarids::occurrenceToken(occurrence));
}

QString windowIdString(WindowId id) {
    return fromToken(solarids::windowIdToken(id));
}

QString formatShortTimeMinute(int minute) {
    const int m = qBound(0, minute, 1439);
    return QLocale().toString(QTime(m / 60, m % 60), QLocale::ShortFormat);
}

QString localizedRoundedDecimal(const FfiRoundedDecimal &value) {
    double scaled = static_cast<double>(value.units);
    for (uint32_t i = 0; i < value.places; ++i) {
        scaled /= 10.0;
    }
    if (value.negative) {
        scaled = -scaled;
        if (value.units == 0) {
            scaled = -0.0;
        }
    }
    return QLocale().toString(scaled, 'f', static_cast<int>(value.places));
}

QString localizedDegrees(const FfiRoundedDecimal &value) {
    return localizedRoundedDecimal(value) + QStringLiteral("°");
}

EventUiData eventFromFfi(const FfiEvent &event) {
    EventUiData out;
    out.available = event.available;
    out.hasReason = event.has_reason;
    if (event.has_reason) {
        out.reason = reasonString(event.reason);
        out.reasonValue = event.reason;
    }
    out.localTime = event.has_time ? formatShortTimeMinute(event.local_minute_of_day) : QString();
    out.azimuth = event.azimuth_deg;
    out.hasTime = event.has_time;
    out.epochMs = event.has_time ? static_cast<qint64>(event.instant_utc_ms) : 0;
    return out;
}

WindowUiData windowFromFfi(const FfiWindow &window) {
    WindowUiData out;
    out.id = windowIdString(window.id);
    out.idCode = window.id;
    out.available = window.available;
    out.hasReason = window.has_reason;
    if (window.has_reason) {
        out.reason = reasonString(window.reason);
        out.reasonValue = window.reason;
    }
    out.startTime = window.has_start ? formatShortTimeMinute(window.start.local_minute_of_day)
                                     : QString();
    out.endTime = window.has_end ? formatShortTimeMinute(window.end.local_minute_of_day)
                                 : QString();
    out.startAzimuth = window.start.azimuth_deg;
    out.endAzimuth = window.end.azimuth_deg;
    out.hasStart = window.has_start;
    out.hasEnd = window.has_end;
    out.startEpochMs = window.has_start ? static_cast<qint64>(window.start.instant_utc_ms) : 0;
    out.endEpochMs = window.has_end ? static_cast<qint64>(window.end.instant_utc_ms) : 0;
    return out;
}

DayUiData runDayCompute(const QString &name, double lat, double lon, const QString &tz,
                        const QString &date) {
    DayUiData out;
    const FfiDaySnapshot snapshot =
        compute_day(toRust(name), lat, lon, toRust(tz), toRust(date));
    out.ok = snapshot.ok;
    if (!snapshot.ok) {
        out.errorKind = errorKindString(snapshot.error_kind);
        out.errorDetail = errorDetailString(snapshot.error_detail);
        return out;
    }
    out.sunrise = eventFromFfi(snapshot.sunrise);
    out.sunset = eventFromFfi(snapshot.sunset);
    out.solarNoon = eventFromFfi(snapshot.solar_noon);
    for (std::size_t i = 0; i < snapshot.windows.size(); ++i) {
        out.windows.push_back(windowFromFfi(snapshot.windows[i]));
    }
    out.dialArcKind = snapshot.dial.day_arc.kind;
    out.dialArcStartAzimuthDeg = snapshot.dial.day_arc.start_azimuth_deg;
    out.dialArcSweepDeg = snapshot.dial.day_arc.sweep_deg;
    for (std::size_t i = 0; i < snapshot.dial.wedges.size(); ++i) {
        const FfiDialWedge &w = snapshot.dial.wedges[i];
        DialWedgeUiData ui;
        ui.id = windowIdString(w.id);
        ui.valid = w.valid;
        ui.startAzimuthDeg = w.start_azimuth_deg;
        ui.deltaDeg = w.delta_deg;
        out.dialWedges.push_back(ui);
    }
    return out;
}

struct SearchUiResult {
    bool ok = false;
    QString errorKind;
    QString errorDetail;
    QVector<CityUiData> cities;
};

SearchUiResult runSearchWorker(const QString &query) {
    SearchUiResult out;
    const FfiSearchResult result = search_cities(toRust(query));
    out.ok = result.ok;
    if (!result.ok) {
        out.errorKind = errorKindString(result.error_kind);
        out.errorDetail = errorDetailString(result.error_detail);
        return out;
    }
    for (std::size_t i = 0; i < result.cities.size(); ++i) {
        const FfiCity &city = result.cities[i];
        CityUiData c;
        c.name = fromRust(city.name);
        c.lat = city.lat;
        c.lon = city.lon;
        c.tz = fromRust(city.tz);
        c.hasState = city.has_state;
        c.state = city.has_state ? fromRust(city.state) : QString();
        c.country = fromRust(city.country);
        out.cities.push_back(c);
    }
    return out;
}

QVariantList windowsVariant(const QVector<WindowUiData> &windows) {
    QVariantList list;
    for (const auto &window : windows) {
        QVariantMap map;
        map.insert(fromToken(solarids::kFieldId), window.id);
        map.insert(fromToken(solarids::kFieldAvailable), window.available);
        map.insert(fromToken(solarids::kFieldHasReason), window.hasReason);
        map.insert(fromToken(solarids::kFieldReason), window.reason);
        map.insert(fromToken(solarids::kFieldStartTime), window.startTime);
        map.insert(fromToken(solarids::kFieldEndTime), window.endTime);
        map.insert(fromToken(solarids::kFieldStartAzimuth), window.startAzimuth);
        map.insert(fromToken(solarids::kFieldEndAzimuth), window.endAzimuth);
        map.insert(fromToken(solarids::kFieldStartEpochMs),
                   static_cast<qlonglong>(window.startEpochMs));
        map.insert(fromToken(solarids::kFieldEndEpochMs),
                   static_cast<qlonglong>(window.endEpochMs));
        list.append(map);
    }
    return list;
}

bool validCoordinate(double lat, double lon) {
    return std::isfinite(lat) && std::isfinite(lon) && lat >= -90.0 && lat <= 90.0
        && lon >= -180.0 && lon <= 180.0;
}

void traceStartup(const QString &event, const QString &detail = QString()) {
    if (qgetenv("SOLARCOMPASS_TRACE_STARTUP") != "1") {
        return;
    }
    const QByteArray ev = event.toUtf8();
    const QByteArray det = detail.toUtf8();
    if (det.isEmpty()) {
        std::fprintf(stderr, "[startup-trace] %s\n", ev.constData());
    } else {
        std::fprintf(stderr, "[startup-trace] %s %s\n", ev.constData(), det.constData());
    }
    std::fflush(stderr);
}

} // namespace

SolarController::SolarController(QObject *parent) : QObject(parent) {
    m_coverWindow.insert(fromToken(solarids::kFieldFound), false);
    m_locationName = QStringLiteral("Berlin");
    m_locationLat = 52.52;
    m_locationLon = 13.405;
    m_locationTz = QStringLiteral("Europe/Berlin");
    const QDateTime now = QDateTime::currentDateTime();
    m_date = now.date();
    m_minute = now.time().hour() * 60 + now.time().minute();
    refreshRelativeStatus();
}

SolarController::~SolarController() {
    stopLiveTimer();
    if (m_compassWatchdogTimer) {
        m_compassWatchdogTimer->stop();
    }
    cleanupGps();
}

void SolarController::rebuildScheduleEvents() {
    struct EventRow {
        const EventUiData *event;
        FfiRelativeBoundaryKind kind;
        int canonicalRank;
    };
    const std::array<EventRow, 3> rows = {{
        {&m_sunrise, FfiRelativeBoundaryKind::Sunrise, 0},
        {&m_solarNoon, FfiRelativeBoundaryKind::SolarNoon, 1},
        {&m_sunset, FfiRelativeBoundaryKind::Sunset, 2},
    }};
    rust::Vec<FfiScheduleEventOrderInput> inputs;
    std::vector<QVariantMap> maps;
    maps.reserve(rows.size());
    for (const auto &row : rows) {
        if (!row.event->available && !row.event->hasReason) {
            continue;
        }
        FfiScheduleEventOrderInput input{};
        input.has_time = row.event->hasTime;
        input.epoch_ms = static_cast<int64_t>(row.event->epochMs);
        input.canonical_rank = row.canonicalRank;
        inputs.push_back(input);

        QVariantMap map;
        map.insert(fromToken(solarids::kFieldKind),
                   fromToken(solarids::relativeBoundaryKindToken(row.kind)));
        map.insert(fromToken(solarids::kFieldAvailable), row.event->available);
        map.insert(fromToken(solarids::kFieldHasReason), row.event->hasReason);
        map.insert(fromToken(solarids::kFieldReason), row.event->reason);
        map.insert(fromToken(solarids::kFieldHasTime), row.event->hasTime);
        map.insert(fromToken(solarids::kFieldTime), row.event->localTime);
        map.insert(fromToken(solarids::kFieldAzimuth), row.event->azimuth);
        map.insert(fromToken(solarids::kFieldEpochMs),
                   static_cast<qlonglong>(row.event->epochMs));
        maps.push_back(map);
    }
    QVariantList list;
    const rust::Vec<uint32_t> ordered = order_schedule_events(inputs);
    for (std::size_t i = 0; i < ordered.size(); ++i) {
        const uint32_t index = ordered[i];
        if (index < maps.size()) {
            list.append(maps[index]);
        }
    }
    m_scheduleEvents = list;
}

QString SolarController::isoDate() const {
    return m_date.toString(QStringLiteral("yyyy-MM-dd"));
}

QString SolarController::dateText() const {
    return QLocale().toString(m_date, QLocale::ShortFormat);
}

QString SolarController::formatMinuteOfDay(int minute) const {
    return formatShortTimeMinute(clamp_minute_of_day(minute));
}

QString SolarController::formatCoordinates(double lat, double lon) const {
    const FfiCoordinatesDisplay value = format_coordinates(lat, lon);
    return localizedRoundedDecimal(value.lat) + QStringLiteral(", ")
        + localizedRoundedDecimal(value.lon);
}

QString SolarController::formatDegrees(double value) const {
    return localizedDegrees(format_degrees(value));
}

QString SolarController::formatSignedDegrees(double value) const {
    const FfiSignedDegreesDisplay display = format_signed_degrees(value);
    return (display.leading_plus && !display.value.negative ? QStringLiteral("+") : QString())
        + localizedDegrees(display.value);
}

bool SolarController::dialAzimuthInDayArc(double azimuthDeg) const {
    FfiDayArc arc{};
    arc.kind = m_dialArcKind;
    arc.start_azimuth_deg = m_dialArcStartAzimuthDeg;
    arc.sweep_deg = m_dialArcSweepDeg;
    return dial_day_arc_contains(arc, azimuthDeg);
}

QString SolarController::timeText() const {
    return formatMinuteOfDay(m_minute);
}

QString SolarController::settingsFilePath() const {
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    if (dir.isEmpty()) {
        dir = QDir::homePath() + QStringLiteral("/.config/harbour-solarcompass");
    }
    QDir().mkpath(dir);
    return QDir(dir).filePath(fromToken(solarids::kSettingsFileName));
}

void SolarController::initialize() {
    m_settings.reset(new QSettings(settingsFilePath(), QSettings::IniFormat));
    m_settings->sync();

    m_locationName.clear();
    m_locationLat = 0.0;
    m_locationLon = 0.0;
    m_locationTz.clear();
    bool hasValidStoredActive = false;

    if (m_settings->contains(fromToken(solarids::kSettingsActiveName))
        && m_settings->contains(fromToken(solarids::kSettingsActiveLat))
        && m_settings->contains(fromToken(solarids::kSettingsActiveLon))
        && m_settings->contains(fromToken(solarids::kSettingsActiveTz))) {
        const QString storedName = m_settings->value(fromToken(solarids::kSettingsActiveName)).toString();
        const QString latText = m_settings->value(fromToken(solarids::kSettingsActiveLat)).toString();
        const QString lonText = m_settings->value(fromToken(solarids::kSettingsActiveLon)).toString();
        const QString tz = m_settings->value(fromToken(solarids::kSettingsActiveTz)).toString();
        bool okLat = false;
        bool okLon = false;
        const double lat = latText.trimmed().toDouble(&okLat);
        const double lon = lonText.trimmed().toDouble(&okLon);
        if (okLat && okLon && !storedName.trimmed().isEmpty() && !tz.trimmed().isEmpty()) {
            const FfiLocationResult valid =
                validate_location(toRust(storedName), lat, lon, toRust(tz));
            if (valid.ok) {
                m_locationName = fromRust(valid.name);
                m_locationLat = valid.lat;
                m_locationLon = valid.lon;
                m_locationTz = fromRust(valid.tz);
                hasValidStoredActive = true;
            }
        }
    }

    m_savedJson.clear();
    m_savedList.clear();
    m_savedLocationsVariant.clear();
    m_savedCorrupt = false;
    m_savedErrorKind.clear();
    m_savedErrorDetail.clear();
    if (m_settings->contains(fromToken(solarids::kSettingsSavedLocationsJson))) {
        const QString raw = m_settings->value(fromToken(solarids::kSettingsSavedLocationsJson)).toString();
        m_savedJson = raw;
        if (!raw.trimmed().isEmpty()) {
            QString kind;
            QString detail;
            if (!decodeIntoList(raw, &m_savedList, &kind, &detail)) {
                m_savedList.clear();
                m_savedCorrupt = true;
                m_savedErrorKind = kind;
                m_savedErrorDetail = detail;
            }
        }
    }
    refreshSavedVariants();

    auto *app = qobject_cast<QGuiApplication *>(QCoreApplication::instance());
    if (app) {
        connect(app, &QGuiApplication::applicationStateChanged, this,
                [this](Qt::ApplicationState state) {
            onApplicationActiveChanged(state == Qt::ApplicationActive);
        });
    }
    m_date = QDate();
    m_minute = 0;
    m_explicitInstantActive = false;
    m_timeAdjusted = false;
    m_resolutionKind = fromToken(solarids::resolutionKindToken(TimeResolutionKind::Exact));
    m_occurrenceKind = fromToken(solarids::occurrenceToken(LocalOccurrence::Unique));
    m_resolvedLocalTime.clear();
    m_resolvedOffsetText.clear();
    m_hasSun = false;
    m_sunMarkerAzimuthDeg = 0.0;
    m_dialArcKind = DayArcKind::None;
    m_dialArcStartAzimuthDeg = 0.0;
    m_dialArcSweepDeg = 0.0;
    m_dialWedges.clear();
    m_hasSelectedEpoch = false;
    m_selectedEpochMs = 0;
    m_dayDataReady = false;
    m_dayLoading = false;
    m_dayErrorKind.clear();
    m_dayErrorDetail.clear();
    m_scheduleEvents.clear();
    m_declinationState =
        fromToken(solarids::declinationStateToken(DeclinationState::Unavailable));
    m_declinationMagnitudeText.clear();
    m_declinationMarkerAzimuthDeg = 0.0;
    m_lastLiveRefreshMs = 0;
    m_lastLiveOffsetSeconds = 0;
    m_startupErrorKind.clear();
    m_startupErrorDetail.clear();
    cancelStartupGpsDispatch();
    m_startup.initialize(hasValidStoredActive, isApplicationActive());
    m_liveSession = LiveSession();
    m_liveSession.setAppActive(isApplicationActive());

    m_declinationCheckedUtcMs = 0;
    refreshDeclination(true);
    emit locationChanged();
    emit savedChanged();
    if (hasValidStoredActive) {
        m_liveSession.initialize(m_startup.appActive);
        applyLiveCurrentEpoch(QDateTime::currentMSecsSinceEpoch(), true);
        emit liveModeChanged();
    } else {
        emit startupLocationRequiredChanged();
    }
    refreshRelativeStatus();
    publishCompassState();
}

bool SolarController::persistState(const QString &name, double lat, double lon,
                                   const QString &tz, const QString &savedJson,
                                   QString *errorKind, QString *errorDetail) {
    const auto fail = [&]() {
        if (errorKind) {
            *errorKind = fromToken(solarids::kGpsPersistFailed);
        }
        if (errorDetail) {
            *errorDetail = errorDetailString(ErrorDetail::Generic);
        }
        return false;
    };
    if (!m_settings) {
        return fail();
    }
    const QString mainPath = settingsFilePath();
    const QString tmpPath = mainPath + fromToken(solarids::kSettingsTempSuffix);
    QFile::remove(tmpPath);
    {
        QSettings tmp(tmpPath, QSettings::IniFormat);
        tmp.setValue(fromToken(solarids::kSettingsSavedLocationsJson), savedJson);
        tmp.setValue(fromToken(solarids::kSettingsActiveName), name);
        tmp.setValue(fromToken(solarids::kSettingsActiveLat), lat);
        tmp.setValue(fromToken(solarids::kSettingsActiveLon), lon);
        tmp.setValue(fromToken(solarids::kSettingsActiveTz), tz);
        tmp.sync();
        if (tmp.status() != QSettings::NoError || !QFile::exists(tmpPath)) {
            QFile::remove(tmpPath);
            return fail();
        }
    }
    if (std::rename(tmpPath.toLocal8Bit().constData(), mainPath.toLocal8Bit().constData())
        != 0) {
        QFile::remove(tmpPath);
        return fail();
    }
    m_settings.reset(new QSettings(mainPath, QSettings::IniFormat));
    m_settings->sync();
    if (m_settings->status() != QSettings::NoError) {
        return fail();
    }
    return true;
}

bool SolarController::applyActiveLocation(const QString &name, double lat, double lon,
                                          const QString &tz, QString *errorKind,
                                          QString *errorDetail, bool persist,
                                          StartupSelection startupSelection) {
    if (m_startup.required) {
        return completeStartupLocation(name, lat, lon, tz, errorKind, errorDetail,
                                       startupSelection);
    }
    const FfiLocationResult valid = validate_location(toRust(name), lat, lon, toRust(tz));
    if (!valid.ok) {
        if (errorKind) {
            *errorKind = errorKindString(valid.error_kind);
        }
        if (errorDetail) {
            *errorDetail = errorDetailString(valid.error_detail);
        }
        return false;
    }
    const QString newName = fromRust(valid.name);
    const QString newTz = fromRust(valid.tz);
    if (persist) {
        if (!persistState(newName, valid.lat, valid.lon, newTz, m_savedJson, errorKind,
                          errorDetail)) {
            return false;
        }
    }

    const bool wasLive = m_liveSession.live;
    m_locationName = newName;
    m_locationLat = valid.lat;
    m_locationLon = valid.lon;
    m_locationTz = newTz;
    clearSearchState();
    refreshDeclination(true);
    emit locationChanged();

    if (wasLive) {
        clearDayData();
        emit dayChanged();
        refreshRelativeStatus();
        applyLiveCurrentEpoch(QDateTime::currentMSecsSinceEpoch(), true);
    } else {
        m_explicitInstantActive = false;
        m_liveSession.manualScrub();
        stopLiveTimer();
        m_hasSun = false;
        clearSelectedEpoch();
        clearDayData();
        m_dayErrorKind.clear();
        m_dayErrorDetail.clear();
        emit sunChanged();
        emit dayChanged();
        requestDayCompute();
    }
    return true;
}

void SolarController::setStartupError(const QString &kind, const QString &detail) {
    m_startupErrorKind = kind;
    m_startupErrorDetail = detail;
    emit startupErrorChanged();
}

void SolarController::clearStartupError() {
    if (m_startupErrorKind.isEmpty() && m_startupErrorDetail.isEmpty()) {
        return;
    }
    m_startupErrorKind.clear();
    m_startupErrorDetail.clear();
    emit startupErrorChanged();
}

void SolarController::setSavedError(const QString &kind, const QString &detail) {
    m_savedErrorKind = kind;
    m_savedErrorDetail = detail;
    emit savedChanged();
}

bool SolarController::guardActiveLocationForSavedAction() {
    if (m_startup.canEditSavedLocations()) {
        return true;
    }
    setSavedError(fromToken(solarids::kGpsActiveRequired),
                  errorDetailString(ErrorDetail::Generic));
    return false;
}

bool SolarController::completeStartupLocation(const QString &name, double lat, double lon,
                                              const QString &tz, QString *errorKind,
                                              QString *errorDetail,
                                              StartupSelection startupSelection) {
    const FfiLocationResult valid = validate_location(toRust(name), lat, lon, toRust(tz));
    if (!valid.ok) {
        const QString kind = errorKindString(valid.error_kind);
        const QString detail = errorDetailString(valid.error_detail);
        if (errorKind) {
            *errorKind = kind;
        }
        if (errorDetail) {
            *errorDetail = detail;
        }
        setStartupError(kind, detail);
        return false;
    }
    const QString newName = fromRust(valid.name);
    const QString newTz = fromRust(valid.tz);
    QString persistKind;
    QString persistDetail;
    if (!persistState(newName, valid.lat, valid.lon, newTz, m_savedJson, &persistKind,
                      &persistDetail)) {
        if (errorKind) {
            *errorKind = persistKind;
        }
        if (errorDetail) {
            *errorDetail = persistDetail;
        }
        setStartupError(persistKind, persistDetail);
        traceStartup(fromToken(solarids::kTracePersistFailure),
                     fromToken(solarids::kTraceStartupSelection));
        return false;
    }

    cancelStartupGpsDispatch();
    m_locationName = newName;
    m_locationLat = valid.lat;
    m_locationLon = valid.lon;
    m_locationTz = newTz;
    clearSearchState();
    clearStartupError();
    if (!m_gpsErrorKind.isEmpty() || !m_gpsErrorDetail.isEmpty()) {
        m_gpsErrorKind.clear();
        m_gpsErrorDetail.clear();
        emit gpsChanged();
    }
    if (!m_savedCorrupt
        && (!m_savedErrorKind.isEmpty() || !m_savedErrorDetail.isEmpty())) {
        m_savedErrorKind.clear();
        m_savedErrorDetail.clear();
        emit savedChanged();
    }
    const bool active = isApplicationActive();
    m_startup.setAppActive(active);
    m_startup.completeStartup(startupSelection, true);
    m_liveSession = LiveSession();
    m_liveSession.initialize(active);
    refreshDeclination(true);
    applyLiveCurrentEpoch(QDateTime::currentMSecsSinceEpoch(), true);
    emit locationChanged();
    emit liveModeChanged();
    emit startupLocationRequiredChanged();
    publishCompassState();
    return true;
}

void SolarController::clearDayData() {
    m_sunrise = EventUiData();
    m_sunset = EventUiData();
    m_solarNoon = EventUiData();
    m_windowData.clear();
    m_windows.clear();
    m_dialArcKind = DayArcKind::None;
    m_dialArcStartAzimuthDeg = 0.0;
    m_dialArcSweepDeg = 0.0;
    m_dialWedges.clear();
    m_dayDataReady = false;
    m_dayErrorKind.clear();
    m_dayErrorDetail.clear();
    rebuildScheduleEvents();
    refreshCoverWindow();
}

void SolarController::applyDayData(const DayUiData &data) {
    m_sunrise = data.sunrise;
    m_sunset = data.sunset;
    m_solarNoon = data.solarNoon;
    m_windowData = data.windows;
    m_windows = windowsVariant(data.windows);
    m_dialArcKind = data.dialArcKind;
    m_dialArcStartAzimuthDeg = data.dialArcStartAzimuthDeg;
    m_dialArcSweepDeg = data.dialArcSweepDeg;
    m_dialWedges.clear();
    for (const auto &wedge : data.dialWedges) {
        QVariantMap map;
        map.insert(fromToken(solarids::kFieldId), wedge.id);
        map.insert(QStringLiteral("valid"), wedge.valid);
        map.insert(QStringLiteral("startAzimuthDeg"), wedge.startAzimuthDeg);
        map.insert(QStringLiteral("deltaDeg"), wedge.deltaDeg);
        m_dialWedges.append(map);
    }
    m_dayDataReady = true;
    rebuildScheduleEvents();
}

void SolarController::refreshCoverWindow() {
    QVariantMap map;
    map.insert(fromToken(solarids::kFieldFound), false);
    const QVector<WindowUiData> &windows = m_windowData;
    if (!m_startup.required && !m_dayLoading && m_dayErrorKind.isEmpty()
        && m_hasSun && m_hasSelectedEpoch && !windows.isEmpty()) {
        std::vector<CoverWindowInput> inputs;
        inputs.reserve(static_cast<std::size_t>(windows.size()));
        for (const auto &window : windows) {
            CoverWindowInput input;
            input.id = window.id.toStdString();
            input.available = window.available;
            input.hasStart = window.hasStart;
            input.hasEnd = window.hasEnd;
            input.startEpochMs = static_cast<int64_t>(window.startEpochMs);
            input.endEpochMs = static_cast<int64_t>(window.endEpochMs);
            inputs.push_back(input);
        }
        const CoverWindowSelection selection =
            select_cover_window(static_cast<int64_t>(m_selectedEpochMs), inputs);
        if (selection.found) {
            const QString selectedId = QString::fromStdString(selection.id);
            for (const auto &window : windows) {
                if (window.id != selectedId) {
                    continue;
                }
                map.insert(fromToken(solarids::kFieldFound), true);
                map.insert(fromToken(solarids::kFieldCurrent), selection.current);
                map.insert(fromToken(solarids::kFieldId), window.id);
                map.insert(fromToken(solarids::kFieldStartTime), window.startTime);
                map.insert(fromToken(solarids::kFieldEndTime), window.endTime);
                map.insert(fromToken(solarids::kFieldStartAzimuth), window.startAzimuth);
                map.insert(fromToken(solarids::kFieldEndAzimuth), window.endAzimuth);
                map.insert(fromToken(solarids::kFieldStartEpochMs),
                           static_cast<qlonglong>(window.startEpochMs));
                map.insert(fromToken(solarids::kFieldEndEpochMs),
                           static_cast<qlonglong>(window.endEpochMs));
                break;
            }
        }
    }
    if (m_coverWindow != map) {
        m_coverWindow = map;
        emit coverWindowChanged();
    }
}

void SolarController::refreshRelativeStatus() {
    QVariantMap map;
    map.insert(fromToken(solarids::kFieldKind),
               fromToken(solarids::relativeStatusKindToken(FfiRelativeStatusKind::Loading)));
    map.insert(fromToken(solarids::kFieldBoundaryKind), QString());
    map.insert(fromToken(solarids::kFieldWindowId), QString());
    map.insert(fromToken(solarids::kFieldHours), 0);
    map.insert(fromToken(solarids::kFieldMinutes), 0);
    map.insert(fromToken(solarids::kFieldLessThanMinute), false);
    map.insert(fromToken(solarids::kFieldJustNow), false);
    map.insert(fromToken(solarids::kFieldReason), QString());

    const auto setUnavailable = [&](FfiRelativeUnavailableReason reason) {
        map[fromToken(solarids::kFieldKind)] =
            fromToken(solarids::relativeStatusKindToken(FfiRelativeStatusKind::Unavailable));
        map[fromToken(solarids::kFieldReason)] =
            fromToken(solarids::relativeUnavailableReasonToken(reason));
    };

    RelativeGateInput gate;
    gate.startupRequired = m_startup.required;
    gate.dayLoading = m_dayLoading;
    gate.hasDayError = !m_dayErrorKind.isEmpty();
    gate.dayErrorSkippedDate =
        m_dayErrorKind == fromToken(solarids::errorKindToken(ErrorKind::SkippedDate))
        || m_dayErrorDetail
            == fromToken(solarids::errorDetailToken(ErrorDetail::SkippedDate));
    gate.dayDataReady = m_dayDataReady;
    gate.hasSun = m_hasSun;
    gate.hasSelectedEpoch = m_hasSelectedEpoch;

    switch (relative_status_gate(gate)) {
    case RelativeGateDecision::Loading:
        break;
    case RelativeGateDecision::SkippedDate:
        setUnavailable(FfiRelativeUnavailableReason::SkippedDate);
        break;
    case RelativeGateDecision::ScheduleError:
        setUnavailable(FfiRelativeUnavailableReason::ScheduleError);
        break;
    case RelativeGateDecision::Evaluate: {
        const auto toEventInput = [](const EventUiData &event) {
            FfiRelativeEvent input{};
            input.available = event.available;
            input.has_time = event.hasTime;
            input.has_reason = event.hasReason;
            input.reason = event.hasReason ? event.reasonValue : AvailabilityReason::NotCrossed;
            input.epoch_ms = static_cast<int64_t>(event.epochMs);
            return input;
        };
        rust::Vec<FfiRelativeWindow> windowInputs;
        for (const auto &window : m_windowData) {
            FfiRelativeWindow input{};
            input.id = window.idCode;
            input.available = window.available;
            input.has_start = window.hasStart;
            input.has_end = window.hasEnd;
            input.has_reason = window.hasReason;
            input.reason =
                window.hasReason ? window.reasonValue : AvailabilityReason::NotCrossed;
            input.start_epoch_ms = static_cast<int64_t>(window.startEpochMs);
            input.end_epoch_ms = static_cast<int64_t>(window.endEpochMs);
            windowInputs.push_back(input);
        }
        const FfiRelativeStatusSelection selection = select_relative_status(
            static_cast<int64_t>(m_selectedEpochMs), toEventInput(m_sunrise),
            toEventInput(m_sunset), toEventInput(m_solarNoon), windowInputs);
        if (selection.kind == FfiRelativeStatusKind::Unavailable) {
            setUnavailable(selection.reason);
        } else {
            map[fromToken(solarids::kFieldKind)] =
                fromToken(solarids::relativeStatusKindToken(selection.kind));
            map[fromToken(solarids::kFieldBoundaryKind)] =
                fromToken(solarids::relativeBoundaryKindToken(selection.boundary_kind));
            map[fromToken(solarids::kFieldHours)] = selection.hours;
            map[fromToken(solarids::kFieldMinutes)] = selection.minutes;
            map[fromToken(solarids::kFieldLessThanMinute)] = selection.less_than_minute;
            map[fromToken(solarids::kFieldJustNow)] = selection.just_now;
            map[fromToken(solarids::kFieldWindowId)] =
                selection.has_window_id ? windowIdString(selection.window_id) : QString();
        }
        break;
    }
    }

    if (m_relativeStatus != map) {
        m_relativeStatus = map;
        emit relativeStatusChanged();
    }
}

void SolarController::clearSelectedEpoch() {
    const bool changed = m_hasSelectedEpoch || m_selectedEpochMs != 0;
    m_hasSelectedEpoch = false;
    m_selectedEpochMs = 0;
    if (changed) {
        emit selectedEpochChanged();
    }
}

void SolarController::requestDayCompute() {
    traceStartup(fromToken(solarids::kTraceDayRequest), isoDate());
    m_dayErrorKind.clear();
    m_dayErrorDetail.clear();
    m_dayLoading = true;
    clearDayData();
    emit dayChanged();
    emit dayStateChanged();
    refreshRelativeStatus();

    const QString date = isoDate();
    const QString name = m_locationName;
    const QString tz = m_locationTz;
    const double lat = m_locationLat;
    const double lon = m_locationLon;
    const uint64_t gen = m_dayTracker.begin(lat, lon, tz.toStdString(), date.toStdString(),
                                            m_minute);

    auto *watcher = new QFutureWatcher<DayUiData>(this);
    connect(watcher, &QFutureWatcher<DayUiData>::finished, this,
            [this, watcher, gen, lat, lon, tz, date]() {
        const DayUiData result = watcher->result();
        watcher->deleteLater();
        const DayKey key{lat, lon, tz.toStdString(), date.toStdString()};
        if (!m_dayTracker.accept(gen, key)) {
            return;
        }
        m_dayLoading = false;
        if (!result.ok) {
            clearDayData();
            m_dayErrorKind = result.errorKind;
            m_dayErrorDetail = result.errorDetail;
            m_hasSun = false;
            clearSelectedEpoch();
            emit sunChanged();
            emit dayChanged();
            emit dayStateChanged();
            refreshCoverWindow();
            refreshRelativeStatus();
            return;
        }
        applyDayData(result);
        m_dayErrorKind.clear();
        m_dayErrorDetail.clear();
        emit dayChanged();
        emit dayStateChanged();
        updateSunForCurrentState();
    });
    watcher->setFuture(QtConcurrent::run([name, lat, lon, tz, date]() {
        return runDayCompute(name, lat, lon, tz, date);
    }));
}

void SolarController::updateSunForCurrentState() {
    const QString date = isoDate();
    FfiSunResult sun;
    if (m_explicitInstantActive) {
        sun = sun_at_instant(toRust(m_locationName), m_locationLat, m_locationLon,
                              toRust(m_locationTz), m_explicitInstantMs);
    } else {
        sun = sun_at_local(toRust(m_locationName), m_locationLat, m_locationLon,
                           toRust(m_locationTz), toRust(date), static_cast<uint16_t>(m_minute));
    }
    if (!sun.ok) {
        m_hasSun = false;
        m_dayErrorKind = errorKindString(sun.error_kind);
        m_dayErrorDetail = errorDetailString(sun.error_detail);
        clearSelectedEpoch();
        emit sunChanged();
        emit dayStateChanged();
        refreshCoverWindow();
        refreshRelativeStatus();
        return;
    }
    const bool hadDayError = !m_dayErrorKind.isEmpty() || !m_dayErrorDetail.isEmpty();
    if (m_dayDataReady) {
        m_dayErrorKind.clear();
        m_dayErrorDetail.clear();
    }
    m_sunAzimuth = sun.azimuth_deg;
    m_sunMarkerAzimuthDeg = normalize_azimuth(sun.azimuth_deg);
    m_sunElevation = sun.elevation_deg;
    m_hasSun = true;
    const qint64 epochMs = static_cast<qint64>(sun.resolved.instant_utc_ms);
    const bool epochChanged = !m_hasSelectedEpoch || epochMs != m_selectedEpochMs;
    m_hasSelectedEpoch = true;
    m_selectedEpochMs = epochMs;
    m_resolvedLocalTime = formatShortTimeMinute(sun.resolved.local_minute_of_day);
    m_resolvedOffsetText = fromRust(format_utc_offset(sun.resolved.offset_seconds));
    m_resolutionKind = m_explicitInstantActive
        ? fromToken(solarids::resolutionKindToken(TimeResolutionKind::Exact))
        : resolutionKindString(sun.resolved.kind);
    m_occurrenceKind = occurrenceKindString(sun.resolved.occurrence);
    m_timeAdjusted = !m_explicitInstantActive
        && sun.resolved.kind != TimeResolutionKind::Exact;
    if (epochChanged) {
        emit selectedEpochChanged();
    }
    emit sunChanged();
    emit minuteChanged();
    if (hadDayError) {
        emit dayStateChanged();
    }
    refreshCoverWindow();
    refreshRelativeStatus();
}

bool SolarController::isApplicationActive() const {
    auto *app = qobject_cast<QGuiApplication *>(QCoreApplication::instance());
    return !app || app->applicationState() == Qt::ApplicationActive;
}

void SolarController::stopLiveTimer() {
    if (m_liveTimer) {
        m_liveTimer->stop();
    }
    m_liveSession.setTimerRunning(false);
}

void SolarController::scheduleLiveTimer(qint64 nowMs, int offsetSeconds) {
    if (!m_liveTimer) {
        m_liveTimer = new QTimer(this);
        m_liveTimer->setSingleShot(true);
        m_liveTimer->setTimerType(Qt::PreciseTimer);
        connect(m_liveTimer, &QTimer::timeout, this, &SolarController::onLiveTimerTimeout);
    }
    m_liveTimer->stop();
    m_liveSession.setTimerRunning(false);
    if (!m_liveSession.shouldRunTimer()) {
        return;
    }
    const qint64 delay = live_next_minute_delay_ms(nowMs, offsetSeconds);
    const int delayMs = delay < 1 ? 1 : (delay > 60000 ? 60000 : static_cast<int>(delay));
    m_liveTimer->start(delayMs);
    m_liveSession.setTimerRunning(true);
    traceStartup(fromToken(solarids::kTraceLiveTimerStart));
}

void SolarController::onLiveTimerTimeout() {
    if (m_liveSession.shouldIgnoreTick()) {
        return;
    }
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    const FfiTimeResult now = local_now(toRust(m_locationTz), nowMs);
    if (!now.ok) {
        scheduleLiveTimer(nowMs, m_lastLiveOffsetSeconds);
        return;
    }
    if (!live_tick_is_due(m_lastLiveRefreshMs, m_lastLiveOffsetSeconds, nowMs,
                          now.time.offset_seconds)) {
        scheduleLiveTimer(nowMs, now.time.offset_seconds);
        return;
    }
    applyLiveCurrentEpoch(nowMs, false);
}

void SolarController::onApplicationActiveChanged(bool active) {
    m_startup.setAppActive(active);
    if (!active && m_startup.required) {
        cancelStartupGpsDispatch();
        cancelGpsLookup();
    }
    updateCompassActiveState();
    if (m_liveSession.appActive == active) {
        return;
    }
    const bool shouldRefresh = m_liveSession.setAppActive(active);
    if (!active) {
        stopLiveTimer();
        return;
    }
    if (shouldRefresh) {
        applyLiveCurrentEpoch(QDateTime::currentMSecsSinceEpoch(), false);
    } else if (m_startup.required) {
        scheduleStartupGpsDispatch();
    }
}

void SolarController::applyLiveCurrentEpoch(qint64 epochMs, bool forceDayRequest) {
    const FfiTimeResult now = local_now(toRust(m_locationTz), epochMs);
    if (!now.ok) {
        m_dayErrorKind = errorKindString(now.error_kind);
        m_dayErrorDetail = errorDetailString(now.error_detail);
        stopLiveTimer();
        emit dayStateChanged();
        refreshCoverWindow();
        refreshRelativeStatus();
        return;
    }
    const QString local = fromRust(now.time.resolved_local);
    if (local.size() < 16) {
        return;
    }
    const QDate newDate = QDate::fromString(local.left(10), QStringLiteral("yyyy-MM-dd"));
    if (!newDate.isValid()) {
        return;
    }
    const int newMinute = static_cast<int>(now.time.local_minute_of_day);
    const bool wasLive = m_liveSession.live;
    const bool localDateChanged = newDate != m_date;
    const bool liveChanged = m_liveSession.resetToLive();
    m_explicitInstantActive = true;
    m_explicitInstantMs = epochMs;
    m_date = newDate;
    m_minute = newMinute;
    m_dayTracker.setLatestMinute(newMinute);
    m_lastLiveRefreshMs = epochMs;
    m_lastLiveOffsetSeconds = now.time.offset_seconds;
    if (localDateChanged) {
        clearDayData();
        emit dateChanged();
    }
    updateSunForCurrentState();
    if (liveChanged && !wasLive) {
        emit liveModeChanged();
    }
    if (should_request_day(localDateChanged, forceDayRequest)) {
        requestDayCompute();
    }
    scheduleLiveTimer(epochMs, now.time.offset_seconds);
}

bool SolarController::exitLiveForManualEdit() {
    const bool changed = m_liveSession.manualScrub();
    stopLiveTimer();
    m_explicitInstantActive = false;
    if (changed) {
        emit liveModeChanged();
    }
    return changed;
}

void SolarController::beginManualScrub() {
    exitLiveForManualEdit();
    updateSunForCurrentState();
}

void SolarController::setMinute(int minute) {
    const int clamped = qBound(0, minute, 1439);
    exitLiveForManualEdit();
    const bool changed = clamped != m_minute;
    m_minute = clamped;
    m_dayTracker.setLatestMinute(clamped);
    if (changed) {
        emit minuteChanged();
    }
    updateSunForCurrentState();
}

void SolarController::setDateFromPicker(int year, int month, int day) {
    const QDate date(year, month, day);
    if (!date.isValid()) {
        return;
    }
    exitLiveForManualEdit();
    if (date == m_date) {
        updateSunForCurrentState();
        return;
    }
    m_date = date;
    m_hasSun = false;
    clearSelectedEpoch();
    emit dateChanged();
    emit sunChanged();
    requestDayCompute();
}

void SolarController::resetToNow() {
    applyLiveCurrentEpoch(QDateTime::currentMSecsSinceEpoch(), true);
    refreshDeclination(true);
}

void SolarController::refreshLiveForCover() {
    if (m_startup.required || !m_liveSession.live) {
        return;
    }
    applyLiveCurrentEpoch(QDateTime::currentMSecsSinceEpoch(), false);
}

void SolarController::jumpToNow() {
    resetToNow();
}

void SolarController::setCompassPageActive(bool active) {
    if (m_compassPageActive == active) {
        return;
    }
    m_compassPageActive = active;
    updateCompassActiveState();
}

void SolarController::setCoverActive(bool active) {
    if (m_coverActive == active) {
        return;
    }
    m_coverActive = active;
    updateCompassActiveState();
}

int SolarController::screenOrientationDegrees() const {
    QScreen *screen = QGuiApplication::primaryScreen();
    if (!screen) {
        return 0;
    }
    Qt::ScreenOrientation content = screen->orientation();
    if (QWindow *window = QGuiApplication::focusWindow()) {
        content = window->contentOrientation();
    }
    if (content == Qt::PrimaryOrientation) {
        content = screen->primaryOrientation();
    }
    // Use the rendered page/window content rotation relative to the primary
    // screen top; sensorfw reports azimuth relative to that primary top.
    const int angle = screen->angleBetween(screen->primaryOrientation(), content);
    return (360 - angle) % 360;
}

void SolarController::updateCompassActiveState() {
    const bool shouldRun = m_compassPageActive && !m_coverActive
        && isApplicationActive() && !m_startup.required;
    if (shouldRun == m_compassSensorActive) {
        return;
    }
    if (shouldRun) {
        if (!m_compassWatchdogTimer) {
            m_compassWatchdogTimer = new QTimer(this);
            m_compassWatchdogTimer->setSingleShot(true);
            connect(m_compassWatchdogTimer, &QTimer::timeout, this,
                    &SolarController::onCompassWatchdogTick);
        }
        m_compassMono.start();
        m_compassTrust.activate(m_compassMono.elapsed());
        refreshDeclination(true);
        m_compassSensorActive = true;
        scheduleCompassWatchdog();
        traceStartup(fromToken(solarids::kTraceCompassSensorStart));
    } else {
        m_compassSensorActive = false;
        if (m_compassWatchdogTimer) {
            m_compassWatchdogTimer->stop();
        }
        m_compassTrust.deactivate();
        traceStartup(fromToken(solarids::kTraceCompassSensorStop));
    }
    emit compassSensorActiveChanged();
    publishCompassState();
}

void SolarController::scheduleCompassWatchdog() {
    if (!m_compassWatchdogTimer) {
        return;
    }
    if (!m_compassSensorActive || !m_compassMono.isValid()) {
        m_compassWatchdogTimer->stop();
        return;
    }
    const int64_t now = static_cast<int64_t>(m_compassMono.elapsed());
    int delayMs = 1000;
    const int64_t deadline = m_compassTrust.next_expiry_mono_ms(now);
    if (deadline > now) {
        const int64_t until = deadline - now;
        if (until < delayMs) {
            delayMs = static_cast<int>(until);
        }
    }
    if (delayMs < 1) {
        delayMs = 1;
    }
    if (m_compassWatchdogTimer->isActive()) {
        const int remaining = m_compassWatchdogTimer->remainingTime();
        if (remaining > 0 && remaining <= delayMs) {
            return;
        }
        m_compassWatchdogTimer->stop();
    }
    m_compassWatchdogTimer->start(delayMs);
}

void SolarController::refreshDeclination(bool force) {
    const qint64 nowUtc = QDateTime::currentMSecsSinceEpoch();
    if (!force && !compass_declination_refresh_due(m_declinationCheckedUtcMs, nowUtc)) {
        return;
    }
    m_declinationCheckedUtcMs = nowUtc;
    bool available = false;
    bool caution = false;
    double declinationDeg = 0.0;
    if (!m_locationName.trimmed().isEmpty()) {
        const FfiDeclinationResult result =
            declination(m_locationLat, m_locationLon, static_cast<int64_t>(nowUtc));
        if (result.ok) {
            available = true;
            caution = result.caution;
            declinationDeg = result.declination_deg;
        }
    }
    const FfiDeclinationDisplay display = format_declination(declinationDeg, available);
    const QString state = fromToken(solarids::declinationStateToken(display.state));
    const QString magnitudeText =
        display.state == DeclinationState::Unavailable
        ? QString()
        : localizedDegrees(display.magnitude);
    const double markerAzimuth =
        available ? normalize_azimuth(declinationDeg) : 0.0;
    const bool changed = available != m_hasDeclination || caution != m_declinationCaution
        || declinationDeg != m_magneticDeclinationDeg || state != m_declinationState
        || magnitudeText != m_declinationMagnitudeText
        || markerAzimuth != m_declinationMarkerAzimuthDeg;
    m_hasDeclination = available;
    m_declinationCaution = caution;
    m_magneticDeclinationDeg = declinationDeg;
    m_declinationState = state;
    m_declinationMagnitudeText = magnitudeText;
    m_declinationMarkerAzimuthDeg = markerAzimuth;
    m_compassTrust.setDeclination(m_hasDeclination, m_declinationCaution);
    if (changed) {
        emit declinationChanged();
    }
    publishCompassState();
}

void SolarController::publishCompassState() {
    const int64_t mono =
        m_compassMono.isValid() ? static_cast<int64_t>(m_compassMono.elapsed()) : 0;
    const CompassTrustSnapshot snapshot = m_compassTrust.snapshot(mono);
    const QString sensor = indicatorString(snapshot.sensor);
    const QString sensorReason = sensorReasonString(snapshot.sensorReason);
    const QString calibration = indicatorString(snapshot.calibration);
    const QString warning = warningString(snapshot.warning);
    const double rotation = snapshot.needleRotationDeg;
    const bool stateChanged = sensor != m_compassSensorState
        || sensorReason != m_compassSensorReason
        || calibration != m_compassCalibrationState || warning != m_compassWarning
        || snapshot.needleVisible != m_compassNeedleVisible;
    const bool rotationChanged = rotation != m_compassNeedleRotationDeg;
    if (!stateChanged && !rotationChanged) {
        return;
    }
    m_compassSensorState = sensor;
    m_compassSensorReason = sensorReason;
    m_compassCalibrationState = calibration;
    m_compassWarning = warning;
    m_compassNeedleVisible = snapshot.needleVisible;
    m_compassNeedleRotationDeg = rotation;
    if (rotationChanged) {
        m_compassNeedleHeadingDeg = static_cast<int>(needle_heading_deg(rotation));
    }
    if (stateChanged) {
        emit compassStateChanged();
    }
    if (rotationChanged) {
        emit compassNeedleRotationChanged();
    }
}

void SolarController::onCompassWatchdogTick() {
    if (!m_compassSensorActive) {
        return;
    }
    refreshDeclination(false);
    publishCompassState();
    scheduleCompassWatchdog();
}

void SolarController::onCompassReading(double azimuth, double calibrationLevel) {
    if (!m_compassSensorActive || !m_compassMono.isValid()) {
        return;
    }
    m_compassTrust.onCompassSample(m_compassMono.elapsed(), azimuth, calibrationLevel,
                                   screenOrientationDegrees());
    publishCompassState();
    scheduleCompassWatchdog();
}

void SolarController::onCompassSensorError() {
    if (!m_compassSensorActive) {
        return;
    }
    m_compassTrust.onCompassUnavailable();
    publishCompassState();
    scheduleCompassWatchdog();
}

void SolarController::onAccelerometerReading(double x, double y, double z) {
    if (!m_compassSensorActive || !m_compassMono.isValid()) {
        return;
    }
    m_compassTrust.onAccelerometerSample(m_compassMono.elapsed(), x, y, z);
    publishCompassState();
    scheduleCompassWatchdog();
}

void SolarController::onAccelerometerSensorError() {
    if (!m_compassSensorActive) {
        return;
    }
    m_compassTrust.onAccelerometerUnavailable();
    publishCompassState();
    scheduleCompassWatchdog();
}

void SolarController::clearSearchState() {
    m_searchGate.cancel();
    m_searchLoading = false;
    m_searchCities.clear();
    m_searchResultsVariant.clear();
    m_searchErrorKind.clear();
    m_searchErrorDetail.clear();
    emit searchChanged();
}

void SolarController::searchCities(const QString &query) {
    const QString trimmed = query.trimmed();
    if (trimmed.isEmpty()) {
        clearSearchState();
        return;
    }
    const uint64_t gen = m_searchGate.begin();
    m_searchLoading = true;
    m_searchErrorKind.clear();
    m_searchErrorDetail.clear();
    m_searchCities.clear();
    m_searchResultsVariant.clear();
    emit searchChanged();

    auto *watcher = new QFutureWatcher<SearchUiResult>(this);
    connect(watcher, &QFutureWatcher<SearchUiResult>::finished, this,
            [this, watcher, gen]() {
        const SearchUiResult result = watcher->result();
        watcher->deleteLater();
        if (!m_searchGate.isCurrent(gen)) {
            return;
        }
        m_searchGate.finish(gen);
        m_searchLoading = false;
        if (!result.ok) {
            m_searchErrorKind = result.errorKind;
            m_searchErrorDetail = result.errorDetail;
            m_searchCities.clear();
            m_searchResultsVariant.clear();
            emit searchChanged();
            return;
        }
        m_searchCities = result.cities;
        m_searchResultsVariant.clear();
        for (const auto &city : m_searchCities) {
            QVariantMap map;
            map.insert(fromToken(solarids::kFieldName), city.name);
            map.insert(fromToken(solarids::kFieldLat), city.lat);
            map.insert(fromToken(solarids::kFieldLon), city.lon);
            map.insert(fromToken(solarids::kFieldTz), city.tz);
            map.insert(fromToken(solarids::kFieldHasState), city.hasState);
            map.insert(fromToken(solarids::kFieldState), city.state);
            map.insert(fromToken(solarids::kFieldCountry), city.country);
            map.insert(fromToken(solarids::kFieldContext),
                       city.hasState ? QStringLiteral("%1, %2").arg(city.state, city.country)
                                     : city.country);
            m_searchResultsVariant.append(map);
        }
        m_searchErrorKind.clear();
        m_searchErrorDetail.clear();
        emit searchChanged();
    });
    watcher->setFuture(QtConcurrent::run([trimmed]() { return runSearchWorker(trimmed); }));
}

void SolarController::clearSearch() {
    clearSearchState();
}

bool SolarController::selectSearchResult(int index) {
    if (index < 0 || index >= m_searchCities.size()) {
        return false;
    }
    cancelGpsLookup();
    const CityUiData city = m_searchCities[index];
    QString kind;
    QString detail;
    if (!applyActiveLocation(city.name, city.lat, city.lon, city.tz, &kind, &detail, true,
                             StartupSelection::Search)) {
        m_searchErrorKind = kind;
        m_searchErrorDetail = detail;
        emit searchChanged();
        return false;
    }
    return true;
}

bool SolarController::selectSavedLocation(int index) {
    if (index < 0 || index >= m_savedList.size()) {
        return false;
    }
    cancelGpsLookup();
    const SavedLocationUi loc = m_savedList[index];
    QString kind;
    QString detail;
    if (!applyActiveLocation(loc.name, loc.lat, loc.lon, loc.tz, &kind, &detail, true,
                             StartupSelection::Saved)) {
        setSavedError(kind, detail);
        return false;
    }
    return true;
}

void SolarController::refreshSavedVariants() {
    m_savedLocationsVariant.clear();
    for (const auto &loc : m_savedList) {
        QVariantMap map;
        map.insert(fromToken(solarids::kFieldName), loc.name);
        map.insert(fromToken(solarids::kFieldLat), loc.lat);
        map.insert(fromToken(solarids::kFieldLon), loc.lon);
        map.insert(fromToken(solarids::kFieldTz), loc.tz);
        m_savedLocationsVariant.append(map);
    }
}

bool SolarController::decodeIntoList(const QString &json, QVector<SavedLocationUi> *out,
                                     QString *errorKind, QString *errorDetail) const {
    const FfiLocationsResult decoded = decode_saved_locations(toRust(json));
    if (!decoded.ok) {
        if (errorKind) {
            *errorKind = errorKindString(decoded.error_kind);
        }
        if (errorDetail) {
            *errorDetail = errorDetailString(decoded.error_detail);
        }
        return false;
    }
    QVector<SavedLocationUi> list;
    for (std::size_t i = 0; i < decoded.locations.size(); ++i) {
        SavedLocationUi loc;
        loc.name = fromRust(decoded.locations[i].name);
        loc.lat = decoded.locations[i].lat;
        loc.lon = decoded.locations[i].lon;
        loc.tz = fromRust(decoded.locations[i].tz);
        list.push_back(loc);
    }
    if (out) {
        *out = list;
    }
    return true;
}

bool SolarController::saveCurrentLocation(const QString &name) {
    if (!guardActiveLocationForSavedAction()) {
        return false;
    }
    if (m_savedCorrupt) {
        setSavedError(errorKindString(ErrorKind::InvalidSavedData),
                      errorDetailString(ErrorDetail::CorruptSavedData));
        return false;
    }
    const FfiJsonResult added = saved_add(toRust(m_savedJson), toRust(name), m_locationLat,
                                          m_locationLon, toRust(m_locationTz));
    if (!added.ok) {
        setSavedError(errorKindString(added.error_kind),
                      errorDetailString(added.error_detail));
        return false;
    }
    const QString json = fromRust(added.json);
    QVector<SavedLocationUi> newList;
    QString kind;
    QString detail;
    if (!decodeIntoList(json, &newList, &kind, &detail)) {
        setSavedError(kind, detail);
        return false;
    }
    if (!persistState(m_locationName, m_locationLat, m_locationLon, m_locationTz, json, &kind,
                      &detail)) {
        setSavedError(kind, detail);
        return false;
    }
    m_savedJson = json;
    m_savedList = newList;
    m_savedCorrupt = false;
    m_savedErrorKind.clear();
    m_savedErrorDetail.clear();
    refreshSavedVariants();
    emit savedChanged();
    return true;
}
bool SolarController::renameSavedLocation(int index, const QString &newName) {
    if (!guardActiveLocationForSavedAction()) {
        return false;
    }
    if (m_savedCorrupt) {
        setSavedError(errorKindString(ErrorKind::InvalidSavedData),
                      errorDetailString(ErrorDetail::CorruptSavedData));
        return false;
    }
    if (index < 0 || index >= m_savedList.size()) {
        return false;
    }
    const SavedLocationUi old = m_savedList[index];
    const FfiJsonResult renamed = saved_rename(toRust(m_savedJson), static_cast<uint32_t>(index),
                                               toRust(newName));
    if (!renamed.ok) {
        setSavedError(errorKindString(renamed.error_kind),
                      errorDetailString(renamed.error_detail));
        return false;
    }
    const QString json = fromRust(renamed.json);
    QVector<SavedLocationUi> newList;
    QString kind;
    QString detail;
    if (!decodeIntoList(json, &newList, &kind, &detail)) {
        setSavedError(kind, detail);
        return false;
    }
    const bool activeWasOld = m_locationName == old.name && m_locationLat == old.lat
        && m_locationLon == old.lon && m_locationTz == old.tz;
    const QString newActiveName =
        activeWasOld && index < newList.size() ? newList[index].name : m_locationName;
    if (!persistState(newActiveName, m_locationLat, m_locationLon, m_locationTz, json, &kind,
                      &detail)) {
        setSavedError(kind, detail);
        return false;
    }
    m_savedJson = json;
    m_savedList = newList;
    m_savedCorrupt = false;
    m_savedErrorKind.clear();
    m_savedErrorDetail.clear();
    if (activeWasOld) {
        m_locationName = newActiveName;
        emit locationChanged();
    }
    refreshSavedVariants();
    emit savedChanged();
    return true;
}
bool SolarController::deleteSavedLocation(int index) {
    if (!guardActiveLocationForSavedAction()) {
        return false;
    }
    if (m_savedCorrupt) {
        setSavedError(errorKindString(ErrorKind::InvalidSavedData),
                      errorDetailString(ErrorDetail::CorruptSavedData));
        return false;
    }
    if (index < 0 || index >= m_savedList.size()) {
        return false;
    }
    const FfiJsonResult deleted =
        saved_delete(toRust(m_savedJson), static_cast<uint32_t>(index));
    if (!deleted.ok) {
        setSavedError(errorKindString(deleted.error_kind),
                      errorDetailString(deleted.error_detail));
        return false;
    }
    const QString json = fromRust(deleted.json);
    QVector<SavedLocationUi> newList;
    QString kind;
    QString detail;
    if (!decodeIntoList(json, &newList, &kind, &detail)) {
        setSavedError(kind, detail);
        return false;
    }
    if (!persistState(m_locationName, m_locationLat, m_locationLon, m_locationTz, json, &kind,
                      &detail)) {
        setSavedError(kind, detail);
        return false;
    }
    m_savedJson = json;
    m_savedList = newList;
    m_savedCorrupt = false;
    m_savedErrorKind.clear();
    m_savedErrorDetail.clear();
    refreshSavedVariants();
    emit savedChanged();
    return true;
}
bool SolarController::resetSavedLocations() {
    if (!guardActiveLocationForSavedAction()) {
        return false;
    }
    rust::Vec<FfiLocation> empty;
    const FfiJsonResult encoded = encode_saved_locations(std::move(empty));
    if (!encoded.ok) {
        setSavedError(errorKindString(encoded.error_kind),
                      errorDetailString(encoded.error_detail));
        return false;
    }
    const QString json = fromRust(encoded.json);
    QString kind;
    QString detail;
    QVector<SavedLocationUi> emptyList;
    if (!persistState(m_locationName, m_locationLat, m_locationLon, m_locationTz, json, &kind,
                      &detail)) {
        setSavedError(kind, detail);
        return false;
    }
    m_savedJson = json;
    m_savedList.clear();
    m_savedCorrupt = false;
    m_savedErrorKind.clear();
    m_savedErrorDetail.clear();
    refreshSavedVariants();
    emit savedChanged();
    return true;
}
void SolarController::cleanupGps() {
    if (m_gpsDeadlineTimer) {
        m_gpsDeadlineTimer->stop();
    }
    if (m_gpsRetryTimer) {
        m_gpsRetryTimer->stop();
    }
    m_gpsRetryPending = false;
    if (m_gpsSource) {
        m_gpsSource->disconnect(this);
        m_gpsSource->deleteLater();
        m_gpsSource = nullptr;
    }
}

void SolarController::cancelStartupGpsDispatch() {
    if (m_startupGpsDispatchTimer) {
        m_startupGpsDispatchTimer->stop();
    }
}

void SolarController::scheduleStartupGpsDispatch() {
    if (!m_startup.required || !m_startup.pageVisible || !m_startup.appActive
        || m_startup.gpsAttempted || m_startup.gpsPending || m_gpsGate.loading || m_gpsSource) {
        return;
    }
    if (!m_startupGpsDispatchTimer) {
        m_startupGpsDispatchTimer = new QTimer(this);
        m_startupGpsDispatchTimer->setSingleShot(true);
        connect(m_startupGpsDispatchTimer, &QTimer::timeout, this,
                &SolarController::tryStartStartupGps);
    }
    m_startupGpsDispatchTimer->start(0);
}

void SolarController::tryStartStartupGps() {
    if (!m_startup.shouldAutoStartGps() || m_gpsGate.loading || m_gpsSource) {
        return;
    }
    if (!m_startup.appActive || !isApplicationActive()) {
        return;
    }
    uint64_t token = 0;
    if (!m_startup.beginAutoGps(&token)) {
        return;
    }
    requestCurrentLocationInternal(true);
}

void SolarController::setStartupPageVisible(bool visible) {
    const bool hadGps = m_gpsGate.loading || m_gpsSource || m_startup.gpsPending;
    m_startup.setPageVisible(visible);
    if (visible) {
        if (m_startup.required) {
            scheduleStartupGpsDispatch();
        }
        return;
    }
    cancelStartupGpsDispatch();
    if (m_startup.required && hadGps) {
        cancelGpsLookup();
    }
}

bool SolarController::continueWithBerlin() {
    if (!m_startup.required) {
        return false;
    }
    cancelGpsLookup();
    QString kind;
    QString detail;
    return applyActiveLocation(QStringLiteral("Berlin"), 52.52, 13.405,
                               QStringLiteral("Europe/Berlin"), &kind, &detail, true,
                               StartupSelection::Berlin);
}

void SolarController::finishGpsWithError(const QString &kind, const QString &detail) {
    const QString resolvedDetail =
        detail.isEmpty() ? errorDetailString(ErrorDetail::Generic) : detail;
    if (m_startup.required) {
        m_startup.cancelGps();
        setStartupError(kind, resolvedDetail);
    }
    m_gpsGate.fail(m_gpsGate.generation, kind.toStdString(), resolvedDetail.toStdString());
    m_gpsLoading = false;
    m_gpsErrorKind = kind;
    m_gpsErrorDetail = resolvedDetail;
    cleanupGps();
    traceStartup(fromToken(solarids::kTraceGpsRequestResult),
                 fromToken(solarids::kTraceResultError));
    emit gpsChanged();
}

void SolarController::requestCurrentLocation() {
    cancelStartupGpsDispatch();
    requestCurrentLocationInternal(false);
}

void SolarController::requestCurrentLocationInternal(bool startupAuto) {
    if (m_startup.required) {
        if (!startupAuto) {
            if (!m_startup.beginManualGps()) {
                return;
            }
        } else if (!m_startup.gpsPending) {
            return;
        }
        clearStartupError();
    } else if (startupAuto) {
        return;
    }
    m_gpsGate.cancel();
    cleanupGps();
    const uint64_t gen = m_gpsGate.begin();
    traceStartup(fromToken(solarids::kTraceGpsRequestStart),
                 QStringLiteral("%1 %2").arg(static_cast<qulonglong>(gen))
                     .arg(startupAuto ? fromToken(solarids::kTraceModeAuto) : fromToken(solarids::kTraceModeManual)));
    m_gpsLoading = true;
    m_gpsErrorKind.clear();
    m_gpsErrorDetail.clear();
    m_gpsStartedMs = QDateTime::currentMSecsSinceEpoch();
    m_gpsRetryPending = false;

    QGeoPositionInfoSource *source = QGeoPositionInfoSource::createDefaultSource(this);
    if (!source) {
        finishGpsWithError(fromToken(solarids::kGpsUnavailable));
        return;
    }
    m_gpsSource = source;

    connect(source, &QGeoPositionInfoSource::positionUpdated, this,
            [this, gen](const QGeoPositionInfo &info) {
        if (gen == m_gpsGate.generation) {
            handleGpsPosition(info, gen);
        }
    });
    connect(source, &QGeoPositionInfoSource::updateTimeout, this, [this, gen]() {
        if (gen == m_gpsGate.generation) {
            scheduleGpsRetry(gen);
        }
    });
    connect(source,
            static_cast<void (QGeoPositionInfoSource::*)(QGeoPositionInfoSource::Error)>(
                &QGeoPositionInfoSource::error),
            this, [this, gen](QGeoPositionInfoSource::Error errorCode) {
        if (gen != m_gpsGate.generation) {
            return;
        }
        if (errorCode == QGeoPositionInfoSource::AccessError) {
            finishGpsWithError(fromToken(solarids::kGpsPermissionDenied));
        } else if (errorCode == QGeoPositionInfoSource::ClosedError) {
            finishGpsWithError(fromToken(solarids::kGpsUnavailable));
        } else if (errorCode != QGeoPositionInfoSource::NoError) {
            finishGpsWithError(fromToken(solarids::kGpsUnavailable));
        }
    });

    if (!m_gpsDeadlineTimer) {
        m_gpsDeadlineTimer = new QTimer(this);
        m_gpsDeadlineTimer->setSingleShot(true);
        connect(m_gpsDeadlineTimer, &QTimer::timeout, this, [this]() {
            if (m_gpsGate.loading) {
                finishGpsWithError(fromToken(solarids::kGpsTimeout));
            }
        });
    }
    m_gpsDeadlineTimer->start(kGpsTimeoutMs);
    emit gpsChanged();
    source->requestUpdate(kGpsTimeoutMs);
}

void SolarController::scheduleGpsRetry(quint64 generation) {
    if (generation != m_gpsGate.generation || !m_gpsSource || m_gpsRetryPending) {
        return;
    }
    const qint64 elapsed = QDateTime::currentMSecsSinceEpoch() - m_gpsStartedMs;
    if (elapsed >= kGpsTimeoutMs) {
        return;
    }
    m_gpsRetryPending = true;
    if (!m_gpsRetryTimer) {
        m_gpsRetryTimer = new QTimer(this);
        m_gpsRetryTimer->setSingleShot(true);
        connect(m_gpsRetryTimer, &QTimer::timeout, this, [this]() {
            m_gpsRetryPending = false;
            if (!m_gpsGate.loading || !m_gpsSource) {
                return;
            }
            const qint64 elapsedNow = QDateTime::currentMSecsSinceEpoch() - m_gpsStartedMs;
            const qint64 remaining = kGpsTimeoutMs - elapsedNow;
            if (remaining > 0) {
                m_gpsSource->requestUpdate(static_cast<int>(remaining));
            }
        });
    }
    m_gpsRetryTimer->start(kGpsRetryDelayMs);
}

void SolarController::handleGpsPosition(const QGeoPositionInfo &info, quint64 generation) {
    if (generation != m_gpsGate.generation || !m_gpsSource) {
        return;
    }
    if (!info.isValid()) {
        scheduleGpsRetry(generation);
        return;
    }
    const QGeoCoordinate coord = info.coordinate();
    if (!coord.isValid() || !validCoordinate(coord.latitude(), coord.longitude())) {
        scheduleGpsRetry(generation);
        return;
    }
    if (!info.timestamp().isValid()) {
        scheduleGpsRetry(generation);
        return;
    }
    const qint64 tsMs = info.timestamp().toUTC().toMSecsSinceEpoch();
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (tsMs <= 0 || tsMs > now + kGpsMaxFutureSkewMs || now - tsMs > kGpsMaxFixAgeMs) {
        scheduleGpsRetry(generation);
        return;
    }
    const QString tz = QTimeZone::systemTimeZoneId();
    if (tz.isEmpty()) {
        finishGpsWithError(fromToken(solarids::kGpsInvalidTimezone));
        return;
    }
    QString kind;
    QString detail;
    if (!applyActiveLocation(fromToken(solarids::kCurrentLocationName), coord.latitude(),
                             coord.longitude(), tz, &kind, &detail, true,
                             StartupSelection::Gps)) {
        finishGpsWithError(kind.isEmpty() ? fromToken(solarids::kGpsInvalidInput) : kind,
                           detail);
        return;
    }
    m_gpsGate.finish(generation);
    m_gpsLoading = false;
    m_gpsErrorKind.clear();
    m_gpsErrorDetail.clear();
    cleanupGps();
    traceStartup(fromToken(solarids::kTraceGpsRequestResult), fromToken(solarids::kTraceResultSuccess));
    emit gpsChanged();
}

void SolarController::cancelGpsLookup() {
    const bool wasStartup = m_startup.required;
    const bool hadGps = m_gpsGate.loading || m_gpsSource || m_startup.gpsPending;
    cancelStartupGpsDispatch();
    m_startup.cancelGps();
    if (!hadGps) {
        return;
    }
    m_gpsGate.cancel();
    m_gpsLoading = false;
    m_gpsErrorKind.clear();
    m_gpsErrorDetail.clear();
    if (wasStartup) {
        m_gpsErrorKind = fromToken(solarids::kGpsCancelled);
        m_gpsErrorDetail = errorDetailString(ErrorDetail::Generic);
    }
    cleanupGps();
    traceStartup(fromToken(solarids::kTraceGpsRequestCancel));
    emit gpsChanged();
}
