import QtQuick 2.0
import Sailfish.Silica 1.0
import QtSensors 5.2
import "../components"

Page {
    id: page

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
        if (state === "good")
            return "✓"
        if (state === "bad")
            return "✕"
        if (state === "not_applicable")
            return "–"
        return "…"
    }

    function indicatorColor(state) {
        if (state === "good")
            return "#4caf50"
        if (state === "bad")
            return "#ff5a5a"
        return Theme.secondaryColor
    }

    function sensorAccessible(state, reason) {
        if (state === "good")
            return qsTr("Compass sensor ready")
        if (state === "bad") {
            if (reason === "stale")
                return qsTr("Compass readings stopped")
            if (reason === "invalid")
                return qsTr("Invalid compass reading")
            return qsTr("No compass sensor")
        }
        return qsTr("Compass sensor warming up")
    }

    function calibrationAccessible(state) {
        if (state === "good")
            return qsTr("Compass calibration good")
        if (state === "bad")
            return qsTr("Calibrate compass")
        if (state === "not_applicable")
            return qsTr("Compass calibration not applicable")
        return qsTr("Compass calibration warming up")
    }

    function declinationText() {
        if (!appController.hasDeclination)
            return qsTr("Declination unavailable")
        var rounded = Math.round(Number(appController.magneticDeclinationDeg) * 10) / 10
        if (Math.abs(rounded) < 0.05)
            return "MN 0.0°"
        var dir = rounded > 0 ? qsTr("E") : qsTr("W")
        return "MN " + (rounded > 0 ? "+" : "−") + Math.abs(rounded).toFixed(1) + "° " + dir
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

    function warningText(warning) {
        if (warning === "hold_flat")
            return qsTr("Hold phone flat")
        if (warning === "tilt_unavailable")
            return qsTr("Tilt sensor unavailable")
        if (warning === "declination_unavailable")
            return qsTr("Declination unavailable")
        if (warning === "weak_field_caution")
            return qsTr("Weak magnetic field — compass unreliable")
        return ""
    }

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
                    description: appController.locationName + " • " + appController.dateText
                }

                Label {
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2 * Theme.horizontalPageMargin
                    horizontalAlignment: Text.AlignRight
                    elide: Text.ElideRight
                    font.pixelSize: Theme.fontSizeExtraSmall
                    color: Theme.secondaryColor
                    text: Number(appController.locationLat).toFixed(4) + ", "
                        + Number(appController.locationLon).toFixed(4) + " • "
                        + qsTr("Time zone: %1").arg(appController.locationTz)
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
                visible: appController.dayError !== ""
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                color: Theme.highlightColor
                font.pixelSize: Theme.fontSizeSmall
                text: appController.dayError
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
                    text: warningText(appController.compassWarning)
                }
            }

            Column {
                width: parent.width
                spacing: Theme.paddingSmall / 2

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
                }

                Label {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: parent.width - 2 * Theme.horizontalPageMargin
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    font.pixelSize: Theme.fontSizeExtraSmall
                    color: appController.declinationCaution ? Theme.highlightColor : Theme.secondaryColor
                    text: declinationText()
                    Accessible.name: declinationAccessibleText()
                }
            }

            Column {
                width: parent.width
                spacing: 0

                Label {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: appController.timeText
                    font.pixelSize: Theme.fontSizeHuge
                    color: Theme.primaryColor
                }

                Item {
                    id: liveControl
                    width: parent.width
                    height: appController.liveMode ? liveRow.height : resetButton.height

                    Row {
                        id: liveRow
                        anchors.horizontalCenter: parent.horizontalCenter
                        visible: appController.liveMode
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

                    Button {
                        id: resetButton
                        anchors.horizontalCenter: parent.horizontalCenter
                        visible: !appController.liveMode
                        text: qsTr("Reset to Now")
                        Accessible.name: qsTr("Reset to Now")
                        onClicked: appController.resetToNow()
                    }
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
                        text: "00:00"
                        font.pixelSize: Theme.fontSizeExtraSmall
                        color: Theme.secondaryColor
                    }

                    Label {
                        anchors.right: parent.right
                        text: "23:59"
                        font.pixelSize: Theme.fontSizeExtraSmall
                        color: Theme.secondaryColor
                    }
                }
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: appController.hasSun
                    && (appController.resolutionKind !== "exact"
                        || appController.occurrenceKind !== "unique")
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
                        : appController.occurrenceKind === "ambiguous_second"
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

                // Primary solar event rows: label left, time + azimuth right on one line.
                Item {
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2 * Theme.horizontalPageMargin
                    height: Math.max(sunriseLabel.height, sunriseValue.height)

                    Label {
                        id: sunriseLabel
                        anchors.left: parent.left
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
                            ? appController.sunriseTime + " · " + formatAzimuth(appController.sunriseAzimuth)
                            : reasonText(appController.sunriseReason)
                    }
                }

                Item {
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2 * Theme.horizontalPageMargin
                    height: Math.max(sunsetLabel.height, sunsetValue.height)

                    Label {
                        id: sunsetLabel
                        anchors.left: parent.left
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
                            ? appController.sunsetTime + " · " + formatAzimuth(appController.sunsetAzimuth)
                            : reasonText(appController.sunsetReason)
                    }
                }

                Item {
                    visible: appController.solarNoonAvailable || appController.solarNoonReason !== ""
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2 * Theme.horizontalPageMargin
                    height: Math.max(noonLabel.height, noonValue.height)

                    Label {
                        id: noonLabel
                        anchors.left: parent.left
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
                            ? appController.solarNoonTime
                            : reasonText(appController.solarNoonReason)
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
                                color: compassDial.windowColor(modelData.id)
                                anchors.left: parent.left
                                anchors.verticalCenter: parent.verticalCenter
                            }

                            Label {
                                id: winTitle
                                anchors.left: winSwatch.right
                                anchors.leftMargin: Theme.paddingSmall
                                anchors.right: winTime.left
                                anchors.rightMargin: Theme.paddingSmall
                                anchors.verticalCenter: parent.verticalCenter
                                elide: Text.ElideRight
                                font.pixelSize: Theme.fontSizeSmall
                                color: Theme.primaryColor
                                text: windowTitle(modelData.id)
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
                            x: winSwatch.width + Theme.paddingSmall
                            width: parent.width - x
                            horizontalAlignment: modelData.available ? Text.AlignRight : Text.AlignLeft
                            wrapMode: Text.Wrap
                            font.pixelSize: Theme.fontSizeExtraSmall
                            color: Theme.secondaryColor
                            text: modelData.available
                                ? formatAzimuth(modelData.startAzimuth) + " → " + formatAzimuth(modelData.endAzimuth)
                                : reasonText(modelData.reason)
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
