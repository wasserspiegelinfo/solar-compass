#include "solarcontroller.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGeoCoordinate>
#include <QCoreApplication>
#include <QGeoPositionInfoSource>
#include <QGuiApplication>
#include <QScreen>
#include <QStandardPaths>
#include <QTime>
#include <QTimeZone>
#include <QTimer>
#include <QWindow>
#include <QVariantMap>
#include <QtConcurrent>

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

QString errorKindString(ErrorKind kind) {
    switch (kind) {
    case ErrorKind::InvalidInput:
        return QStringLiteral("invalid_input");
    case ErrorKind::InvalidTimezone:
        return QStringLiteral("invalid_timezone");
    case ErrorKind::SkippedDate:
        return QStringLiteral("skipped_date");
    case ErrorKind::InvalidSavedData:
        return QStringLiteral("invalid_saved_data");
    case ErrorKind::NotFound:
        return QStringLiteral("not_found");
    case ErrorKind::Internal:
        return QStringLiteral("internal");
    case ErrorKind::Unavailable:
        return QStringLiteral("unavailable");
    }
    return QStringLiteral("internal");
}

QString indicatorString(TrustIndicator indicator) {
    switch (indicator) {
    case TrustIndicator::Pending:
        return QStringLiteral("pending");
    case TrustIndicator::Good:
        return QStringLiteral("good");
    case TrustIndicator::Bad:
        return QStringLiteral("bad");
    case TrustIndicator::NotApplicable:
        return QStringLiteral("not_applicable");
    }
    return QStringLiteral("pending");
}

QString sensorReasonString(CompassSensorReason reason) {
    switch (reason) {
    case CompassSensorReason::Warmup:
        return QStringLiteral("warmup");
    case CompassSensorReason::Ready:
        return QStringLiteral("ready");
    case CompassSensorReason::NoSensor:
        return QStringLiteral("no_sensor");
    case CompassSensorReason::Stale:
        return QStringLiteral("stale");
    case CompassSensorReason::Invalid:
        return QStringLiteral("invalid");
    }
    return QStringLiteral("warmup");
}

QString warningString(CompassWarning warning) {
    switch (warning) {
    case CompassWarning::None:
        return QString();
    case CompassWarning::HoldFlat:
        return QStringLiteral("hold_flat");
    case CompassWarning::TiltUnavailable:
        return QStringLiteral("tilt_unavailable");
    case CompassWarning::DeclinationUnavailable:
        return QStringLiteral("declination_unavailable");
    case CompassWarning::WeakFieldCaution:
        return QStringLiteral("weak_field_caution");
    }
    return QString();
}

QString reasonString(AvailabilityReason reason) {
    switch (reason) {
    case AvailabilityReason::AlwaysAbove:
        return QStringLiteral("always_above");
    case AvailabilityReason::AlwaysBelow:
        return QStringLiteral("always_below");
    case AvailabilityReason::NotCrossed:
        return QStringLiteral("not_crossed");
    case AvailabilityReason::Tangent:
        return QStringLiteral("tangent");
    case AvailabilityReason::CrossesMidnight:
        return QStringLiteral("crosses_midnight");
    case AvailabilityReason::NoDailyExtremum:
        return QStringLiteral("no_daily_extremum");
    }
    return QStringLiteral("not_crossed");
}

QString resolutionKindString(TimeResolutionKind kind) {
    switch (kind) {
    case TimeResolutionKind::Exact:
        return QStringLiteral("exact");
    case TimeResolutionKind::AmbiguousEarliest:
        return QStringLiteral("ambiguous_earliest");
    case TimeResolutionKind::GapShifted:
        return QStringLiteral("gap_shifted");
    }
    return QStringLiteral("exact");
}

QString occurrenceKindString(LocalOccurrence occurrence) {
    switch (occurrence) {
    case LocalOccurrence::Unique:
        return QStringLiteral("unique");
    case LocalOccurrence::AmbiguousFirst:
        return QStringLiteral("ambiguous_first");
    case LocalOccurrence::AmbiguousSecond:
        return QStringLiteral("ambiguous_second");
    }
    return QStringLiteral("unique");
}

