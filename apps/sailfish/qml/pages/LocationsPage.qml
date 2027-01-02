import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    SolarText {
        id: labels
    }

    property string searchText: ""
    property int renameIndex: -1

    function selectCity(index) {
        if (appController.selectSearchResult(index))
            pageStack.pop()
    }

    function selectSaved(index) {
        if (appController.selectSavedLocation(index))
            pageStack.pop()
    }

    function openSaveDialog() {
        saveField.text = ""
        saveDialog.open()
    }

    function openRenameDialog(index, currentName) {
        renameIndex = index
        renameField.text = currentName
        renameDialog.open()
    }

    Component.onCompleted: appController.clearSearch()

    onStatusChanged: {
        if (status !== PageStatus.Active && status !== PageStatus.Activating)
            appController.cancelGpsLookup()
    }

    Connections {
        target: Qt.application
        onStateChanged: {
            if (Qt.application.state !== Qt.ApplicationActive)
                appController.cancelGpsLookup()
        }
    }

    SilicaFlickable {
        id: flickable
        anchors.fill: parent
        contentHeight: contentColumn.height + Theme.paddingLarge

        PullDownMenu {
            MenuItem {
                text: qsTr("Use current location (GPS)")
                onClicked: appController.requestCurrentLocation()
            }
            MenuItem {
                text: qsTr("Save current location")
                onClicked: page.openSaveDialog()
            }
            MenuItem {
                text: qsTr("Reset saved locations")
                onClicked: resetDialog.open()
            }
        }

        Column {
            id: contentColumn
            width: parent.width
            spacing: Theme.paddingMedium

            PageHeader {
                title: qsTr("Select location")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryColor
                text: qsTr("Current: %1 • %2")
                    .arg(labels.locationName(appController.locationName))
                    .arg(appController.locationTz)
            }

            Flow {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                spacing: Theme.paddingSmall

                Button {
                    text: qsTr("Use current location (GPS)")
                    enabled: !appController.gpsLoading
                    onClicked: appController.requestCurrentLocation()
                }

                Button {
                    visible: appController.gpsLoading
                    text: qsTr("Cancel")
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
                visible: appController.gpsErrorKind !== ""
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.highlightColor
                text: labels.gpsErrorText(appController.gpsErrorKind, appController.gpsErrorDetail)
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
                text: labels.savedErrorText(appController.savedErrorKind, appController.savedErrorDetail)
            }

            Button {
                visible: appController.savedCorrupt
                x: Theme.horizontalPageMargin
                text: qsTr("Reset saved locations")
                onClicked: resetDialog.open()
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: !appController.savedCorrupt && appController.savedLocations.length === 0
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryColor
                text: qsTr("No saved locations yet. Save the current location from the menu.")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: appController.savedErrorKind !== "" && !appController.savedCorrupt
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
                    onClicked: page.selectSaved(index)

                    Column {
                        anchors.verticalCenter: parent.verticalCenter
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2 * Theme.horizontalPageMargin - actionRow.width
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

                    Row {
                        id: actionRow
                        anchors.right: parent.right
                        anchors.rightMargin: Theme.paddingSmall
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: Theme.paddingSmall

                        IconButton {
                            icon.source: appConstants.icon.edit
                            Accessible.role: Accessible.Button
                            Accessible.name: qsTr("Rename")
                            Accessible.onPressAction: page.openRenameDialog(index, modelData.name)
                            onClicked: page.openRenameDialog(index, modelData.name)
                        }

                        IconButton {
                            icon.source: appConstants.icon.delete
                            Accessible.role: Accessible.Button
                            Accessible.name: qsTr("Delete")
                            Accessible.onPressAction: appController.deleteSavedLocation(index)
                            onClicked: appController.deleteSavedLocation(index)
                        }
                    }
                }
            }

            Button {
                x: Theme.horizontalPageMargin
                text: qsTr("Save current location")
                onClicked: page.openSaveDialog()
            }
        }
    }

    Dialog {
        id: saveDialog

        Column {
            width: parent.width
            spacing: Theme.paddingMedium

            DialogHeader {
                title: qsTr("Save current location")
                acceptText: qsTr("Save")
            }

            TextField {
                id: saveField
                width: parent.width
                label: qsTr("Location name")
                placeholderText: qsTr("e.g. My photopoint")
                inputMethodHints: Qt.ImhNoPredictiveText
            }
        }

        onAccepted: {
            saveField.focus = false
            appController.saveCurrentLocation(saveField.text)
        }
    }

    Dialog {
        id: renameDialog

        Column {
            width: parent.width
            spacing: Theme.paddingMedium

            DialogHeader {
                title: qsTr("Rename location")
                acceptText: qsTr("Rename")
            }

            TextField {
                id: renameField
                width: parent.width
                label: qsTr("Location name")
                inputMethodHints: Qt.ImhNoPredictiveText
            }
        }

        onAccepted: {
            renameField.focus = false
            appController.renameSavedLocation(page.renameIndex, renameField.text)
        }
    }

    Dialog {
        id: resetDialog

        Column {
            width: parent.width
            spacing: Theme.paddingMedium

            DialogHeader {
                title: qsTr("Reset saved locations")
                acceptText: qsTr("Reset")
            }

            Label {
                width: parent.width
                wrapMode: Text.Wrap
                color: Theme.primaryColor
                text: qsTr("This permanently removes all saved locations and replaces corrupt saved data with an empty list.")
            }
        }

        onAccepted: appController.resetSavedLocations()
    }
}
