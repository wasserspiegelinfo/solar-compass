import QtQuick 2.0
import Sailfish.Silica 1.0

ApplicationWindow {
    initialPage: Qt.resolvedUrl(startupInitialPage)
    cover: Qt.resolvedUrl("cover/CoverPage.qml")
    allowedOrientations: defaultAllowedOrientations
}