QString windowIdString(WindowId id) {
    switch (id) {
    case WindowId::MorningBlue:
        return QStringLiteral("morning_blue");
    case WindowId::MorningGolden:
        return QStringLiteral("morning_golden");
    case WindowId::EveningGolden:
        return QStringLiteral("evening_golden");
    case WindowId::EveningBlue:
        return QStringLiteral("evening_blue");
    }
    return QStringLiteral("morning_blue");
}

QString localHhMm(const QString &isoDateTime) {
    if (isoDateTime.size() < 16) {
        return QString();
    }
    return isoDateTime.mid(11, 5);
}

QString formatHhMm(int minuteOfDay) {
    const int m = qBound(0, minuteOfDay, 1439);
    return QStringLiteral("%1:%2")
        .arg(m / 60, 2, 10, QLatin1Char('0'))
        .arg(m % 60, 2, 10, QLatin1Char('0'));
}

QString formatUtcOffset(int offsetSeconds) {
    if (offsetSeconds == 0) {
        return QStringLiteral("UTC");
    }
    const int sign = offsetSeconds < 0 ? -1 : 1;
    const int absSeconds = qAbs(offsetSeconds);
    const int hours = absSeconds / 3600;
    const int minutes = (absSeconds % 3600) / 60;
    return QStringLiteral("UTC%1%2:%3")
        .arg(sign < 0 ? QStringLiteral("-") : QStringLiteral("+"))
        .arg(hours, 2, 10, QLatin1Char('0'))
        .arg(minutes, 2, 10, QLatin1Char('0'));
}

EventUiData eventFromFfi(const FfiEvent &event) {
    EventUiData out;
    out.available = event.available;
    out.hasReason = event.has_reason;
    if (event.has_reason) {
        out.reason = reasonString(event.reason);
    }
    out.localTime = localHhMm(fromRust(event.local_datetime));
    out.azimuth = event.azimuth_deg;
    return out;
}

WindowUiData windowFromFfi(const FfiWindow &window) {
    WindowUiData out;
    out.id = windowIdString(window.id);
    out.available = window.available;
    out.hasReason = window.has_reason;
    if (window.has_reason) {
        out.reason = reasonString(window.reason);
    }
    out.startTime = window.has_start ? localHhMm(fromRust(window.start.local_datetime)) : QString();
    out.endTime = window.has_end ? localHhMm(fromRust(window.end.local_datetime)) : QString();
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
        out.error = fromRust(snapshot.error_message);
        return out;
    }
    out.sunrise = eventFromFfi(snapshot.sunrise);
    out.sunset = eventFromFfi(snapshot.sunset);
    out.solarNoon = eventFromFfi(snapshot.solar_noon);
    for (std::size_t i = 0; i < snapshot.windows.size(); ++i) {
        out.windows.push_back(windowFromFfi(snapshot.windows[i]));
    }
    return out;
}

struct SearchUiResult {
    bool ok = false;
    QString errorKind;
    QString error;
    QVector<CityUiData> cities;
};

