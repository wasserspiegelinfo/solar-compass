import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    SolarText {
        id: labels
    }

    property string searchText: ""
    property string errorKind: appController.startupErrorKind !== ""
        ? appController.startupErrorKind
        : appController.gpsErrorKind
    property string errorDetail: appController.startupErrorKind !== ""
        ? appController.startupErrorDetail
        : appController.gpsErrorDetail

    function selectCity(index) {
        appController.selectSearchResult(index)
    }

    function selectSaved(index) {
        appController.selectSavedLocation(index)
    }

    function goMain() {
        pageStack.replace(Qt.resolvedUrl("CompassPage.qml"))
    }

    Connections {
        target: appController
        onStartupLocationRequiredChanged: {
            if (!appController.startupLocationRequired)
                page.goMain()
        }
    }

    onStatusChanged: {
        appController.setStartupPageVisible(status === PageStatus.Active || status === PageStatus.Activating)
    }

    Component.onCompleted: {
        appController.clearSearch()
        appController.setStartupPageVisible(status === PageStatus.Active || status === PageStatus.Activating)
    }

    Component.onDestruction: appController.setStartupPageVisible(false)

    SilicaFlickable {
        id: flickable
        anchors.fill: parent
        contentHeight: contentColumn.height + Theme.paddingLarge

        Column {
            id: contentColumn
            width: parent.width
            spacing: Theme.paddingMedium

            PageHeader {
                title: qsTr("Choose location")
                description: qsTr("Select or locate a place")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryColor
                text: qsTr("We try your current location first. You can also search offline, pick a saved location, or continue with Berlin as a last resort.")
            }

            Flow {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                spacing: Theme.paddingSmall

                Button {
                    text: appController.gpsLoading
                        ? qsTr("Locating…")
                        : (appController.gpsErrorKind !== "" ? qsTr("Retry") : qsTr("Use current location (GPS)"))
                    enabled: !appController.gpsLoading
                    Accessible.name: text
                    onClicked: appController.requestCurrentLocation()
                }

                Button {
                    visible: appController.gpsLoading
                    text: qsTr("Cancel")
                    Accessible.name: qsTr("Cancel location lookup")
                    onClicked: appController.cancelGpsLookup()
                }
            }

            Row {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                spacing: Theme.paddingSmall
                visible: appController.gpsLoading

                BusyIndicator {
                    size: BusyIndicatorSize.ExtraSmall
                    running: appController.gpsLoading
                    anchors.verticalCenter: parent.verticalCenter
                }

                Label {
                    anchors.verticalCenter: parent.verticalCenter
                    font.pixelSize: Theme.fontSizeSmall
                    color: Theme.highlightColor
                    text: qsTr("Locating…")
                }
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: page.errorKind !== ""
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.highlightColor
                text: labels.startupErrorText(page.errorKind, page.errorDetail)
            }

            SearchField {
                id: searchField
                width: parent.width
                placeholderText: qsTr("Search city offline, e.g. Berlin")
                onTextChanged: {
                    page.searchText = text
                    appController.searchCities(text)
                }
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: appController.searchLoading
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.highlightColor
                text: qsTr("Searching cities…")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: !appController.searchLoading && appController.searchErrorKind === ""
                    && appController.searchResults.length > 0
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryColor
                text: labels.resultCountText(appController.searchResults.length)
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: appController.searchErrorKind !== ""
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.highlightColor
                text: labels.searchErrorText(appController.searchErrorKind, appController.searchErrorDetail)
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: page.searchText.trim().length > 0 && !appController.searchLoading
                    && appController.searchErrorKind === "" && appController.searchResults.length === 0
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryColor
                text: qsTr("No matching cities. Search uses accents as written (e.g. Zürich).")
            }

            Repeater {
                model: appController.searchResults
                delegate: BackgroundItem {
                    width: contentColumn.width
                    height: Theme.itemSizeLarge
                    Accessible.role: Accessible.Button
                    Accessible.name: modelData.name + ", " + modelData.context + ", " + modelData.tz
                    Accessible.onPressAction: page.selectCity(index)
                    onClicked: page.selectCity(index)

                    Column {
                        anchors.verticalCenter: parent.verticalCenter
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2 * Theme.horizontalPageMargin
                        spacing: Theme.paddingSmall / 2

                        Label {
                            text: modelData.name + ", " + modelData.context
                            font.pixelSize: Theme.fontSizeMedium
                            color: Theme.primaryColor
                            elide: Text.ElideRight
                            width: parent.width
                        }

                        Label {
                            text: modelData.tz
                            font.pixelSize: Theme.fontSizeExtraSmall
                            color: Theme.secondaryColor
                            elide: Text.ElideRight
                            width: parent.width
                        }
                    }
                }
            }

            SectionHeader {
                text: qsTr("Saved locations")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: appController.savedCorrupt
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.highlightColor
                text: qsTr("Saved locations data is corrupt. You can still choose a city, retry GPS, or continue with Berlin.")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: !appController.savedCorrupt && appController.savedLocations.length === 0
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryColor
                text: qsTr("No saved locations yet.")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: appController.savedErrorKind !== "" && !appController.savedCorrupt
                    && page.errorKind === ""
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.highlightColor
                text: labels.savedErrorText(appController.savedErrorKind, appController.savedErrorDetail)
            }

            Repeater {
                model: appController.savedLocations
                delegate: BackgroundItem {
                    width: contentColumn.width
                    height: Theme.itemSizeLarge
                    Accessible.role: Accessible.Button
                    Accessible.name: modelData.name + ", " + modelData.tz
                    Accessible.onPressAction: page.selectSaved(index)
                    onClicked: page.selectSaved(index)

                    Column {
                        anchors.verticalCenter: parent.verticalCenter
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2 * Theme.horizontalPageMargin
                        spacing: Theme.paddingSmall / 2

                        Label {
                            text: modelData.name
                            font.pixelSize: Theme.fontSizeMedium
                            color: Theme.primaryColor
                            elide: Text.ElideRight
                            width: parent.width
                        }

                        Label {
                            text: appController.formatCoordinates(modelData.lat, modelData.lon)
                                + " • " + modelData.tz
                            font.pixelSize: Theme.fontSizeExtraSmall
                            color: Theme.secondaryColor
                            elide: Text.ElideRight
                            width: parent.width
                        }
                    }
                }
            }

            SectionHeader {
                text: qsTr("Last resort")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryColor
                text: qsTr("If you cannot determine a location, continue with Berlin. Berlin will be saved as your active location.")
            }

            Button {
                x: Theme.horizontalPageMargin
                text: qsTr("Continue with Berlin")
                Accessible.name: qsTr("Continue with Berlin as last resort")
                onClicked: appController.continueWithBerlin()
            }
        }
    }
}
