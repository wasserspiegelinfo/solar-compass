import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

CoverBackground {
    id: cover

    SolarText {
        id: labels
    }

    readonly property bool hasLocation: !appController.startupLocationRequired
    readonly property bool compact: cover.size === Cover.Small
    readonly property var win: appController.coverWindow
    readonly property bool hasWindow: win.found === true
        && !appController.dayLoading && appController.dayErrorKind === ""



    function windowText() {
        if (appController.dayLoading)
            return qsTr("Loading schedule…")
        if (appController.dayErrorKind !== "")
            return qsTr("Schedule unavailable")
        if (hasWindow) {
            if (win.current)
                return qsTr("Now: %1").arg(labels.windowTitle(win.id))
            return qsTr("Next: %1").arg(labels.windowTitle(win.id))
        }
        return qsTr("No light window today")
    }

    function windowTimeText() {
        if (!hasWindow)
            return ""
        return win.current
            ? win.startTime + " – " + win.endTime
            : win.startTime
    }

    onStatusChanged: {
        appController.setCoverActive(status === Cover.Active)
        if (status === Cover.Active)
            appController.refreshLiveForCover()
    }

    Component.onCompleted: {
        appController.setCoverActive(status === Cover.Active)
        if (status === Cover.Active)
            appController.refreshLiveForCover()
    }

    Component.onDestruction: appController.setCoverActive(false)

    Column {
        anchors.centerIn: parent
        width: parent.width - Theme.paddingMedium * 2
        spacing: cover.compact ? Theme.paddingSmall / 2 : Theme.paddingSmall

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            truncationMode: TruncationMode.Fade
            font.pixelSize: cover.compact ? Theme.fontSizeSmall : Theme.fontSizeMedium
            color: Theme.highlightColor
            text: qsTr("Solar Compass")
        }

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            truncationMode: TruncationMode.Fade
            font.pixelSize: Theme.fontSizeExtraSmall
            color: Theme.secondaryColor
            text: cover.hasLocation ? labels.locationName(appController.locationName) : qsTr("Choose a location")
        }

        Label {
            visible: cover.hasLocation
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            font.pixelSize: Theme.fontSizeExtraSmall
            color: Theme.secondaryColor
            text: appController.dateText
        }

        Label {
            visible: cover.hasLocation
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            font.pixelSize: cover.compact ? Theme.fontSizeSmall : Theme.fontSizeMedium
            color: Theme.primaryColor
            text: appController.timeText + " · "
                + (appController.liveMode ? qsTr("Live") : qsTr("Selected"))
        }

        Label {
            visible: cover.hasLocation && appController.hasSun
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            font.pixelSize: Theme.fontSizeExtraSmall
            color: Theme.primaryColor
            text: appController.formatDegrees(appController.sunAzimuth) + " · "
                + appController.formatDegrees(appController.sunElevation)
        }

        Label {
            visible: cover.hasLocation && appController.hasSun
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            font.pixelSize: Theme.fontSizeExtraSmall
            color: appController.sunBelowHorizon ? Theme.secondaryColor : Theme.highlightColor
            text: appController.sunBelowHorizon
                ? qsTr("below horizon")
                : qsTr("above horizon")
        }

        Label {
            visible: cover.hasLocation && !appController.hasSun
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            font.pixelSize: Theme.fontSizeExtraSmall
            color: Theme.secondaryColor
            text: appController.dayLoading
                ? qsTr("Loading…")
                : qsTr("Sun unavailable")
        }

        Row {
            visible: cover.hasLocation && cover.hasWindow
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: Theme.paddingSmall

            Rectangle {
                y: (parent.height - height) / 2
                width: Math.max(4, Theme.paddingSmall / 2)
                height: windowTitleLabel.height * 0.8
                radius: width / 2
                color: labels.windowColor(cover.win.id)
            }

            Label {
                id: windowTitleLabel
                width: cover.width - Theme.paddingMedium * 2
                    - Math.max(4, Theme.paddingSmall / 2) - Theme.paddingSmall
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.primaryColor
                text: cover.windowText()
            }
        }

        Label {
            visible: cover.hasLocation && !cover.hasWindow
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            font.pixelSize: Theme.fontSizeExtraSmall
            color: Theme.secondaryColor
            text: cover.windowText()
        }

        Label {
            visible: cover.hasLocation && cover.hasWindow
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            font.pixelSize: Theme.fontSizeExtraSmall
            color: Theme.secondaryColor
            text: cover.windowTimeText()
        }
    }

    CoverActionList {
        enabled: !appController.startupLocationRequired && !appController.liveMode

        CoverAction {
            iconSource: appConstants.icon.coverRefresh
            onTriggered: appController.resetToNow()
        }
    }
}