SearchUiResult runSearchWorker(const QString &query) {
    SearchUiResult out;
    const FfiSearchResult result = search_cities(toRust(query));
    out.ok = result.ok;
    if (!result.ok) {
        out.errorKind = errorKindString(result.error_kind);
        out.error = fromRust(result.error_message);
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
        map.insert(QStringLiteral("id"), window.id);
        map.insert(QStringLiteral("available"), window.available);
        map.insert(QStringLiteral("hasReason"), window.hasReason);
        map.insert(QStringLiteral("reason"), window.reason);
        map.insert(QStringLiteral("startTime"), window.startTime);
        map.insert(QStringLiteral("endTime"), window.endTime);
        map.insert(QStringLiteral("startAzimuth"), window.startAzimuth);
        map.insert(QStringLiteral("endAzimuth"), window.endAzimuth);
        map.insert(QStringLiteral("startEpochMs"),
                   static_cast<qlonglong>(window.startEpochMs));
        map.insert(QStringLiteral("endEpochMs"),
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
    m_coverWindow.insert(QStringLiteral("found"), false);
    m_locationName = QStringLiteral("Berlin");
    m_locationLat = 52.52;
    m_locationLon = 13.405;
    m_locationTz = QStringLiteral("Europe/Berlin");
    const QDateTime now = QDateTime::currentDateTime();
    m_date = now.date();
    m_minute = now.time().hour() * 60 + now.time().minute();
}

SolarController::~SolarController() {
    stopLiveTimer();
    if (m_compassWatchdogTimer) {
        m_compassWatchdogTimer->stop();
    }
    cleanupGps();
}

QString SolarController::timeText() const {
    return formatHhMm(m_minute);
}

QString SolarController::settingsFilePath() const {
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    if (dir.isEmpty()) {
        dir = QDir::homePath() + QStringLiteral("/.config/harbour-solarcompass");
    }
    QDir().mkpath(dir);
    return QDir(dir).filePath(QStringLiteral("settings.ini"));
}

void SolarController::initialize() {
    m_settings.reset(new QSettings(settingsFilePath(), QSettings::IniFormat));
    m_settings->sync();

    m_locationName.clear();
    m_locationLat = 0.0;
    m_locationLon = 0.0;
    m_locationTz.clear();
    bool hasValidStoredActive = false;

    if (m_settings->contains(QStringLiteral("active/name"))
        && m_settings->contains(QStringLiteral("active/lat"))
        && m_settings->contains(QStringLiteral("active/lon"))
        && m_settings->contains(QStringLiteral("active/tz"))) {
        const QString storedName = m_settings->value(QStringLiteral("active/name")).toString();
        const QString latText = m_settings->value(QStringLiteral("active/lat")).toString();
        const QString lonText = m_settings->value(QStringLiteral("active/lon")).toString();
        const QString tz = m_settings->value(QStringLiteral("active/tz")).toString();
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
    m_savedError.clear();
    if (m_settings->contains(QStringLiteral("saved_locations_json"))) {
        const QString raw = m_settings->value(QStringLiteral("saved_locations_json")).toString();
        m_savedJson = raw;
        if (!raw.trimmed().isEmpty()) {
            QString err;
            QString kind;
            if (!decodeIntoList(raw, &m_savedList, &err, &kind)) {
                m_savedList.clear();
                m_savedCorrupt = true;
                m_savedError = err;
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
    m_resolutionKind = QStringLiteral("exact");
    m_occurrenceKind = QStringLiteral("unique");
    m_resolvedLocalTime.clear();
    m_resolvedOffsetText.clear();
    m_hasSun = false;
    m_hasSelectedEpoch = false;
    m_selectedEpochMs = 0;
    m_lastLiveRefreshMs = 0;
    m_lastLiveOffsetSeconds = 0;
    m_startupError.clear();
    m_startupErrorKind.clear();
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
    publishCompassState();
}

bool SolarController::persistState(const QString &name, double lat, double lon,
                                   const QString &tz, const QString &savedJson,
                                   QString *error) {
    if (!m_settings) {
        if (error) {
            *error = QStringLiteral("Settings storage unavailable");
        }
        return false;
    }
    const QString mainPath = settingsFilePath();
    const QString tmpPath = mainPath + QStringLiteral(".tmp");
    QFile::remove(tmpPath);
    {
        QSettings tmp(tmpPath, QSettings::IniFormat);
        tmp.setValue(QStringLiteral("saved_locations_json"), savedJson);
        tmp.setValue(QStringLiteral("active/name"), name);
        tmp.setValue(QStringLiteral("active/lat"), lat);
        tmp.setValue(QStringLiteral("active/lon"), lon);
        tmp.setValue(QStringLiteral("active/tz"), tz);
        tmp.sync();
        if (tmp.status() != QSettings::NoError || !QFile::exists(tmpPath)) {
            QFile::remove(tmpPath);
            if (error) {
                *error = QStringLiteral("Could not write settings");
            }
            return false;
        }
    }
    if (std::rename(tmpPath.toLocal8Bit().constData(), mainPath.toLocal8Bit().constData())
        != 0) {
        QFile::remove(tmpPath);
        if (error) {
            *error = QStringLiteral("Could not replace settings file");
        }
        return false;
    }
    m_settings.reset(new QSettings(mainPath, QSettings::IniFormat));
    m_settings->sync();
    if (m_settings->status() != QSettings::NoError) {
        if (error) {
            *error = QStringLiteral("Could not read updated settings");
        }
        return false;
    }
    return true;
}

bool SolarController::applyActiveLocation(const QString &name, double lat, double lon,
                                          const QString &tz, QString *error,
                                          QString *errorKind, bool persist,
                                          StartupSelection startupSelection) {
    if (m_startup.required) {
        return completeStartupLocation(name, lat, lon, tz, error, errorKind, startupSelection);
    }
    const FfiLocationResult valid = validate_location(toRust(name), lat, lon, toRust(tz));
    if (!valid.ok) {
        if (error) {
            *error = fromRust(valid.error_message);
        }
        if (errorKind) {
            *errorKind = errorKindString(valid.error_kind);
        }
        return false;
    }
    const QString newName = fromRust(valid.name);
    const QString newTz = fromRust(valid.tz);
    if (persist) {
        if (!persistState(newName, valid.lat, valid.lon, newTz, m_savedJson, error)) {
            if (errorKind) {
                *errorKind = QStringLiteral("persist_failed");
            }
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
        applyLiveCurrentEpoch(QDateTime::currentMSecsSinceEpoch(), true);
    } else {
        m_explicitInstantActive = false;
        m_liveSession.manualScrub();
        stopLiveTimer();
        m_hasSun = false;
        clearSelectedEpoch();
        clearDayData();
        m_dayError.clear();
        m_dayErrorKind.clear();
        emit sunChanged();
        emit dayChanged();
        requestDayCompute();
    }
    return true;
}

void SolarController::setStartupError(const QString &kind, const QString &message) {
    m_startupErrorKind = kind;
    m_startupError = message;
    emit startupErrorChanged();
}

void SolarController::clearStartupError() {
    if (m_startupErrorKind.isEmpty() && m_startupError.isEmpty()) {
        return;
    }
    m_startupErrorKind.clear();
    m_startupError.clear();
    emit startupErrorChanged();
}

bool SolarController::guardActiveLocationForSavedAction(const QString &message) {
    if (m_startup.canEditSavedLocations()) {
        return true;
    }
    m_savedError = message;
    emit savedChanged();
    return false;
}

bool SolarController::completeStartupLocation(const QString &name, double lat, double lon,
                                              const QString &tz, QString *error,
                                              QString *errorKind,
                                              StartupSelection startupSelection) {
    const FfiLocationResult valid = validate_location(toRust(name), lat, lon, toRust(tz));
    if (!valid.ok) {
        const QString msg = fromRust(valid.error_message);
        const QString kind = errorKindString(valid.error_kind);
        if (error) {
            *error = msg;
        }
        if (errorKind) {
            *errorKind = kind;
        }
        setStartupError(kind, msg);
        return false;
    }
    const QString newName = fromRust(valid.name);
    const QString newTz = fromRust(valid.tz);
    QString persistError;
    if (!persistState(newName, valid.lat, valid.lon, newTz, m_savedJson, &persistError)) {
        if (error) {
            *error = persistError;
        }
        if (errorKind) {
            *errorKind = QStringLiteral("persist_failed");
        }
        setStartupError(QStringLiteral("persist_failed"), persistError);
        traceStartup(QStringLiteral("persist_failure"), QStringLiteral("startup_selection"));
        return false;
    }

    cancelStartupGpsDispatch();
    m_locationName = newName;
    m_locationLat = valid.lat;
    m_locationLon = valid.lon;
    m_locationTz = newTz;
    clearSearchState();
    clearStartupError();
    if (!m_gpsError.isEmpty() || !m_gpsErrorKind.isEmpty()) {
        m_gpsError.clear();
        m_gpsErrorKind.clear();
        emit gpsChanged();
    }
    if (!m_savedCorrupt && !m_savedError.isEmpty()) {
        m_savedError.clear();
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
    refreshCoverWindow();
}

void SolarController::applyDayData(const DayUiData &data) {
    m_sunrise = data.sunrise;
    m_sunset = data.sunset;
    m_solarNoon = data.solarNoon;
    m_windowData = data.windows;
    m_windows = windowsVariant(data.windows);
}

void SolarController::refreshCoverWindow() {
    QVariantMap map;
    map.insert(QStringLiteral("found"), false);
    const QVector<WindowUiData> &windows = m_windowData;
    if (!m_startup.required && !m_dayLoading && m_dayError.isEmpty()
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
                map.insert(QStringLiteral("found"), true);
                map.insert(QStringLiteral("current"), selection.current);
                map.insert(QStringLiteral("id"), window.id);
                map.insert(QStringLiteral("startTime"), window.startTime);
                map.insert(QStringLiteral("endTime"), window.endTime);
                map.insert(QStringLiteral("startAzimuth"), window.startAzimuth);
                map.insert(QStringLiteral("endAzimuth"), window.endAzimuth);
                map.insert(QStringLiteral("startEpochMs"),
                           static_cast<qlonglong>(window.startEpochMs));
                map.insert(QStringLiteral("endEpochMs"),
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

void SolarController::clearSelectedEpoch() {
    const bool changed = m_hasSelectedEpoch || m_selectedEpochMs != 0;
    m_hasSelectedEpoch = false;
    m_selectedEpochMs = 0;
    if (changed) {
        emit selectedEpochChanged();
    }
}

void SolarController::requestDayCompute() {
    traceStartup(QStringLiteral("day_request"), dateText());
    m_dayError.clear();
    m_dayErrorKind.clear();
    m_dayLoading = true;
    clearDayData();
    emit dayChanged();
    emit dayStateChanged();

    const QString date = dateText();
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
            m_dayError = result.error;
            m_dayErrorKind = result.errorKind;
            m_hasSun = false;
            clearSelectedEpoch();
            emit sunChanged();
            emit dayChanged();
            emit dayStateChanged();
            refreshCoverWindow();
            return;
        }
        applyDayData(result);
        m_dayError.clear();
        m_dayErrorKind.clear();
        emit dayChanged();
        emit dayStateChanged();
        updateSunForCurrentState();
    });
    watcher->setFuture(QtConcurrent::run([name, lat, lon, tz, date]() {
        return runDayCompute(name, lat, lon, tz, date);
    }));
}

void SolarController::updateSunForCurrentState() {
    const QString date = dateText();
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
        m_dayError = fromRust(sun.error_message);
        m_dayErrorKind = errorKindString(sun.error_kind);
        clearSelectedEpoch();
        emit sunChanged();
        emit dayStateChanged();
        refreshCoverWindow();
        return;
    }
    m_sunAzimuth = sun.azimuth_deg;
    m_sunElevation = sun.elevation_deg;
    m_hasSun = true;
    const qint64 epochMs = static_cast<qint64>(sun.resolved.instant_utc_ms);
    const bool epochChanged = !m_hasSelectedEpoch || epochMs != m_selectedEpochMs;
    m_hasSelectedEpoch = true;
    m_selectedEpochMs = epochMs;
    const QString resolved = fromRust(sun.resolved.resolved_local);
    m_resolvedLocalTime = localHhMm(resolved);
    m_resolvedOffsetText = formatUtcOffset(sun.resolved.offset_seconds);
    m_resolutionKind = m_explicitInstantActive
        ? QStringLiteral("exact")
        : resolutionKindString(sun.resolved.kind);
    m_occurrenceKind = occurrenceKindString(sun.resolved.occurrence);
    m_timeAdjusted = !m_explicitInstantActive
        && sun.resolved.kind != TimeResolutionKind::Exact;
    if (epochChanged) {
        emit selectedEpochChanged();
    }
    emit sunChanged();
    emit minuteChanged();
    refreshCoverWindow();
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
    traceStartup(QStringLiteral("live_timer_start"));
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
        m_dayError = fromRust(now.error_message);
        m_dayErrorKind = errorKindString(now.error_kind);
        stopLiveTimer();
        emit dayStateChanged();
        refreshCoverWindow();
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
    const int newMinute =
        qBound(0, local.mid(11, 2).toInt() * 60 + local.mid(14, 2).toInt(), 1439);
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
        traceStartup(QStringLiteral("compass_sensor_start"));
    } else {
        m_compassSensorActive = false;
        if (m_compassWatchdogTimer) {
            m_compassWatchdogTimer->stop();
        }
        m_compassTrust.deactivate();
        traceStartup(QStringLiteral("compass_sensor_stop"));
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
    const bool changed = available != m_hasDeclination || caution != m_declinationCaution
        || declinationDeg != m_magneticDeclinationDeg;
    m_hasDeclination = available;
    m_declinationCaution = caution;
    m_magneticDeclinationDeg = declinationDeg;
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
    m_searchError.clear();
    m_searchErrorKind.clear();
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
    m_searchError.clear();
    m_searchErrorKind.clear();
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
            m_searchError = result.error;
            m_searchErrorKind = result.errorKind;
            m_searchCities.clear();
            m_searchResultsVariant.clear();
            emit searchChanged();
            return;
        }
        m_searchCities = result.cities;
        m_searchResultsVariant.clear();
        for (const auto &city : m_searchCities) {
            QVariantMap map;
            map.insert(QStringLiteral("name"), city.name);
            map.insert(QStringLiteral("lat"), city.lat);
            map.insert(QStringLiteral("lon"), city.lon);
            map.insert(QStringLiteral("tz"), city.tz);
            map.insert(QStringLiteral("hasState"), city.hasState);
            map.insert(QStringLiteral("state"), city.state);
            map.insert(QStringLiteral("country"), city.country);
            map.insert(QStringLiteral("context"),
                       city.hasState ? QStringLiteral("%1, %2").arg(city.state, city.country)
                                     : city.country);
            m_searchResultsVariant.append(map);
        }
        m_searchError.clear();
        m_searchErrorKind.clear();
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
    QString err;
    QString kind;
    if (!applyActiveLocation(city.name, city.lat, city.lon, city.tz, &err, &kind, true,
                             StartupSelection::Search)) {
        m_searchError = err;
        m_searchErrorKind = kind;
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
    QString err;
    QString kind;
    if (!applyActiveLocation(loc.name, loc.lat, loc.lon, loc.tz, &err, &kind, true,
                             StartupSelection::Saved)) {
        m_savedError = err;
        emit savedChanged();
        return false;
    }
    return true;
}

void SolarController::refreshSavedVariants() {
    m_savedLocationsVariant.clear();
    for (const auto &loc : m_savedList) {
        QVariantMap map;
        map.insert(QStringLiteral("name"), loc.name);
        map.insert(QStringLiteral("lat"), loc.lat);
        map.insert(QStringLiteral("lon"), loc.lon);
        map.insert(QStringLiteral("tz"), loc.tz);
        m_savedLocationsVariant.append(map);
    }
}

bool SolarController::decodeIntoList(const QString &json, QVector<SavedLocationUi> *out,
                                     QString *error, QString *errorKind) const {
    const FfiLocationsResult decoded = decode_saved_locations(toRust(json));
    if (!decoded.ok) {
        if (error) {
            *error = fromRust(decoded.error_message);
        }
        if (errorKind) {
            *errorKind = errorKindString(decoded.error_kind);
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
    if (!guardActiveLocationForSavedAction(QStringLiteral("Choose a location first."))) {
        return false;
    }
    if (m_savedCorrupt) {
        m_savedError = QStringLiteral(
            "Saved locations data is corrupt. Reset saved locations before saving.");
        emit savedChanged();
        return false;
    }
    const FfiJsonResult added = saved_add(toRust(m_savedJson), toRust(name), m_locationLat,
                                          m_locationLon, toRust(m_locationTz));
    if (!added.ok) {
        m_savedError = fromRust(added.error_message);
        emit savedChanged();
        return false;
    }
    const QString json = fromRust(added.json);
    QVector<SavedLocationUi> newList;
    QString err;
    QString kind;
    if (!decodeIntoList(json, &newList, &err, &kind)) {
        m_savedError = err;
        emit savedChanged();
        return false;
    }
    if (!persistState(m_locationName, m_locationLat, m_locationLon, m_locationTz, json, &err)) {
        m_savedError = err;
        emit savedChanged();
        return false;
    }
    m_savedJson = json;
    m_savedList = newList;
    m_savedCorrupt = false;
    m_savedError.clear();
    refreshSavedVariants();
    emit savedChanged();
    return true;
}
bool SolarController::renameSavedLocation(int index, const QString &newName) {
    if (!guardActiveLocationForSavedAction(QStringLiteral("Choose a location first."))) {
        return false;
    }
    if (m_savedCorrupt) {
        m_savedError = QStringLiteral(
            "Saved locations data is corrupt. Reset saved locations before renaming.");
        emit savedChanged();
        return false;
    }
    if (index < 0 || index >= m_savedList.size()) {
        return false;
    }
    const SavedLocationUi old = m_savedList[index];
    const FfiJsonResult renamed = saved_rename(toRust(m_savedJson), static_cast<uint32_t>(index),
                                               toRust(newName));
    if (!renamed.ok) {
        m_savedError = fromRust(renamed.error_message);
        emit savedChanged();
        return false;
    }
    const QString json = fromRust(renamed.json);
    QVector<SavedLocationUi> newList;
    QString err;
    QString kind;
    if (!decodeIntoList(json, &newList, &err, &kind)) {
        m_savedError = err;
        emit savedChanged();
        return false;
    }
    const bool activeWasOld = m_locationName == old.name && m_locationLat == old.lat
        && m_locationLon == old.lon && m_locationTz == old.tz;
    const QString newActiveName =
        activeWasOld && index < newList.size() ? newList[index].name : m_locationName;
    if (!persistState(newActiveName, m_locationLat, m_locationLon, m_locationTz, json, &err)) {
        m_savedError = err;
        emit savedChanged();
        return false;
    }
    m_savedJson = json;
    m_savedList = newList;
    m_savedCorrupt = false;
    m_savedError.clear();
    if (activeWasOld) {
        m_locationName = newActiveName;
        emit locationChanged();
    }
    refreshSavedVariants();
    emit savedChanged();
    return true;
}
bool SolarController::deleteSavedLocation(int index) {
    if (!guardActiveLocationForSavedAction(QStringLiteral("Choose a location first."))) {
        return false;
    }
    if (m_savedCorrupt) {
        m_savedError = QStringLiteral(
            "Saved locations data is corrupt. Reset saved locations before deleting.");
        emit savedChanged();
        return false;
    }
    if (index < 0 || index >= m_savedList.size()) {
        return false;
    }
    const FfiJsonResult deleted =
        saved_delete(toRust(m_savedJson), static_cast<uint32_t>(index));
    if (!deleted.ok) {
        m_savedError = fromRust(deleted.error_message);
        emit savedChanged();
        return false;
    }
    const QString json = fromRust(deleted.json);
    QVector<SavedLocationUi> newList;
    QString err;
    QString kind;
    if (!decodeIntoList(json, &newList, &err, &kind)) {
        m_savedError = err;
        emit savedChanged();
        return false;
    }
    if (!persistState(m_locationName, m_locationLat, m_locationLon, m_locationTz, json, &err)) {
        m_savedError = err;
        emit savedChanged();
        return false;
    }
    m_savedJson = json;
    m_savedList = newList;
    m_savedCorrupt = false;
    m_savedError.clear();
    refreshSavedVariants();
    emit savedChanged();
    return true;
}
bool SolarController::resetSavedLocations() {
    if (!guardActiveLocationForSavedAction(QStringLiteral("Choose a location first."))) {
        return false;
    }
    rust::Vec<FfiLocation> empty;
    const FfiJsonResult encoded = encode_saved_locations(std::move(empty));
    if (!encoded.ok) {
        m_savedError = fromRust(encoded.error_message);
        emit savedChanged();
        return false;
    }
    const QString json = fromRust(encoded.json);
    QString err;
    QVector<SavedLocationUi> emptyList;
    if (!persistState(m_locationName, m_locationLat, m_locationLon, m_locationTz, json, &err)) {
        m_savedError = err;
        emit savedChanged();
        return false;
    }
    m_savedJson = json;
    m_savedList.clear();
    m_savedCorrupt = false;
    m_savedError.clear();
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
    QString err;
    QString kind;
    return applyActiveLocation(QStringLiteral("Berlin"), 52.52, 13.405,
                               QStringLiteral("Europe/Berlin"), &err, &kind, true,
                               StartupSelection::Berlin);
}

void SolarController::finishGpsWithError(const QString &kind, const QString &message) {
    if (m_startup.required) {
        m_startup.cancelGps();
        setStartupError(kind, message);
    }
    m_gpsGate.fail(m_gpsGate.generation, kind.toStdString(), message.toStdString());
    m_gpsLoading = false;
    m_gpsError = message;
    m_gpsErrorKind = kind;
    cleanupGps();
    traceStartup(QStringLiteral("gps_request_result"), QStringLiteral("error"));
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
    traceStartup(QStringLiteral("gps_request_start"),
                 QStringLiteral("%1 %2").arg(static_cast<qulonglong>(gen))
                     .arg(startupAuto ? QStringLiteral("auto") : QStringLiteral("manual")));
    m_gpsLoading = true;
    m_gpsError.clear();
    m_gpsErrorKind.clear();
    m_gpsStartedMs = QDateTime::currentMSecsSinceEpoch();
    m_gpsRetryPending = false;

    QGeoPositionInfoSource *source = QGeoPositionInfoSource::createDefaultSource(this);
    if (!source) {
        finishGpsWithError(QStringLiteral("unavailable"),
                           QStringLiteral("Location is unavailable. Check that Positioning is "
                                          "enabled for Solar Compass in Sailfish Settings and try "
                                          "again."));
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
            finishGpsWithError(QStringLiteral("permission_denied"),
                               QStringLiteral("Location permission is denied. Enable Positioning "
                                              "for Solar Compass in Sailfish Settings and try "
                                              "again."));
        } else if (errorCode == QGeoPositionInfoSource::ClosedError) {
            finishGpsWithError(QStringLiteral("unavailable"),
                               QStringLiteral("Positioning is turned off. Enable it in Sailfish "
                                              "Settings and try again."));
        } else if (errorCode != QGeoPositionInfoSource::NoError) {
            finishGpsWithError(QStringLiteral("unavailable"),
                               QStringLiteral("Location could not be determined. Check Positioning "
                                              "in Sailfish Settings and retry."));
        }
    });

    if (!m_gpsDeadlineTimer) {
        m_gpsDeadlineTimer = new QTimer(this);
        m_gpsDeadlineTimer->setSingleShot(true);
        connect(m_gpsDeadlineTimer, &QTimer::timeout, this, [this]() {
            if (m_gpsGate.loading) {
                finishGpsWithError(QStringLiteral("timeout"),
                                   QStringLiteral("Location lookup timed out. Try again."));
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
        finishGpsWithError(QStringLiteral("invalid_timezone"),
                           QStringLiteral("The device time zone is unavailable. Set a time zone "
                                          "in Sailfish Settings and try again."));
        return;
    }
    QString err;
    QString kind;
    if (!applyActiveLocation(QStringLiteral("Current location"), coord.latitude(),
                             coord.longitude(), tz, &err, &kind, true,
                             StartupSelection::Gps)) {
        finishGpsWithError(kind.isEmpty() ? QStringLiteral("invalid_input") : kind,
                           err.isEmpty() ? QStringLiteral("Location could not be applied") : err);
        return;
    }
    m_gpsGate.finish(generation);
    m_gpsLoading = false;
    m_gpsError.clear();
    m_gpsErrorKind.clear();
    cleanupGps();
    traceStartup(QStringLiteral("gps_request_result"), QStringLiteral("success"));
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
    m_gpsError.clear();
    m_gpsErrorKind.clear();
    if (wasStartup) {
        m_gpsErrorKind = QStringLiteral("cancelled");
        m_gpsError = QStringLiteral("Location lookup cancelled.");
    }
    cleanupGps();
    traceStartup(QStringLiteral("gps_request_cancel"));
    emit gpsChanged();
}
