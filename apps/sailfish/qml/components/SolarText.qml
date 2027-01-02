import QtQml 2.0

QtObject {
    function locationName(name) {
        if (name === appConstants.currentLocationName)
            return qsTr("Current location")
        return name
    }

    function windowTitle(id) {
        if (id === appConstants.window.morningBlue)
            return qsTr("Morning blue hour")
        if (id === appConstants.window.morningGolden)
            return qsTr("Morning golden hour")
        if (id === appConstants.window.eveningGolden)
            return qsTr("Evening golden hour")
        if (id === appConstants.window.eveningBlue)
            return qsTr("Evening blue hour")
        return ""
    }

    function windowColor(id) {
        if (id === appConstants.window.morningBlue)
            return appConstants.colors.windowMorningBlue
        if (id === appConstants.window.morningGolden)
            return appConstants.colors.windowMorningGolden
        if (id === appConstants.window.eveningGolden)
            return appConstants.colors.windowEveningGolden
        return appConstants.colors.windowEveningBlue
    }

    function availabilityReason(reason) {
        if (reason === appConstants.reason.alwaysAbove)
            return qsTr("Sun always above threshold")
        if (reason === appConstants.reason.alwaysBelow)
            return qsTr("Sun always below threshold")
        if (reason === appConstants.reason.notCrossed)
            return qsTr("Threshold not crossed")
        if (reason === appConstants.reason.tangent)
            return qsTr("Only touches threshold")
        if (reason === appConstants.reason.crossesMidnight)
            return qsTr("Crosses midnight")
        if (reason === appConstants.reason.noDailyExtremum)
            return qsTr("No daily solar noon")
        return qsTr("Unavailable")
    }

    function warningText(warning) {
        if (warning === appConstants.warning.holdFlat)
            return qsTr("Hold phone flat")
        if (warning === appConstants.warning.tiltUnavailable)
            return qsTr("Tilt sensor unavailable")
        if (warning === appConstants.warning.declinationUnavailable)
            return qsTr("Declination unavailable")
        if (warning === appConstants.warning.weakFieldCaution)
            return qsTr("Weak magnetic field — compass unreliable")
        return ""
    }
    function resultCountText(count) {
        return qsTr("Results: %n", "", count)
    }

    function invalidLocationText(detail) {
        if (detail === appConstants.errorDetail.emptyName)
            return qsTr("Enter a location name.")
        if (detail === appConstants.errorDetail.duplicateName)
            return qsTr("A saved location with this name already exists.")
        if (detail === appConstants.errorDetail.invalidCoordinates)
            return qsTr("The location coordinates are invalid.")
        if (detail === appConstants.errorDetail.invalidDate)
            return qsTr("The selected date is invalid.")
        return qsTr("This location could not be used. Try again or choose another location.")
    }

    function dayErrorText(kind, detail) {
        if (kind === appConstants.errorKind.skippedDate
                || detail === appConstants.errorDetail.skippedDate)
            return qsTr("This date does not exist in the selected time zone.")
        if (kind === appConstants.errorKind.invalidTimezone)
            return qsTr("The time zone is unavailable.")
        if (kind === appConstants.errorKind.invalidInput
                && detail === appConstants.errorDetail.invalidDate)
            return qsTr("The selected date is outside the supported range.")
        if (kind === appConstants.errorKind.unavailable)
            return qsTr("Solar data is unavailable for this time and place.")
        return qsTr("Could not calculate the solar schedule.")
    }

    function searchErrorText(kind, detail) {
        if (kind === appConstants.errorKind.invalidInput)
            return invalidLocationText(detail)
        if (kind === appConstants.errorKind.invalidTimezone)
            return qsTr("The time zone is unavailable.")
        if (kind === appConstants.gpsError.persistFailed)
            return qsTr("Could not save the location. Check available storage and try again.")
        return qsTr("City search is unavailable. Try again.")
    }

    function savedErrorText(kind, detail) {
        if (kind === appConstants.errorKind.invalidSavedData)
            return qsTr("Saved locations data is corrupt. Reset saved locations before making changes.")
        if (kind === appConstants.errorKind.invalidInput)
            return invalidLocationText(detail)
        if (kind === appConstants.errorKind.invalidTimezone)
            return qsTr("The time zone is unavailable.")
        if (kind === appConstants.gpsError.persistFailed)
            return qsTr("Could not save the location. Check available storage and try again.")
        if (kind === appConstants.gpsError.activeRequired)
            return qsTr("Choose a location first.")
        if (kind === appConstants.errorKind.notFound)
            return qsTr("The saved location could not be found.")
        return qsTr("Saved locations could not be updated.")
    }

    function gpsErrorText(kind, detail) {
        if (kind === appConstants.gpsError.permissionDenied)
            return qsTr("Location permission denied")
        if (kind === appConstants.gpsError.timeout)
            return qsTr("Location lookup timed out")
        if (kind === appConstants.gpsError.unavailable)
            return qsTr("Location unavailable")
        if (kind === appConstants.gpsError.invalidTimezone)
            return qsTr("Device time zone unavailable")
        if (kind === appConstants.gpsError.cancelled)
            return qsTr("Location lookup cancelled")
        if (kind === appConstants.gpsError.persistFailed)
            return qsTr("Could not save the location. Check available storage and try again.")
        if (kind === appConstants.gpsError.activeRequired)
            return qsTr("Choose a location first.")
        if (kind === appConstants.errorKind.invalidInput)
            return invalidLocationText(detail)
        return qsTr("Location unavailable")
    }

    function startupErrorText(kind, detail) {
        if (kind === appConstants.gpsError.permissionDenied)
            return qsTr("Location permission is denied. Enable Positioning for Solar Compass in Sailfish Settings, then tap Retry.")
        if (kind === appConstants.gpsError.timeout)
            return qsTr("Location lookup timed out. Tap Retry or choose a city below.")
        if (kind === appConstants.gpsError.cancelled)
            return qsTr("Location lookup cancelled. Tap Retry or choose a city below.")
        if (kind === appConstants.gpsError.unavailable)
            return qsTr("Location is unavailable. Check Positioning in Sailfish Settings, then tap Retry.")
        if (kind === appConstants.gpsError.invalidTimezone)
            return qsTr("The device time zone is unavailable. Set a time zone in Sailfish Settings, then tap Retry.")
        if (kind === appConstants.gpsError.persistFailed)
            return qsTr("Could not save the location. Check available storage and try again.")
        if (kind === appConstants.gpsError.activeRequired)
            return qsTr("Choose a location first.")
        if (kind === appConstants.errorKind.invalidInput)
            return invalidLocationText(detail)
        return qsTr("Could not use this location. Try again or choose another location.")
    }
}
