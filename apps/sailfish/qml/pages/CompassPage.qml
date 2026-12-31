import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    function reasonText(reason) {
        if (reason === "always_above")
            return qsTr("Sun always above threshold")
        if (reason === "always_below")
            return qsTr("Sun always below threshold")
        if (reason === "not_crossed")
            return qsTr("Threshold not crossed")
        if (reason === "tangent")
            return qsTr("Only touches threshold")
        if (reason === "crosses_midnight")
            return qsTr("Crosses midnight")
        if (reason === "no_daily_extremum")
            return qsTr("No daily solar noon")
        return qsTr("Unavailable")
    }

    function windowTitle(id) {
        if (id === "morning_blue")
            return qsTr("Morning blue hour")
        if (id === "morning_golden")
            return qsTr("Morning golden hour")
        if (id === "evening_golden")
            return qsTr("Evening golden hour")
        if (id === "evening_blue")
            return qsTr("Evening blue hour")
        return id
    }

    function formatAzimuth(value) {
        return Number(value).toFixed(1) + "°"
    }

    SilicaFlickable {
        id: flickable
        anchors.fill: parent
        contentHeight: contentColumn.height + Theme.paddingLarge

        PullDownMenu {
            MenuItem {
                text: qsTr("Select location")
                onClicked: pageStack.push(Qt.resolvedUrl("LocationsPage.qml"))
            }
            MenuItem {
                text: qsTr("Switch date")
                onClicked: {
                    // Local noon avoids device-zone conversion around midnight/DST.
                    dateDialog.date = new Date(appController.selectedYear,
                                               appController.selectedMonth - 1,
                                               appController.selectedDay, 12, 0, 0)
                    dateDialog.open()
                }
            }
            MenuItem {
                text: qsTr("Jump to Now")
                onClicked: appController.jumpToNow()
            }
        }

        Column {
            id: contentColumn
            width: parent.width
            spacing: Theme.paddingMedium

            PageHeader {
                title: qsTr("Solar Compass")
                description: appController.locationName + " • "
                    + Number(appController.locationLat).toFixed(4) + ", "
                    + Number(appController.locationLon).toFixed(4) + " • "
                    + appController.dateText
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryColor
                text: qsTr("Time zone: %1").arg(appController.locationTz)
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: appController.dayLoading
                horizontalAlignment: Text.AlignHCenter
                color: Theme.highlightColor
                font.pixelSize: Theme.fontSizeSmall
                text: qsTr("Calculating solar schedule…")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: appController.dayError !== ""
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                color: Theme.highlightColor
                font.pixelSize: Theme.fontSizeSmall
                text: appController.dayError
            }

            CompassDial {
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(parent.width - 2 * Theme.horizontalPageMargin,
                                Math.max(Theme.itemSizeLarge * 4, parent.height * 0.45))
                height: width
                hasSun: appController.hasSun
                azimuth: appController.sunAzimuth
                elevation: appController.sunElevation
                belowHorizon: appController.sunBelowHorizon
                windows: appController.windows
            }

            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                text: appController.timeText
                font.pixelSize: Theme.fontSizeHuge
                color: Theme.primaryColor
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: appController.hasSun
                    && (appController.resolutionKind !== "exact"
                        || appController.usesExplicitInstant)
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.highlightColor
                text: appController.resolutionKind === "gap_shifted"
                    ? qsTr("Selected time does not exist in this time zone; using %1 (%2)")
                        .arg(appController.resolvedLocalTime)
                        .arg(appController.resolvedOffsetText)
                    : appController.resolutionKind === "ambiguous_earliest"
                        ? qsTr("Selected time occurs twice; using first occurrence %1 (%2)")
                            .arg(appController.resolvedLocalTime)
                            .arg(appController.resolvedOffsetText)
                        : qsTr("Current instant: %1 (%2)")
                            .arg(appController.resolvedLocalTime)
                            .arg(appController.resolvedOffsetText)
            }

            Slider {
                id: timeSlider
                width: parent.width
                minimumValue: 0
                maximumValue: 1439
                stepSize: 1
                value: appController.selectedMinute
                valueText: appController.timeText
                onValueChanged: {
                    var rounded = Math.round(value)
                    if (rounded !== appController.selectedMinute)
                        appController.setMinute(rounded)
                }
            }

            SectionHeader {
                text: qsTr("Schedule")
            }

            DetailItem {
                label: qsTr("Sunrise")
                value: appController.sunriseAvailable
                    ? appController.sunriseTime + " · " + formatAzimuth(appController.sunriseAzimuth)
                    : reasonText(appController.sunriseReason)
            }

            DetailItem {
                label: qsTr("Sunset")
                value: appController.sunsetAvailable
                    ? appController.sunsetTime + " · " + formatAzimuth(appController.sunsetAzimuth)
                    : reasonText(appController.sunsetReason)
            }

            DetailItem {
                visible: appController.solarNoonAvailable || appController.solarNoonReason !== ""
                label: qsTr("Solar noon")
                value: appController.solarNoonAvailable
                    ? appController.solarNoonTime
                    : reasonText(appController.solarNoonReason)
            }

            Repeater {
                model: appController.windows
                delegate: DetailItem {
                    label: windowTitle(modelData.id)
                    value: modelData.available
                        ? modelData.startTime + " – " + modelData.endTime + " ("
                            + formatAzimuth(modelData.startAzimuth) + " → "
                            + formatAzimuth(modelData.endAzimuth) + ")"
                        : reasonText(modelData.reason)
                }
            }

            Item {
                width: parent.width
                height: Theme.paddingLarge
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryColor
                text: qsTr("Azimuths relative to True North • Offline calculations")
            }
        }
    }

    DatePickerDialog {
        id: dateDialog
        acceptDestinationAction: PageStackAction.Pop
        onAccepted: appController.setDateFromPicker(year, month, day)
    }
}
