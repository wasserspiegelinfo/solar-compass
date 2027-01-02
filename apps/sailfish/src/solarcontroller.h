#ifndef SOLARCONTROLLER_H
#define SOLARCONTROLLER_H

#include <QDate>
#include <QElapsedTimer>
#include <QFutureWatcher>
#include <QGeoPositionInfo>
#include <QList>
#include <QObject>
#include <QSettings>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>
#include <memory>

#include "solarcompass_core.h"
#include "solarstate.h"

class QGeoPositionInfoSource;
class QTimer;

struct EventUiData {
    bool available = false;
    bool hasReason = false;
    QString reason;
    solarcompass::AvailabilityReason reasonValue = solarcompass::AvailabilityReason::NotCrossed;
    QString localTime;
    double azimuth = 0.0;
    bool hasTime = false;
    qint64 epochMs = 0;
};

struct WindowUiData {
    QString id;
    solarcompass::WindowId idCode = solarcompass::WindowId::MorningBlue;
    bool available = false;
    bool hasReason = false;
    QString reason;
    solarcompass::AvailabilityReason reasonValue = solarcompass::AvailabilityReason::NotCrossed;
    QString startTime;
    QString endTime;
    double startAzimuth = 0.0;
    double endAzimuth = 0.0;
    bool hasStart = false;
    bool hasEnd = false;
    qint64 startEpochMs = 0;
    qint64 endEpochMs = 0;
};

struct DialWedgeUiData {
    QString id;
    bool valid = false;
    double startAzimuthDeg = 0.0;
    double deltaDeg = 0.0;
};

struct DayUiData {
    bool ok = false;
    QString errorKind;
    QString errorDetail;
    EventUiData sunrise;
    EventUiData sunset;
    EventUiData solarNoon;
    QVector<WindowUiData> windows;
    solarcompass::DayArcKind dialArcKind = solarcompass::DayArcKind::None;
    double dialArcStartAzimuthDeg = 0.0;
    double dialArcSweepDeg = 0.0;
    QVector<DialWedgeUiData> dialWedges;
};

struct CityUiData {
    QString name;
    double lat = 0.0;
    double lon = 0.0;
    QString tz;
    bool hasState = false;
    QString state;
    QString country;
};

