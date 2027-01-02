import QtQuick 2.0
import Sailfish.Silica 1.0

Page {
    id: page

    SilicaFlickable {
        id: flickable
        anchors.fill: parent
        contentHeight: content.height + Theme.paddingLarge

        Column {
            id: content
            width: parent.width
            spacing: Theme.paddingMedium

            PageHeader {
                title: qsTr("About")
                description: qsTr("Offline sun position and photographic light planner")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.primaryColor
                text: qsTr("Solar Compass shows the sun's azimuth and elevation, sunrise and sunset times and bearings, and morning/evening blue and golden hour windows for a chosen place and local time. All calculations run offline and azimuths are relative to True North.")
            }

            SectionHeader {
                text: qsTr("Magnetic compass")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryColor
                text: qsTr("The moving magnetic needle uses the device compass locally and remains phone-relative magnetic north. Only the fixed MN tick and declination readout use the active location's model: offline WMM2025 for the current real instant, valid 2025-01-01 through 2029-12-31 (UTC), with blackout and weak-field caution limits. Solar azimuths remain relative to True North. Physical True North alignment requires the active location to be your current location; remote or saved planning locations give estimate-only declination. Compass and tilt sensor readings are processed on-device only, are not stored or logged, and any opt-in sensor lifecycle trace omits headings, coordinates, and declination.")
            }

            SectionHeader {
                text: qsTr("Offline limits")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryColor
                text: qsTr("City search covers an embedded gazetteer of about 570 major cities. Matching uses case folding only, without accent folding, so names such as Zürich or São Paulo require accents as written. GPS and saved locations cover any place.")
            }

            SectionHeader {
                text: qsTr("Version")
            }

            DetailItem {
                label: qsTr("Package")
                value: "harbour-solarcompass"
            }

            DetailItem {
                label: qsTr("Version")
                value: "0.1-1"
            }

            SectionHeader {
                text: qsTr("Privacy")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryColor
                text: qsTr("Solar Compass calculates offline, with no network access or telemetry, and does not log or transmit coordinates. Optional startup tracing (SOLARCOMPASS_TRACE_STARTUP=1) records startup and compass sensor lifecycle events without coordinates, headings, or declination. Compass and tilt readings stay on-device and are not stored or logged. When no valid stored active location exists, startup may request a GPS fix automatically. GPS uses the device-configured time zone, which you may need to correct in Sailfish Settings. Active and saved locations are stored only locally in settings.ini.")
            }

            SectionHeader {
                text: qsTr("Links")
            }

            BackgroundItem {
                width: parent.width
                onClicked: Qt.openUrlExternally("https://github.com/wasserspiegelinfo/solar-compass")

                Label {
                    anchors {
                        left: parent.left
                        leftMargin: Theme.horizontalPageMargin
                        right: parent.right
                        rightMargin: Theme.horizontalPageMargin
                        verticalCenter: parent.verticalCenter
                    }
                    wrapMode: Text.Wrap
                    text: qsTr("Source code and releases (GitHub)")
                    color: Theme.highlightColor
                    font.pixelSize: Theme.fontSizeSmall
                }
            }

            BackgroundItem {
                width: parent.width
                onClicked: Qt.openUrlExternally("https://github.com/wasserspiegelinfo/solar-compass/issues")

                Label {
                    anchors {
                        left: parent.left
                        leftMargin: Theme.horizontalPageMargin
                        right: parent.right
                        rightMargin: Theme.horizontalPageMargin
                        verticalCenter: parent.verticalCenter
                    }
                    wrapMode: Text.Wrap
                    text: qsTr("Roadmap and feedback (GitHub Issues)")
                    color: Theme.highlightColor
                    font.pixelSize: Theme.fontSizeSmall
                }
            }

            SectionHeader {
                text: qsTr("Changelog")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryColor
                text: "0.1-1\n"
                    + qsTr("  - Initial Sailfish Solar Compass MVP with offline solar position, sunrise/sunset bearings, and golden/blue hour windows")
            }

            SectionHeader {
                text: qsTr("License and attribution")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryColor
                text: qsTr("Solar Compass is released under the MIT License. Copyright (c) 2026 Timo Sulg.")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryColor
                text: qsTr("Solar position formulas and the embedded city database are a minimal vendored subset of solunatus 0.2.0 (https://github.com/FunKite/solunatus), MIT License, Copyright (c) 2025 Michael A. McLarney. The subset is patched for this project. Magnetic declination uses the public-domain NOAA NCEI World Magnetic Model 2025 (WMM2025.COF, valid 2025–2029 UTC) developed by NGA and DGC; source and validity notes are included in the packaged notices.")
            }
        }
    }
}
