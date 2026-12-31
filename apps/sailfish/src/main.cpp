#ifdef QT_QML_DEBUG
#include <QtQuick>
#endif

#include <sailfishapp.h>
#include <QGuiApplication>
#include <QQmlContext>
#include <QQuickView>
#include <QScopedPointer>

#include "solarcontroller.h"

int main(int argc, char *argv[])
{
    QScopedPointer<QGuiApplication> app(SailfishApp::application(argc, argv));
    app->setOrganizationName(QStringLiteral("org.timgluz"));
    app->setApplicationName(QStringLiteral("harbour-solarcompass"));

    SolarController controller;
    controller.initialize();

    QScopedPointer<QQuickView> view(SailfishApp::createView());
    view->rootContext()->setContextProperty(QStringLiteral("appController"), &controller);
    const QString initialPage = controller.startupLocationRequired()
        ? QStringLiteral("pages/StartupLocationPage.qml")
        : QStringLiteral("pages/CompassPage.qml");
    view->rootContext()->setContextProperty(QStringLiteral("startupInitialPage"), initialPage);
    view->setSource(SailfishApp::pathToMainQml());
    view->show();

    return app->exec();
}