class SolarController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString locationName READ locationName NOTIFY locationChanged)
    Q_PROPERTY(double locationLat READ locationLat NOTIFY locationChanged)
    Q_PROPERTY(double locationLon READ locationLon NOTIFY locationChanged)
    Q_PROPERTY(QString locationTz READ locationTz NOTIFY locationChanged)

    Q_PROPERTY(QString dateText READ dateText NOTIFY dateChanged)
    Q_PROPERTY(int selectedYear READ selectedYear NOTIFY dateChanged)
    Q_PROPERTY(int selectedMonth READ selectedMonth NOTIFY dateChanged)
    Q_PROPERTY(int selectedDay READ selectedDay NOTIFY dateChanged)
    Q_PROPERTY(int selectedMinute READ selectedMinute NOTIFY minuteChanged)
    Q_PROPERTY(QString timeText READ timeText NOTIFY minuteChanged)
    Q_PROPERTY(QString resolvedLocalTime READ resolvedLocalTime NOTIFY minuteChanged)
    Q_PROPERTY(QString resolvedOffsetText READ resolvedOffsetText NOTIFY minuteChanged)
    Q_PROPERTY(QString resolutionKind READ resolutionKind NOTIFY minuteChanged)
    Q_PROPERTY(QString occurrenceKind READ occurrenceKind NOTIFY minuteChanged)
    Q_PROPERTY(bool timeAdjusted READ timeAdjusted NOTIFY minuteChanged)
    Q_PROPERTY(bool usesExplicitInstant READ usesExplicitInstant NOTIFY minuteChanged)
    Q_PROPERTY(qlonglong selectedEpochMs READ selectedEpochMs NOTIFY selectedEpochChanged)
    Q_PROPERTY(QVariantMap coverWindow READ coverWindow NOTIFY coverWindowChanged)
    Q_PROPERTY(QVariantMap relativeStatus READ relativeStatus NOTIFY relativeStatusChanged)
    Q_PROPERTY(bool liveMode READ liveMode NOTIFY liveModeChanged)
    Q_PROPERTY(bool startupLocationRequired READ startupLocationRequired NOTIFY startupLocationRequiredChanged)
    Q_PROPERTY(QString startupErrorKind READ startupErrorKind NOTIFY startupErrorChanged)
    Q_PROPERTY(QString startupErrorDetail READ startupErrorDetail NOTIFY startupErrorChanged)

    Q_PROPERTY(bool hasSun READ hasSun NOTIFY sunChanged)
    Q_PROPERTY(double sunAzimuth READ sunAzimuth NOTIFY sunChanged)
    Q_PROPERTY(double sunMarkerAzimuthDeg READ sunMarkerAzimuthDeg NOTIFY sunChanged)
    Q_PROPERTY(double sunElevation READ sunElevation NOTIFY sunChanged)
    Q_PROPERTY(bool sunBelowHorizon READ sunBelowHorizon NOTIFY sunChanged)
    Q_PROPERTY(bool dialArcFull READ dialArcFull NOTIFY dayChanged)
    Q_PROPERTY(bool dialArcHasArc READ dialArcHasArc NOTIFY dayChanged)
    Q_PROPERTY(double dialArcStartAzimuthDeg READ dialArcStartAzimuthDeg NOTIFY dayChanged)
    Q_PROPERTY(double dialArcSweepDeg READ dialArcSweepDeg NOTIFY dayChanged)
    Q_PROPERTY(QVariantList dialWedges READ dialWedges NOTIFY dayChanged)

    Q_PROPERTY(bool sunriseAvailable READ sunriseAvailable NOTIFY dayChanged)
    Q_PROPERTY(QString sunriseTime READ sunriseTime NOTIFY dayChanged)
    Q_PROPERTY(double sunriseAzimuth READ sunriseAzimuth NOTIFY dayChanged)
    Q_PROPERTY(QString sunriseReason READ sunriseReason NOTIFY dayChanged)
    Q_PROPERTY(bool sunsetAvailable READ sunsetAvailable NOTIFY dayChanged)
    Q_PROPERTY(QString sunsetTime READ sunsetTime NOTIFY dayChanged)
    Q_PROPERTY(double sunsetAzimuth READ sunsetAzimuth NOTIFY dayChanged)
    Q_PROPERTY(QString sunsetReason READ sunsetReason NOTIFY dayChanged)
    Q_PROPERTY(bool solarNoonAvailable READ solarNoonAvailable NOTIFY dayChanged)
    Q_PROPERTY(QString solarNoonTime READ solarNoonTime NOTIFY dayChanged)
    Q_PROPERTY(double solarNoonAzimuth READ solarNoonAzimuth NOTIFY dayChanged)
    Q_PROPERTY(QString solarNoonReason READ solarNoonReason NOTIFY dayChanged)
    Q_PROPERTY(QVariantList scheduleEvents READ scheduleEvents NOTIFY dayChanged)
    Q_PROPERTY(QVariantList windows READ windows NOTIFY dayChanged)
    Q_PROPERTY(bool dayLoading READ dayLoading NOTIFY dayStateChanged)
    Q_PROPERTY(QString dayErrorKind READ dayErrorKind NOTIFY dayStateChanged)
    Q_PROPERTY(QString dayErrorDetail READ dayErrorDetail NOTIFY dayStateChanged)

    Q_PROPERTY(QVariantList savedLocations READ savedLocations NOTIFY savedChanged)
    Q_PROPERTY(bool savedCorrupt READ savedCorrupt NOTIFY savedChanged)
    Q_PROPERTY(QString savedErrorKind READ savedErrorKind NOTIFY savedChanged)
    Q_PROPERTY(QString savedErrorDetail READ savedErrorDetail NOTIFY savedChanged)

    Q_PROPERTY(QVariantList searchResults READ searchResults NOTIFY searchChanged)
    Q_PROPERTY(bool searchLoading READ searchLoading NOTIFY searchChanged)
    Q_PROPERTY(QString searchErrorKind READ searchErrorKind NOTIFY searchChanged)
    Q_PROPERTY(QString searchErrorDetail READ searchErrorDetail NOTIFY searchChanged)

    Q_PROPERTY(bool gpsLoading READ gpsLoading NOTIFY gpsChanged)
    Q_PROPERTY(QString gpsErrorKind READ gpsErrorKind NOTIFY gpsChanged)
    Q_PROPERTY(QString gpsErrorDetail READ gpsErrorDetail NOTIFY gpsChanged)

    Q_PROPERTY(double magneticDeclinationDeg READ magneticDeclinationDeg NOTIFY declinationChanged)
    Q_PROPERTY(bool hasDeclination READ hasDeclination NOTIFY declinationChanged)
    Q_PROPERTY(bool declinationCaution READ declinationCaution NOTIFY declinationChanged)
    Q_PROPERTY(QString declinationState READ declinationState NOTIFY declinationChanged)
    Q_PROPERTY(QString declinationMagnitudeText READ declinationMagnitudeText NOTIFY declinationChanged)
    Q_PROPERTY(double declinationMarkerAzimuthDeg READ declinationMarkerAzimuthDeg NOTIFY declinationChanged)
    Q_PROPERTY(bool compassSensorActive READ compassSensorActive NOTIFY compassSensorActiveChanged)
    Q_PROPERTY(QString compassSensorState READ compassSensorState NOTIFY compassStateChanged)
    Q_PROPERTY(QString compassSensorReason READ compassSensorReason NOTIFY compassStateChanged)
    Q_PROPERTY(QString compassCalibrationState READ compassCalibrationState NOTIFY compassStateChanged)
    Q_PROPERTY(QString compassWarning READ compassWarning NOTIFY compassStateChanged)
    Q_PROPERTY(bool compassNeedleVisible READ compassNeedleVisible NOTIFY compassStateChanged)
    Q_PROPERTY(double compassNeedleRotationDeg READ compassNeedleRotationDeg NOTIFY compassNeedleRotationChanged)
    Q_PROPERTY(int compassNeedleHeadingDeg READ compassNeedleHeadingDeg NOTIFY compassNeedleRotationChanged)

