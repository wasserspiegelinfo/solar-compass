#ifdef QT_QML_DEBUG
#include <QtQuick>
#endif

#include <sailfishapp.h>
#include <QGuiApplication>
#include <QQmlContext>
#include <QQuickView>
#include <QScopedPointer>
#include <QVariantMap>

#include "solarcontroller.h"
#include "solarids.h"

using namespace solarcompass;

namespace {

QString token(const char *value) {
    return QString::fromLatin1(value);
}

QVariantMap buildAppConstants() {
    QVariantMap resolution;
    resolution.insert(QStringLiteral("exact"),
                      token(solarids::resolutionKindToken(TimeResolutionKind::Exact)));
    resolution.insert(
        QStringLiteral("ambiguousEarliest"),
        token(solarids::resolutionKindToken(TimeResolutionKind::AmbiguousEarliest)));
    resolution.insert(QStringLiteral("gapShifted"),
                      token(solarids::resolutionKindToken(TimeResolutionKind::GapShifted)));

    QVariantMap occurrence;
    occurrence.insert(QStringLiteral("unique"),
                      token(solarids::occurrenceToken(LocalOccurrence::Unique)));
    occurrence.insert(
        QStringLiteral("ambiguousFirst"),
        token(solarids::occurrenceToken(LocalOccurrence::AmbiguousFirst)));
    occurrence.insert(
        QStringLiteral("ambiguousSecond"),
        token(solarids::occurrenceToken(LocalOccurrence::AmbiguousSecond)));

    QVariantMap reason;
    reason.insert(QStringLiteral("alwaysAbove"),
                  token(solarids::availabilityReasonToken(AvailabilityReason::AlwaysAbove)));
    reason.insert(QStringLiteral("alwaysBelow"),
                  token(solarids::availabilityReasonToken(AvailabilityReason::AlwaysBelow)));
    reason.insert(QStringLiteral("notCrossed"),
                  token(solarids::availabilityReasonToken(AvailabilityReason::NotCrossed)));
    reason.insert(QStringLiteral("tangent"),
                  token(solarids::availabilityReasonToken(AvailabilityReason::Tangent)));
    reason.insert(
        QStringLiteral("crossesMidnight"),
        token(solarids::availabilityReasonToken(AvailabilityReason::CrossesMidnight)));
    reason.insert(
        QStringLiteral("noDailyExtremum"),
        token(solarids::availabilityReasonToken(AvailabilityReason::NoDailyExtremum)));

    QVariantMap window;
    window.insert(QStringLiteral("morningBlue"),
                  token(solarids::windowIdToken(WindowId::MorningBlue)));
    window.insert(QStringLiteral("morningGolden"),
                  token(solarids::windowIdToken(WindowId::MorningGolden)));
    window.insert(QStringLiteral("eveningGolden"),
                  token(solarids::windowIdToken(WindowId::EveningGolden)));
    window.insert(QStringLiteral("eveningBlue"),
                  token(solarids::windowIdToken(WindowId::EveningBlue)));

    QVariantMap indicator;
    indicator.insert(QStringLiteral("pending"),
                     token(solarids::trustIndicatorToken(TrustIndicator::Pending)));
    indicator.insert(QStringLiteral("good"),
                     token(solarids::trustIndicatorToken(TrustIndicator::Good)));
    indicator.insert(QStringLiteral("bad"),
                     token(solarids::trustIndicatorToken(TrustIndicator::Bad)));
    indicator.insert(
        QStringLiteral("notApplicable"),
        token(solarids::trustIndicatorToken(TrustIndicator::NotApplicable)));

    QVariantMap sensorReason;
    sensorReason.insert(
        QStringLiteral("warmup"),
        token(solarids::sensorReasonToken(CompassSensorReason::Warmup)));
    sensorReason.insert(
        QStringLiteral("ready"),
        token(solarids::sensorReasonToken(CompassSensorReason::Ready)));
    sensorReason.insert(
        QStringLiteral("noSensor"),
        token(solarids::sensorReasonToken(CompassSensorReason::NoSensor)));
    sensorReason.insert(
        QStringLiteral("stale"),
        token(solarids::sensorReasonToken(CompassSensorReason::Stale)));
    sensorReason.insert(
        QStringLiteral("invalid"),
        token(solarids::sensorReasonToken(CompassSensorReason::Invalid)));

    QVariantMap warning;
    warning.insert(QStringLiteral("none"),
                   token(solarids::warningToken(CompassWarning::None)));
    warning.insert(QStringLiteral("holdFlat"),
                   token(solarids::warningToken(CompassWarning::HoldFlat)));
    warning.insert(
        QStringLiteral("tiltUnavailable"),
        token(solarids::warningToken(CompassWarning::TiltUnavailable)));
    warning.insert(
        QStringLiteral("declinationUnavailable"),
        token(solarids::warningToken(CompassWarning::DeclinationUnavailable)));
    warning.insert(
        QStringLiteral("weakFieldCaution"),
        token(solarids::warningToken(CompassWarning::WeakFieldCaution)));

    QVariantMap errorKind;
    errorKind.insert(
        QStringLiteral("invalidInput"),
        token(solarids::errorKindToken(ErrorKind::InvalidInput)));
    errorKind.insert(
        QStringLiteral("invalidTimezone"),
        token(solarids::errorKindToken(ErrorKind::InvalidTimezone)));
    errorKind.insert(QStringLiteral("skippedDate"),
                     token(solarids::errorKindToken(ErrorKind::SkippedDate)));
    errorKind.insert(
        QStringLiteral("invalidSavedData"),
        token(solarids::errorKindToken(ErrorKind::InvalidSavedData)));
    errorKind.insert(QStringLiteral("notFound"),
                     token(solarids::errorKindToken(ErrorKind::NotFound)));
    errorKind.insert(QStringLiteral("internal"),
                     token(solarids::errorKindToken(ErrorKind::Internal)));
    errorKind.insert(QStringLiteral("unavailable"),
                     token(solarids::errorKindToken(ErrorKind::Unavailable)));

    QVariantMap errorDetail;
    errorDetail.insert(QStringLiteral("generic"),
                       token(solarids::errorDetailToken(ErrorDetail::Generic)));
    errorDetail.insert(QStringLiteral("emptyName"),
                       token(solarids::errorDetailToken(ErrorDetail::EmptyName)));
    errorDetail.insert(QStringLiteral("duplicateName"),
                       token(solarids::errorDetailToken(ErrorDetail::DuplicateName)));
    errorDetail.insert(
        QStringLiteral("invalidCoordinates"),
        token(solarids::errorDetailToken(ErrorDetail::InvalidCoordinates)));
    errorDetail.insert(QStringLiteral("invalidDate"),
                       token(solarids::errorDetailToken(ErrorDetail::InvalidDate)));
    errorDetail.insert(QStringLiteral("skippedDate"),
                       token(solarids::errorDetailToken(ErrorDetail::SkippedDate)));
    errorDetail.insert(
        QStringLiteral("corruptSavedData"),
        token(solarids::errorDetailToken(ErrorDetail::CorruptSavedData)));

    QVariantMap relativeStatusKind;
    relativeStatusKind.insert(
        QStringLiteral("loading"),
        token(solarids::relativeStatusKindToken(RelativeStatusKind::Loading)));
    relativeStatusKind.insert(
        QStringLiteral("current"),
        token(solarids::relativeStatusKindToken(RelativeStatusKind::Current)));
    relativeStatusKind.insert(
        QStringLiteral("upcoming"),
        token(solarids::relativeStatusKindToken(RelativeStatusKind::Upcoming)));
    relativeStatusKind.insert(
        QStringLiteral("past"), token(solarids::relativeStatusKindToken(RelativeStatusKind::Past)));
    relativeStatusKind.insert(
        QStringLiteral("unavailable"),
        token(solarids::relativeStatusKindToken(RelativeStatusKind::Unavailable)));

    QVariantMap boundaryKind;
    boundaryKind.insert(
        QStringLiteral("sunrise"),
        token(solarids::relativeBoundaryKindToken(RelativeBoundaryKind::Sunrise)));
    boundaryKind.insert(
        QStringLiteral("sunset"),
        token(solarids::relativeBoundaryKindToken(RelativeBoundaryKind::Sunset)));
    boundaryKind.insert(
        QStringLiteral("solarNoon"),
        token(solarids::relativeBoundaryKindToken(RelativeBoundaryKind::SolarNoon)));
    boundaryKind.insert(
        QStringLiteral("windowStart"),
        token(solarids::relativeBoundaryKindToken(RelativeBoundaryKind::WindowStart)));
    boundaryKind.insert(
        QStringLiteral("windowEnd"),
        token(solarids::relativeBoundaryKindToken(RelativeBoundaryKind::WindowEnd)));

    QVariantMap statusReason;
    statusReason.insert(
        QStringLiteral("polarDay"),
        token(solarids::relativeUnavailableReasonToken(RelativeUnavailableReason::PolarDay)));
    statusReason.insert(
        QStringLiteral("polarNight"),
        token(solarids::relativeUnavailableReasonToken(RelativeUnavailableReason::PolarNight)));
    statusReason.insert(
        QStringLiteral("crossesMidnight"),
        token(solarids::relativeUnavailableReasonToken(
            RelativeUnavailableReason::CrossesMidnight)));
    statusReason.insert(
        QStringLiteral("noEvents"),
        token(solarids::relativeUnavailableReasonToken(RelativeUnavailableReason::NoEvents)));
    statusReason.insert(
        QStringLiteral("skippedDate"),
        token(solarids::relativeUnavailableReasonToken(RelativeUnavailableReason::SkippedDate)));
    statusReason.insert(
        QStringLiteral("scheduleError"),
        token(solarids::relativeUnavailableReasonToken(
            RelativeUnavailableReason::ScheduleError)));

    QVariantMap gpsError;
    gpsError.insert(QStringLiteral("permissionDenied"), token(solarids::kGpsPermissionDenied));
    gpsError.insert(QStringLiteral("timeout"), token(solarids::kGpsTimeout));
    gpsError.insert(QStringLiteral("unavailable"), token(solarids::kGpsUnavailable));
    gpsError.insert(QStringLiteral("invalidTimezone"),
                    token(solarids::kGpsInvalidTimezone));
    gpsError.insert(QStringLiteral("cancelled"), token(solarids::kGpsCancelled));
    gpsError.insert(QStringLiteral("persistFailed"), token(solarids::kGpsPersistFailed));
    gpsError.insert(QStringLiteral("invalidInput"), token(solarids::kGpsInvalidInput));
    gpsError.insert(QStringLiteral("activeRequired"), token(solarids::kGpsActiveRequired));

    QVariantMap icon;
    icon.insert(QStringLiteral("edit"), token(solarids::kIconEdit));
    icon.insert(QStringLiteral("delete"), token(solarids::kIconDelete));
    icon.insert(QStringLiteral("coverRefresh"), token(solarids::kIconCoverRefresh));

    QVariantMap colors;
    colors.insert(QStringLiteral("windowMorningBlue"),
                  token(solarids::kWindowMorningBlueColor));
    colors.insert(QStringLiteral("windowMorningGolden"),
                  token(solarids::kWindowMorningGoldenColor));
    colors.insert(QStringLiteral("windowEveningGolden"),
                  token(solarids::kWindowEveningGoldenColor));
    colors.insert(QStringLiteral("windowEveningBlue"),
                  token(solarids::kWindowEveningBlueColor));
    colors.insert(QStringLiteral("indicatorGood"), token(solarids::kIndicatorGoodColor));
    colors.insert(QStringLiteral("indicatorBad"), token(solarids::kIndicatorBadColor));
    colors.insert(QStringLiteral("compassNeedle"), token(solarids::kCompassNeedleColor));
    colors.insert(QStringLiteral("sun"), token(solarids::kSunColor));
    colors.insert(QStringLiteral("dialHalo"), token(solarids::kDialHaloColor));
    colors.insert(QStringLiteral("dialDaySkyInner"),
                  token(solarids::kDialDaySkyInnerColor));
    colors.insert(QStringLiteral("dialDaySkyOuter"),
                  token(solarids::kDialDaySkyOuterColor));
    colors.insert(QStringLiteral("dialNightSkyInner"),
                  token(solarids::kDialNightSkyInnerColor));
    colors.insert(QStringLiteral("dialNightSkyOuter"),
                  token(solarids::kDialNightSkyOuterColor));
    colors.insert(QStringLiteral("dialStar"), token(solarids::kDialStarColor));

    QVariantMap constants;
    constants.insert(QStringLiteral("currentLocationName"),
                     token(solarids::kCurrentLocationName));
    constants.insert(QStringLiteral("resolution"), resolution);
    constants.insert(QStringLiteral("occurrence"), occurrence);
    constants.insert(QStringLiteral("reason"), reason);
    constants.insert(QStringLiteral("window"), window);
    constants.insert(QStringLiteral("indicator"), indicator);
    constants.insert(QStringLiteral("sensorReason"), sensorReason);
    constants.insert(QStringLiteral("warning"), warning);
    constants.insert(QStringLiteral("errorKind"), errorKind);
    constants.insert(QStringLiteral("errorDetail"), errorDetail);
    constants.insert(QStringLiteral("relativeStatusKind"), relativeStatusKind);
    constants.insert(QStringLiteral("boundaryKind"), boundaryKind);
    constants.insert(QStringLiteral("statusReason"), statusReason);
    constants.insert(QStringLiteral("gpsError"), gpsError);
    constants.insert(QStringLiteral("icon"), icon);
    constants.insert(QStringLiteral("colors"), colors);
    return constants;
}

} // namespace

int main(int argc, char *argv[])
{
    QScopedPointer<QGuiApplication> app(SailfishApp::application(argc, argv));
    app->setOrganizationName(QStringLiteral("org.timgluz"));
    app->setApplicationName(QStringLiteral("harbour-solarcompass"));

    SolarController controller;
    controller.initialize();

    QScopedPointer<QQuickView> view(SailfishApp::createView());
    view->rootContext()->setContextProperty(QStringLiteral("appController"), &controller);
    view->rootContext()->setContextProperty(QStringLiteral("appConstants"),
                                            buildAppConstants());
    const QString initialPage = controller.startupLocationRequired()
        ? QStringLiteral("pages/StartupLocationPage.qml")
        : QStringLiteral("pages/CompassPage.qml");
    view->rootContext()->setContextProperty(QStringLiteral("startupInitialPage"), initialPage);
    view->setSource(SailfishApp::pathToMainQml());
    view->show();

    return app->exec();
}
