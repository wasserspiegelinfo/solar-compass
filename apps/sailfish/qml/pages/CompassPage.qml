import QtQuick 2.0
import Sailfish.Silica 1.0
import QtSensors 5.2
import "../components"

Page {
    id: page

    SolarText {
        id: labels
    }

    Compass {
        id: compassSensor
        active: appController.compassSensorActive
        dataRate: 10
        onReadingChanged: {
            if (!reading)
                return
            appController.onCompassReading(reading.azimuth, reading.calibrationLevel)
        }
        onErrorChanged: {
            if (active && error !== 0)
                appController.onCompassSensorError()
        }
    }

    Accelerometer {
        id: accelerometerSensor
        active: appController.compassSensorActive
        dataRate: 10
        accelerationMode: Accelerometer.Gravity
        onReadingChanged: {
            if (!reading)
                return
            appController.onAccelerometerReading(reading.x, reading.y, reading.z)
        }
        onErrorChanged: {
            if (active && error !== 0)
                appController.onAccelerometerSensorError()
        }
    }

    onStatusChanged: appController.setCompassPageActive(status === PageStatus.Active)
    Component.onCompleted: appController.setCompassPageActive(status === PageStatus.Active)
    Component.onDestruction: appController.setCompassPageActive(false)

    function indicatorGlyph(state) {
        if (state === appConstants.indicator.good)
            return "✓"
        if (state === appConstants.indicator.bad)
            return "✕"
        if (state === appConstants.indicator.notApplicable)
            return "–"
        return "…"
    }

    function indicatorColor(state) {
        if (state === appConstants.indicator.good)
            return appConstants.colors.indicatorGood
        if (state === appConstants.indicator.bad)
            return appConstants.colors.indicatorBad
        return Theme.secondaryColor
    }

    function sensorAccessible(state, reason) {
        if (state === appConstants.indicator.good)
            return qsTr("Compass sensor ready")
        if (state === appConstants.indicator.bad) {
            if (reason === appConstants.sensorReason.stale)
                return qsTr("Compass readings stopped")
            if (reason === appConstants.sensorReason.invalid)
                return qsTr("Invalid compass reading")
            return qsTr("No compass sensor")
        }
        return qsTr("Compass sensor warming up")
    }

    function calibrationAccessible(state) {
        if (state === appConstants.indicator.good)
            return qsTr("Compass calibration good")
        if (state === appConstants.indicator.bad)
            return qsTr("Calibrate compass")
        if (state === appConstants.indicator.notApplicable)
            return qsTr("Compass calibration not applicable")
        return qsTr("Compass calibration warming up")
    }

    function declinationText() {
        if (!appController.hasDeclination)
            return qsTr("Declination unavailable")
        var rounded = Math.round(Number(appController.magneticDeclinationDeg) * 10) / 10
        if (Math.abs(rounded) < 0.05)
            return "MN " + appController.formatDegrees(0)
        var dir = rounded > 0 ? qsTr("E") : qsTr("W")
        return "MN " + (rounded > 0 ? "+" : "−")
            + appController.formatDegrees(Math.abs(rounded)) + " " + dir
    }

    function needleAccessibleText() {
        if (!appController.compassNeedleVisible)
            return ""
        var deg = Math.round(Number(appController.compassNeedleRotationDeg)) % 360
        return qsTr("Magnetic north is %1 degrees clockwise from the top of the dial. Turn the phone until the moving needle overlaps the MN tick.").arg(deg)
    }

    function declinationAccessibleText() {
        var status = declinationText() + ". " + qsTr("Uses the active location. Physical True North alignment requires the active location to be your current location.")
        var needle = needleAccessibleText()
        if (needle !== "")
            status += " " + needle
        return status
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
                onClicked: appController.resetToNow()
            }
            MenuItem {
                text: qsTr("About")
                onClicked: pageStack.push(Qt.resolvedUrl("AboutPage.qml"))
            }
        }

        Column {
            id: contentColumn
            width: parent.width
            spacing: Theme.paddingSmall

            Column {
                width: parent.width
                spacing: 0

                PageHeader {
                    title: qsTr("Solar Compass")
                    description: labels.locationName(appController.locationName) + " • " + appController.dateText
                }

                Label {
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2 * Theme.horizontalPageMargin
                    horizontalAlignment: Text.AlignRight
                    elide: Text.ElideRight
                    font.pixelSize: Theme.fontSizeExtraSmall
                    color: Theme.secondaryColor
                    text: appController.formatCoordinates(appController.locationLat, appController.locationLon)
                        + " • " + qsTr("Time zone: %1").arg(appController.locationTz)
                }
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
                visible: appController.dayErrorKind !== ""
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                color: Theme.highlightColor
                font.pixelSize: Theme.fontSizeSmall
                text: labels.dayErrorText(appController.dayErrorKind, appController.dayErrorDetail)
            }

            Item {
                width: parent.width
                height: Theme.paddingSmall / 2
            }

            CompassDial {
                id: compassDial
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(parent.width - 2 * Theme.horizontalPageMargin,
                                Math.max(Theme.itemSizeLarge * 3.5, parent.height * 0.36))
                height: width
                hasSun: appController.hasSun
                azimuth: appController.sunAzimuth
                elevation: appController.sunElevation
                belowHorizon: appController.sunBelowHorizon
                sunriseAvailable: appController.sunriseAvailable
                sunriseAzimuth: appController.sunriseAzimuth
                sunsetAvailable: appController.sunsetAvailable
                sunsetAzimuth: appController.sunsetAzimuth
                solarNoonAvailable: appController.solarNoonAvailable
                solarNoonAzimuth: appController.solarNoonAzimuth
                windows: appController.windows
                hasDeclination: appController.hasDeclination
                declinationDeg: appController.magneticDeclinationDeg
                showNeedle: appController.compassNeedleVisible
                needleRotation: appController.compassNeedleRotationDeg
            }

            Item {
                width: parent.width
                height: Theme.fontSizeSmall * 1.6

                Label {
                    anchors.centerIn: parent
                    width: parent.width - 2 * Theme.horizontalPageMargin
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                    visible: appController.compassWarning !== ""
                    font.pixelSize: Theme.fontSizeSmall
                    color: Theme.highlightColor
                    text: labels.warningText(appController.compassWarning)
                }
            }

            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: Theme.paddingMedium

                Row {
                    spacing: Theme.paddingSmall / 2

                    Label {
                        text: indicatorGlyph(appController.compassSensorState)
                        color: indicatorColor(appController.compassSensorState)
                        font.pixelSize: Theme.fontSizeSmall
                    }

                    Label {
                        text: qsTr("Sensor")
                        font.pixelSize: Theme.fontSizeExtraSmall
                        color: Theme.secondaryColor
                        Accessible.name: sensorAccessible(appController.compassSensorState, appController.compassSensorReason)
                    }
                }

                Row {
                    spacing: Theme.paddingSmall / 2

                    Label {
                        text: indicatorGlyph(appController.compassCalibrationState)
                        color: indicatorColor(appController.compassCalibrationState)
                        font.pixelSize: Theme.fontSizeSmall
                    }

                    Label {
                        text: qsTr("Calibration")
                        font.pixelSize: Theme.fontSizeExtraSmall
                        color: Theme.secondaryColor
                        Accessible.name: calibrationAccessible(appController.compassCalibrationState)
                    }
                }

                Label {
                    font.pixelSize: Theme.fontSizeExtraSmall
                    color: appController.declinationCaution ? Theme.highlightColor : Theme.secondaryColor
                    text: declinationText()
                    Accessible.name: declinationAccessibleText()
                }
            }

            Column {
                width: parent.width
                spacing: 0

                Row {
                    id: timeRow
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: Theme.paddingSmall

                    Label {
                        id: timeLabel
                        text: appController.timeText
                        font.pixelSize: Theme.fontSizeHuge
                        color: Theme.primaryColor
                    }

                    Item {
                        visible: appController.liveMode
                        width: liveRow.width
                        height: timeLabel.height

                        Row {
                            id: liveRow
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: Theme.paddingSmall / 2

                            Rectangle {
                                width: Theme.paddingSmall / 2
                                height: width
                                radius: width / 2
                                anchors.verticalCenter: parent.verticalCenter
                                color: Theme.highlightColor
                            }

                            Label {
                                id: liveText
                                text: qsTr("Live")
                                font.pixelSize: Theme.fontSizeSmall
                                color: Theme.highlightColor
                                Accessible.name: qsTr("Live mode active")
                            }
                        }
                    }
                }

                Button {
                    id: resetButton
                    anchors.horizontalCenter: parent.horizontalCenter
                    visible: !appController.liveMode
                    text: qsTr("Reset to Now")
                    Accessible.name: qsTr("Reset to Now")
                    onClicked: appController.resetToNow()
                }

                Label {
                    id: relativeStatusLabel
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2 * Theme.horizontalPageMargin
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    font.pixelSize: Theme.fontSizeSmall
                    color: Theme.highlightColor
                    text: labels.relativeStatusText(appController.relativeStatus)
                    Accessible.name: text
                }

                Slider {
                    id: timeSlider
                    width: parent.width
                    minimumValue: 0
                    maximumValue: 1439
                    stepSize: 1
                    value: appController.selectedMinute
                    valueText: ""
                    Accessible.name: qsTr("Time of day")
                    onDownChanged: {
                        if (down)
                            appController.beginManualScrub()
                    }
                    onValueChanged: {
                        var rounded = Math.round(value)
                        if (rounded !== appController.selectedMinute)
                            appController.setMinute(rounded)
                    }
                }

                Item {
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2 * Theme.horizontalPageMargin
                    height: startTimeLabel.height

                    Label {
                        id: startTimeLabel
                        anchors.left: parent.left
                        text: appController.formatMinuteOfDay(0)
                        font.pixelSize: Theme.fontSizeExtraSmall
                        color: Theme.secondaryColor
                    }

                    Label {
                        anchors.right: parent.right
                        text: appController.formatMinuteOfDay(1439)
                        font.pixelSize: Theme.fontSizeExtraSmall
                        color: Theme.secondaryColor
                    }
                }
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: appController.hasSun
                    && (appController.resolutionKind !== appConstants.resolution.exact
                        || appController.occurrenceKind !== appConstants.occurrence.unique)
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.highlightColor
                text: appController.resolutionKind === appConstants.resolution.gapShifted
                    ? qsTr("Selected time does not exist in this time zone; using %1 (%2)")
                        .arg(appController.resolvedLocalTime)
                        .arg(appController.resolvedOffsetText)
                    : appController.resolutionKind === appConstants.resolution.ambiguousEarliest
                        ? qsTr("Selected time occurs twice; using first occurrence %1 (%2)")
                            .arg(appController.resolvedLocalTime)
                            .arg(appController.resolvedOffsetText)
                        : appController.occurrenceKind === appConstants.occurrence.ambiguousSecond
                            ? qsTr("Current time occurs twice; using second occurrence %1 (%2)")
                                .arg(appController.resolvedLocalTime)
                                .arg(appController.resolvedOffsetText)
                            : qsTr("Current time occurs twice; using first occurrence %1 (%2)")
                                .arg(appController.resolvedLocalTime)
                                .arg(appController.resolvedOffsetText)
            }

            SectionHeader {
                text: qsTr("Schedule")
            }

            Column {
                width: parent.width
                spacing: Theme.paddingSmall

                // Primary solar event rows: icon + label left, time + azimuth right on one line.
                Item {
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2 * Theme.horizontalPageMargin
                    height: Math.max(sunriseIcon.height,
                                     Math.max(sunriseLabel.height, sunriseValue.height))

                    ScheduleIcon {
                        id: sunriseIcon
                        anchors.left: parent.left
                        anchors.verticalCenter: parent.verticalCenter
                        kind: appConstants.boundaryKind.sunrise
                        color: Theme.secondaryColor
                        width: Theme.iconSizeSmall
                        height: Theme.iconSizeSmall
                    }

                    Label {
                        id: sunriseLabel
                        anchors.left: sunriseIcon.right
                        anchors.leftMargin: Theme.paddingSmall
                        anchors.verticalCenter: parent.verticalCenter
                        font.pixelSize: Theme.fontSizeSmall
                        color: Theme.secondaryColor
                        text: qsTr("Sunrise")
                    }

                    Label {
                        id: sunriseValue
                        anchors.right: parent.right
                        anchors.left: sunriseLabel.right
                        anchors.leftMargin: Theme.paddingMedium
                        anchors.verticalCenter: parent.verticalCenter
                        horizontalAlignment: Text.AlignRight
                        wrapMode: Text.Wrap
                        font.pixelSize: appController.sunriseAvailable ? Theme.fontSizeMedium : Theme.fontSizeSmall
                        color: appController.sunriseAvailable ? Theme.primaryColor : Theme.secondaryColor
                        text: appController.sunriseAvailable
                            ? appController.sunriseTime + " · " + appController.formatDegrees(appController.sunriseAzimuth)
                            : labels.availabilityReason(appController.sunriseReason)
                    }
                }

                Item {
                    visible: appController.solarNoonAvailable || appController.solarNoonReason !== ""
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2 * Theme.horizontalPageMargin
                    height: Math.max(noonIcon.height,
                                     Math.max(noonLabel.height, noonValue.height))

                    ScheduleIcon {
                        id: noonIcon
                        anchors.left: parent.left
                        anchors.verticalCenter: parent.verticalCenter
                        kind: appConstants.boundaryKind.solarNoon
                        color: Theme.secondaryColor
                        width: Theme.iconSizeSmall
                        height: Theme.iconSizeSmall
                    }

                    Label {
                        id: noonLabel
                        anchors.left: noonIcon.right
                        anchors.leftMargin: Theme.paddingSmall
                        anchors.verticalCenter: parent.verticalCenter
                        font.pixelSize: Theme.fontSizeSmall
                        color: Theme.secondaryColor
                        text: qsTr("Solar noon")
                    }

                    Label {
                        id: noonValue
                        anchors.right: parent.right
                        anchors.left: noonLabel.right
                        anchors.leftMargin: Theme.paddingMedium
                        anchors.verticalCenter: parent.verticalCenter
                        horizontalAlignment: Text.AlignRight
                        wrapMode: Text.Wrap
                        font.pixelSize: appController.solarNoonAvailable ? Theme.fontSizeMedium : Theme.fontSizeSmall
                        color: appController.solarNoonAvailable ? Theme.primaryColor : Theme.secondaryColor
                        text: appController.solarNoonAvailable
                            ? appController.solarNoonTime + " · " + appController.formatDegrees(appController.solarNoonAzimuth)
                            : labels.availabilityReason(appController.solarNoonReason)
                    }
                }

                Item {
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2 * Theme.horizontalPageMargin
                    height: Math.max(sunsetIcon.height,
                                     Math.max(sunsetLabel.height, sunsetValue.height))

                    ScheduleIcon {
                        id: sunsetIcon
                        anchors.left: parent.left
                        anchors.verticalCenter: parent.verticalCenter
                        kind: appConstants.boundaryKind.sunset
                        color: Theme.secondaryColor
                        width: Theme.iconSizeSmall
                        height: Theme.iconSizeSmall
                    }

                    Label {
                        id: sunsetLabel
                        anchors.left: sunsetIcon.right
                        anchors.leftMargin: Theme.paddingSmall
                        anchors.verticalCenter: parent.verticalCenter
                        font.pixelSize: Theme.fontSizeSmall
                        color: Theme.secondaryColor
                        text: qsTr("Sunset")
                    }

                    Label {
                        id: sunsetValue
                        anchors.right: parent.right
                        anchors.left: sunsetLabel.right
                        anchors.leftMargin: Theme.paddingMedium
                        anchors.verticalCenter: parent.verticalCenter
                        horizontalAlignment: Text.AlignRight
                        wrapMode: Text.Wrap
                        font.pixelSize: appController.sunsetAvailable ? Theme.fontSizeMedium : Theme.fontSizeSmall
                        color: appController.sunsetAvailable ? Theme.primaryColor : Theme.secondaryColor
                        text: appController.sunsetAvailable
                            ? appController.sunsetTime + " · " + appController.formatDegrees(appController.sunsetAzimuth)
                            : labels.availabilityReason(appController.sunsetReason)
                    }
                }

                Rectangle {
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2 * Theme.horizontalPageMargin
                    height: 1
                    color: Theme.secondaryColor
                    opacity: 0.2
                }

                // Photographic light windows: swatch + label/time on line 1, azimuth range on line 2.
                Repeater {
                    model: appController.windows
                    delegate: Column {
                        x: Theme.horizontalPageMargin
                        width: contentColumn.width - 2 * Theme.horizontalPageMargin
                        spacing: 0

                        Item {
                            width: parent.width
                            height: Math.max(winTitle.height, winTime.height)

                            Rectangle {
                                id: winSwatch
                                width: Math.max(4, Theme.paddingSmall / 2)
                                height: winTitle.height * 0.72
                                radius: width / 2
                                color: labels.windowColor(modelData.id)
                                anchors.left: parent.left
                                anchors.leftMargin: (Theme.iconSizeSmall - width) / 2
                                anchors.verticalCenter: parent.verticalCenter
                            }

                            Label {
                                id: winTitle
                                anchors.left: parent.left
                                anchors.leftMargin: Theme.iconSizeSmall + Theme.paddingSmall
                                anchors.right: winTime.left
                                anchors.rightMargin: Theme.paddingSmall
                                anchors.verticalCenter: parent.verticalCenter
                                elide: Text.ElideRight
                                font.pixelSize: Theme.fontSizeSmall
                                color: Theme.primaryColor
                                text: labels.windowTitle(modelData.id)
                            }

                            Label {
                                id: winTime
                                anchors.right: parent.right
                                anchors.verticalCenter: parent.verticalCenter
                                horizontalAlignment: Text.AlignRight
                                font.pixelSize: modelData.available ? Theme.fontSizeSmall : Theme.fontSizeExtraSmall
                                color: modelData.available ? Theme.primaryColor : Theme.secondaryColor
                                text: modelData.available
                                    ? modelData.startTime + " – " + modelData.endTime
                                    : ""
                            }
                        }

                        Label {
                            x: Theme.iconSizeSmall + Theme.paddingSmall
                            width: parent.width - x
                            horizontalAlignment: modelData.available ? Text.AlignRight : Text.AlignLeft
                            wrapMode: Text.Wrap
                            font.pixelSize: Theme.fontSizeExtraSmall
                            color: Theme.secondaryColor
                            text: modelData.available
                                ? appController.formatDegrees(modelData.startAzimuth) + " → "
                                    + appController.formatDegrees(modelData.endAzimuth)
                                : labels.availabilityReason(modelData.reason)
                        }
                    }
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