public:
    explicit SolarController(QObject *parent = nullptr);
    ~SolarController() override;

    void initialize();

    QString locationName() const { return m_locationName; }
    double locationLat() const { return m_locationLat; }
    double locationLon() const { return m_locationLon; }
    QString locationTz() const { return m_locationTz; }

    QString dateText() const;
    int selectedYear() const { return m_date.year(); }
    int selectedMonth() const { return m_date.month(); }
    int selectedDay() const { return m_date.day(); }
    int selectedMinute() const { return m_minute; }
    QString timeText() const;
    QString resolvedLocalTime() const { return m_resolvedLocalTime; }
    QString resolvedOffsetText() const { return m_resolvedOffsetText; }
    QString resolutionKind() const { return m_resolutionKind; }
    QString occurrenceKind() const { return m_occurrenceKind; }
    bool timeAdjusted() const { return m_timeAdjusted; }
    bool usesExplicitInstant() const { return m_explicitInstantActive; }
    qlonglong selectedEpochMs() const { return static_cast<qlonglong>(m_selectedEpochMs); }
    QVariantMap coverWindow() const { return m_coverWindow; }
    QVariantMap relativeStatus() const { return m_relativeStatus; }
    bool liveMode() const { return m_liveSession.live; }
    bool startupLocationRequired() const { return m_startup.required; }
    QString startupErrorKind() const { return m_startupErrorKind; }
    QString startupErrorDetail() const { return m_startupErrorDetail; }

    bool hasSun() const { return m_hasSun; }
    double sunAzimuth() const { return m_sunAzimuth; }
    double sunMarkerAzimuthDeg() const { return m_sunMarkerAzimuthDeg; }
    double sunElevation() const { return m_sunElevation; }
    bool sunBelowHorizon() const { return m_sunElevation < 0.0; }
    bool dialArcFull() const { return m_dialArcKind == solarcompass::DayArcKind::Full; }
    bool dialArcHasArc() const { return m_dialArcKind == solarcompass::DayArcKind::Arc; }
    double dialArcStartAzimuthDeg() const { return m_dialArcStartAzimuthDeg; }
    double dialArcSweepDeg() const { return m_dialArcSweepDeg; }
    QVariantList dialWedges() const { return m_dialWedges; }

    bool sunriseAvailable() const { return m_sunrise.available; }
    QString sunriseTime() const { return m_sunrise.localTime; }
    double sunriseAzimuth() const { return m_sunrise.azimuth; }
    QString sunriseReason() const { return m_sunrise.reason; }
    bool sunsetAvailable() const { return m_sunset.available; }
    QString sunsetTime() const { return m_sunset.localTime; }
    double sunsetAzimuth() const { return m_sunset.azimuth; }
    QString sunsetReason() const { return m_sunset.reason; }
    bool solarNoonAvailable() const { return m_solarNoon.available; }
    QString solarNoonTime() const { return m_solarNoon.localTime; }
    double solarNoonAzimuth() const { return m_solarNoon.azimuth; }
    QString solarNoonReason() const { return m_solarNoon.reason; }
    QVariantList scheduleEvents() const { return m_scheduleEvents; }
    QVariantList windows() const { return m_windows; }
    bool dayLoading() const { return m_dayLoading; }
    QString dayErrorKind() const { return m_dayErrorKind; }
    QString dayErrorDetail() const { return m_dayErrorDetail; }

    QVariantList savedLocations() const { return m_savedLocationsVariant; }
    bool savedCorrupt() const { return m_savedCorrupt; }
    QString savedErrorKind() const { return m_savedErrorKind; }
    QString savedErrorDetail() const { return m_savedErrorDetail; }

    QVariantList searchResults() const { return m_searchResultsVariant; }
    bool searchLoading() const { return m_searchLoading; }
    QString searchErrorKind() const { return m_searchErrorKind; }
    QString searchErrorDetail() const { return m_searchErrorDetail; }

    bool gpsLoading() const { return m_gpsLoading; }
    QString gpsErrorKind() const { return m_gpsErrorKind; }
    QString gpsErrorDetail() const { return m_gpsErrorDetail; }

    double magneticDeclinationDeg() const { return m_magneticDeclinationDeg; }
    bool hasDeclination() const { return m_hasDeclination; }
    bool declinationCaution() const { return m_declinationCaution; }
    QString declinationState() const { return m_declinationState; }
    QString declinationMagnitudeText() const { return m_declinationMagnitudeText; }
    double declinationMarkerAzimuthDeg() const { return m_declinationMarkerAzimuthDeg; }
    bool compassSensorActive() const { return m_compassSensorActive; }
    QString compassSensorState() const { return m_compassSensorState; }
    QString compassSensorReason() const { return m_compassSensorReason; }
    QString compassCalibrationState() const { return m_compassCalibrationState; }
    QString compassWarning() const { return m_compassWarning; }
    bool compassNeedleVisible() const { return m_compassNeedleVisible; }
    double compassNeedleRotationDeg() const { return m_compassNeedleRotationDeg; }
    int compassNeedleHeadingDeg() const { return m_compassNeedleHeadingDeg; }

    Q_INVOKABLE QString formatMinuteOfDay(int minute) const;
    Q_INVOKABLE QString formatCoordinates(double lat, double lon) const;
    Q_INVOKABLE QString formatDegrees(double value) const;
    Q_INVOKABLE QString formatSignedDegrees(double value) const;
    Q_INVOKABLE bool dialAzimuthInDayArc(double azimuthDeg) const;

    Q_INVOKABLE void setMinute(int minute);
    Q_INVOKABLE void setDateFromPicker(int year, int month, int day);
    Q_INVOKABLE void resetToNow();
    Q_INVOKABLE void jumpToNow();
    Q_INVOKABLE void beginManualScrub();
    Q_INVOKABLE void refreshLiveForCover();

    Q_INVOKABLE void requestCurrentLocation();
    Q_INVOKABLE void cancelGpsLookup();
    Q_INVOKABLE void setStartupPageVisible(bool visible);
    Q_INVOKABLE bool continueWithBerlin();

    Q_INVOKABLE void setCompassPageActive(bool active);
    Q_INVOKABLE void setCoverActive(bool active);
    Q_INVOKABLE void onCompassReading(double azimuth, double calibrationLevel);
    Q_INVOKABLE void onCompassSensorError();
    Q_INVOKABLE void onAccelerometerReading(double x, double y, double z);
    Q_INVOKABLE void onAccelerometerSensorError();

    Q_INVOKABLE void searchCities(const QString &query);
    Q_INVOKABLE void clearSearch();
    Q_INVOKABLE bool selectSearchResult(int index);
    Q_INVOKABLE bool selectSavedLocation(int index);

    Q_INVOKABLE bool saveCurrentLocation(const QString &name);
    Q_INVOKABLE bool renameSavedLocation(int index, const QString &newName);
    Q_INVOKABLE bool deleteSavedLocation(int index);
    Q_INVOKABLE bool resetSavedLocations();

