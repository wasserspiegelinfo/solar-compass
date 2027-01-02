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

QVariantMap buildAppConstants() {
    QVariantMap constants;
    for (const auto &entry : solarids::appConstantsEntries()) {
        const QString token = QString::fromLatin1(entry.token);
        if (!entry.group) {
            constants.insert(QString::fromLatin1(entry.key), token);
            continue;
        }
        const QString group = QString::fromLatin1(entry.group);
        QVariantMap values = constants.value(group).toMap();
        values.insert(QString::fromLatin1(entry.key), token);
        constants.insert(group, values);
    }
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