signals:
    void locationChanged();
    void dateChanged();
    void minuteChanged();
    void sunChanged();
    void dayChanged();
    void dayStateChanged();
    void liveModeChanged();
    void selectedEpochChanged();
    void coverWindowChanged();
    void relativeStatusChanged();
    void startupLocationRequiredChanged();
    void startupErrorChanged();
    void savedChanged();
    void searchChanged();
    void gpsChanged();
    void declinationChanged();
    void compassSensorActiveChanged();
    void compassStateChanged();
    void compassNeedleRotationChanged();

private:
    struct SavedLocationUi {
        QString name;
        double lat = 0.0;
        double lon = 0.0;
        QString tz;
    };

    QString isoDate() const;
    QString settingsFilePath() const;
    bool persistState(const QString &name, double lat, double lon, const QString &tz,
                      const QString &savedJson, QString *errorKind, QString *errorDetail);
    bool applyActiveLocation(const QString &name, double lat, double lon, const QString &tz,
                             QString *errorKind, QString *errorDetail, bool persist = true,
                             StartupSelection startupSelection = StartupSelection::Search);
    bool completeStartupLocation(const QString &name, double lat, double lon, const QString &tz,
                                 QString *errorKind, QString *errorDetail,
                                 StartupSelection startupSelection);
    void setStartupError(const QString &kind, const QString &detail);
    void clearStartupError();
    void setSavedError(const QString &kind, const QString &detail);
    bool guardActiveLocationForSavedAction();
    void refreshSavedVariants();
    bool decodeIntoList(const QString &json, QVector<SavedLocationUi> *out,
                        QString *errorKind, QString *errorDetail) const;

    void requestDayCompute();
    void clearDayData();
    void updateSunForCurrentState();
    void applyLiveCurrentEpoch(qint64 epochMs, bool forceDayRequest);
    bool exitLiveForManualEdit();
    bool isApplicationActive() const;
    void onApplicationActiveChanged(bool active);
    void updateCompassActiveState();
    void scheduleCompassWatchdog();
    void refreshDeclination(bool force);
    void publishCompassState();
    void onCompassWatchdogTick();
    int screenOrientationDegrees() const;
    void scheduleLiveTimer(qint64 nowMs, int offsetSeconds);
    void stopLiveTimer();
    void onLiveTimerTimeout();
    void applyDayData(const DayUiData &data);
    void rebuildScheduleEvents();
    void refreshCoverWindow();
    void refreshRelativeStatus();
    void clearSelectedEpoch();
    void clearSearchState();

    void handleGpsPosition(const QGeoPositionInfo &info, quint64 generation);
    void scheduleGpsRetry(quint64 generation);
    void finishGpsWithError(const QString &kind, const QString &detail = QString());
    void cleanupGps();
    void requestCurrentLocationInternal(bool startupAuto);
    void scheduleStartupGpsDispatch();
    void cancelStartupGpsDispatch();
    void tryStartStartupGps();

    std::unique_ptr<QSettings> m_settings;

    QString m_locationName;
    double m_locationLat = 52.52;
    double m_locationLon = 13.405;
    QString m_locationTz = QStringLiteral("Europe/Berlin");

    QDate m_date;
    int m_minute = 0;
    QString m_resolvedLocalTime;
    QString m_resolvedOffsetText;
    QString m_resolutionKind = QStringLiteral("exact");
    QString m_occurrenceKind = QStringLiteral("unique");
    bool m_timeAdjusted = false;
    bool m_explicitInstantActive = false;
    qint64 m_explicitInstantMs = 0;
    bool m_hasSelectedEpoch = false;
    qint64 m_selectedEpochMs = 0;
    QVariantMap m_coverWindow;
    QVariantMap m_relativeStatus;

    bool m_hasSun = false;
    double m_sunAzimuth = 0.0;
    double m_sunMarkerAzimuthDeg = 0.0;
    double m_sunElevation = 0.0;
    solarcompass::DayArcKind m_dialArcKind = solarcompass::DayArcKind::None;
    double m_dialArcStartAzimuthDeg = 0.0;
    double m_dialArcSweepDeg = 0.0;
    QVariantList m_dialWedges;

    EventUiData m_sunrise;
    EventUiData m_sunset;
    EventUiData m_solarNoon;
    QVector<WindowUiData> m_windowData;
    QVariantList m_windows;
    QVariantList m_scheduleEvents;
    bool m_dayDataReady = false;
    bool m_dayLoading = false;
    QString m_dayErrorKind;
    QString m_dayErrorDetail;
    DayTracker m_dayTracker;

    LiveSession m_liveSession;
    StartupSession m_startup;
    QString m_startupErrorKind;
    QString m_startupErrorDetail;
    QTimer *m_startupGpsDispatchTimer = nullptr;
    QTimer *m_liveTimer = nullptr;
    qint64 m_lastLiveRefreshMs = 0;
    int m_lastLiveOffsetSeconds = 0;

    CompassTrust m_compassTrust;
    bool m_compassPageActive = false;
    bool m_coverActive = false;
    bool m_compassSensorActive = false;
    QTimer *m_compassWatchdogTimer = nullptr;
    QElapsedTimer m_compassMono;
    double m_magneticDeclinationDeg = 0.0;
    bool m_hasDeclination = false;
    bool m_declinationCaution = false;
    QString m_declinationState = QStringLiteral("unavailable");
    QString m_declinationMagnitudeText;
    double m_declinationMarkerAzimuthDeg = 0.0;
    qint64 m_declinationCheckedUtcMs = 0;
    QString m_compassSensorState = QStringLiteral("pending");
    QString m_compassSensorReason = QStringLiteral("warmup");
    QString m_compassCalibrationState = QStringLiteral("pending");
    QString m_compassWarning;
    bool m_compassNeedleVisible = false;
    double m_compassNeedleRotationDeg = 0.0;
    int m_compassNeedleHeadingDeg = 0;

    QString m_savedJson;
    QVector<SavedLocationUi> m_savedList;
    QVariantList m_savedLocationsVariant;
    bool m_savedCorrupt = false;
    QString m_savedErrorKind;
    QString m_savedErrorDetail;

    RequestGate m_searchGate;
    QVector<CityUiData> m_searchCities;
    QVariantList m_searchResultsVariant;
    bool m_searchLoading = false;
    QString m_searchErrorKind;
    QString m_searchErrorDetail;

    RequestGate m_gpsGate;
    bool m_gpsLoading = false;
    QString m_gpsErrorKind;
    QString m_gpsErrorDetail;
    qint64 m_gpsStartedMs = 0;
    QGeoPositionInfoSource *m_gpsSource = nullptr;
    QTimer *m_gpsDeadlineTimer = nullptr;
    QTimer *m_gpsRetryTimer = nullptr;
    bool m_gpsRetryPending = false;
};

#endif // SOLARCONTROLLER_H
