import QtQuick 2.0
import Sailfish.Silica 1.0

Item {
    id: dial

    SolarText {
        id: labels
    }

    property bool hasSun: true
    property double azimuth: 0
    property double elevation: 0
    property bool belowHorizon: false
    property bool sunriseAvailable: false
    property double sunriseAzimuth: 0
    property string sunriseReason: ""
    property bool sunsetAvailable: false
    property double sunsetAzimuth: 0
    property string sunsetReason: ""
    property bool solarNoonAvailable: false
    property double solarNoonAzimuth: 0
    property var windows: []
    property bool hasDeclination: false
    property double declinationDeg: 0
    property bool showNeedle: false
    property double needleRotation: 0

    property color themePrimary: Theme.primaryColor
    property color themeSecondary: Theme.secondaryColor
    property color themeHighlight: Theme.highlightColor
    property var themeColorScheme: Theme.colorScheme

    implicitWidth: 320
    implicitHeight: 320

    function degToRad(deg) {
        return (deg - 90) * Math.PI / 180
    }

    function normalizeDegrees(deg) {
        var r = deg % 360
        return r < 0 ? r + 360 : r
    }

    function outerRadius(w, h) {
        return Math.min(w, h) * 0.48
    }


    function repaintAll() {
        backgroundCanvas.requestPaint()
        needleCanvas.requestPaint()
        sunCanvas.requestPaint()
        labelsCanvas.requestPaint()
    }

    onThemePrimaryChanged: repaintAll()
    onThemeSecondaryChanged: repaintAll()
    onThemeHighlightChanged: repaintAll()
    onThemeColorSchemeChanged: repaintAll()

    // Layer 1: static rings, ticks, light-window wedges, and the fixed MN tick.
    Canvas {
        id: backgroundCanvas
        anchors.fill: parent
        onPaint: {
            var ctx = getContext("2d")
            if (width <= 0 || height <= 0)
                return
            ctx.clearRect(0, 0, width, height)
            var cx = width / 2
            var cy = height / 2
            var outer = dial.outerRadius(width, height)
            var ringOuter = outer * 0.83
            var wedgeOuter = outer * 0.81
            var wedgeInner = outer * 0.70
            var ringInner = outer * 0.68

            if (dial.hasSun) {
                var dayGradient = ctx.createRadialGradient(
                    cx, cy, ringInner * 0.1, cx, cy, ringInner)
                dayGradient.addColorStop(0, appConstants.colors.dialDaySkyInner)
                dayGradient.addColorStop(1, appConstants.colors.dialDaySkyOuter)
                var nightGradient = ctx.createRadialGradient(
                    cx, cy, ringInner * 0.1, cx, cy, ringInner)
                nightGradient.addColorStop(0, appConstants.colors.dialNightSkyInner)
                nightGradient.addColorStop(1, appConstants.colors.dialNightSkyOuter)

                var polarDay = !dial.sunriseAvailable && !dial.sunsetAvailable
                    && dial.sunriseReason === appConstants.reason.alwaysAbove
                    && dial.sunsetReason === appConstants.reason.alwaysAbove
                var polarNight = !dial.sunriseAvailable && !dial.sunsetAvailable
                    && dial.sunriseReason === appConstants.reason.alwaysBelow
                    && dial.sunsetReason === appConstants.reason.alwaysBelow
                var bothEvents = dial.sunriseAvailable && dial.sunsetAvailable
                var partialArc = !bothEvents && !polarDay && !polarNight
                    && dial.solarNoonAvailable
                    && (dial.sunriseAvailable || dial.sunsetAvailable)
                var hasDayArc = bothEvents || partialArc
                var fillDayWhole = polarDay
                var arcStartAzimuth = 0
                var arcSweep = 0
                if (bothEvents) {
                    var clockwiseSweep = dial.normalizeDegrees(
                        dial.sunsetAzimuth - dial.sunriseAzimuth)
                    arcSweep = clockwiseSweep
                    if (dial.solarNoonAvailable) {
                        var noonOffset = dial.normalizeDegrees(
                            dial.solarNoonAzimuth - dial.sunriseAzimuth)
                        if (noonOffset > clockwiseSweep + 0.001)
                            arcSweep = clockwiseSweep - 360
                    }
                    arcStartAzimuth = dial.sunriseAzimuth
                } else if (partialArc) {
                    var clockwisePath = dial.solarNoonAzimuth >= 90
                        && dial.solarNoonAzimuth <= 270
                    if (dial.sunriseAvailable) {
                        arcStartAzimuth = dial.sunriseAzimuth
                        arcSweep = clockwisePath
                            ? dial.normalizeDegrees(dial.solarNoonAzimuth - dial.sunriseAzimuth)
                            : -dial.normalizeDegrees(dial.sunriseAzimuth - dial.solarNoonAzimuth)
                    } else {
                        arcStartAzimuth = dial.solarNoonAzimuth
                        arcSweep = clockwisePath
                            ? dial.normalizeDegrees(dial.sunsetAzimuth - dial.solarNoonAzimuth)
                            : -dial.normalizeDegrees(dial.solarNoonAzimuth - dial.sunsetAzimuth)
                    }
                }
                var startAngle = hasDayArc ? dial.degToRad(arcStartAzimuth) : 0

                if (!fillDayWhole) {
                    ctx.fillStyle = nightGradient
                    ctx.beginPath()
                    ctx.arc(cx, cy, ringInner, 0, Math.PI * 2, false)
                    ctx.fill()

                    ctx.fillStyle = appConstants.colors.dialStar
                    for (var s = 0; s < 44; ++s) {
                        var h1 = Math.abs(Math.sin((s + 1) * 12.9898) * 43758.5453) % 1
                        var h2 = Math.abs(Math.sin((s + 1) * 78.233) * 43758.5453) % 1
                        var h3 = Math.abs(Math.sin((s + 1) * 37.719) * 43758.5453) % 1
                        var starAngle = h2 * Math.PI * 2
                        if (hasDayArc) {
                            var starBearing = dial.normalizeDegrees(
                                starAngle * 180 / Math.PI + 90)
                            var starOffset = dial.normalizeDegrees(
                                starBearing - arcStartAzimuth)
                            var inDayArc = arcSweep > 0
                                ? starOffset <= arcSweep
                                : starOffset >= 360 + arcSweep
                            if (inDayArc)
                                continue
                        }
                        var sr = ringInner * (0.55 + 0.42 * Math.sqrt(h1))
                        var starRadius = Math.max(0.9, outer * (0.004 + h3 * 0.007))
                        ctx.globalAlpha = 0.35 + h3 * 0.55
                        ctx.beginPath()
                        ctx.arc(cx + Math.cos(starAngle) * sr,
                                cy + Math.sin(starAngle) * sr,
                                starRadius, 0, Math.PI * 2, false)
                        ctx.fill()
                    }
                    ctx.globalAlpha = 1.0
                }

                if (fillDayWhole) {
                    ctx.fillStyle = dayGradient
                    ctx.beginPath()
                    ctx.arc(cx, cy, ringInner, 0, Math.PI * 2, false)
                    ctx.fill()
                } else if (hasDayArc) {
                    ctx.fillStyle = dayGradient
                    var sweepRad = arcSweep * Math.PI / 180
                    ctx.beginPath()
                    ctx.moveTo(cx, cy)
                    ctx.arc(cx, cy, ringInner, startAngle, startAngle + sweepRad,
                            sweepRad < 0)
                    ctx.closePath()
                    ctx.fill()
                }
            }

            ctx.globalAlpha = 0.55
            ctx.strokeStyle = dial.themeSecondary
            ctx.lineWidth = Math.max(1, outer * 0.01)
            ctx.beginPath()
            ctx.arc(cx, cy, ringOuter, 0, Math.PI * 2, false)
            ctx.stroke()

            ctx.globalAlpha = 0.45
            ctx.lineWidth = Math.max(1, outer * 0.008)
            ctx.beginPath()
            ctx.arc(cx, cy, ringInner, 0, Math.PI * 2, false)
            ctx.stroke()
            ctx.globalAlpha = 1.0

            for (var deg = 0; deg < 360; deg += 15) {
                var a = dial.degToRad(deg)
                var major = (deg % 90) === 0
                var tickLen = major ? outer * 0.06 : outer * 0.035
                ctx.globalAlpha = major ? 0.9 : 0.45
                ctx.strokeStyle = (deg === 0) ? dial.themePrimary : dial.themeSecondary
                ctx.lineWidth = major ? Math.max(2, outer * 0.018) : Math.max(1, outer * 0.008)
                ctx.beginPath()
                ctx.moveTo(cx + Math.cos(a) * (ringOuter - tickLen),
                           cy + Math.sin(a) * (ringOuter - tickLen))
                ctx.lineTo(cx + Math.cos(a) * ringOuter, cy + Math.sin(a) * ringOuter)
                ctx.stroke()
            }
            ctx.globalAlpha = 1.0

            for (var w = 0; w < dial.windows.length; ++w) {
                var win = dial.windows[w]
                if (!win || !win.available)
                    continue
                var startDeg = Number(win.startAzimuth)
                var endDeg = Number(win.endAzimuth)
                if (!isFinite(startDeg) || !isFinite(endDeg))
                    continue
                var delta = endDeg - startDeg
                while (delta > 180)
                    delta -= 360
                while (delta <= -180)
                    delta += 360
                var s = dial.degToRad(startDeg)
                var eEnd = dial.degToRad(startDeg + delta)
                var anticlockwise = delta < 0
                ctx.beginPath()
                ctx.arc(cx, cy, wedgeOuter, s, eEnd, anticlockwise)
                ctx.arc(cx, cy, wedgeInner, eEnd, s, !anticlockwise)
                ctx.closePath()
                ctx.globalAlpha = 0.78
                ctx.fillStyle = labels.windowColor(win.id)
                ctx.fill()
                ctx.globalAlpha = 1.0
            }

            if (dial.hasDeclination) {
                var mn = dial.degToRad(dial.declinationDeg)
                var tickR = ringOuter
                var tickLen = outer * 0.055
                ctx.strokeStyle = appConstants.colors.compassNeedle
                ctx.lineWidth = Math.max(2, outer * 0.018)
                ctx.beginPath()
                ctx.moveTo(cx + Math.cos(mn) * (tickR - tickLen),
                           cy + Math.sin(mn) * (tickR - tickLen))
                ctx.lineTo(cx + Math.cos(mn) * tickR, cy + Math.sin(mn) * tickR)
                ctx.stroke()
            }
        }
    }

    // Layer 2: rotating magnetic needle (transform only; no per-sample repaint).
    Canvas {
        id: needleCanvas
        anchors.fill: parent
        visible: dial.showNeedle
        rotation: dial.needleRotation
        transformOrigin: Item.Center
        onVisibleChanged: if (visible) requestPaint()
        onPaint: {
            var ctx = getContext("2d")
            if (width <= 0 || height <= 0)
                return
            ctx.clearRect(0, 0, width, height)
            var cx = width / 2
            var cy = height / 2
            var outer = dial.outerRadius(width, height)
            var innerR = outer * 0.43
            var tipR = outer * 0.90
            var headLen = outer * 0.10
            var headHalf = outer * 0.045

            ctx.lineCap = "round"
            ctx.strokeStyle = appConstants.colors.dialHalo
            ctx.lineWidth = Math.max(4, outer * 0.045)
            ctx.beginPath()
            ctx.moveTo(cx, cy - innerR)
            ctx.lineTo(cx, cy - (tipR - headLen))
            ctx.stroke()

            ctx.strokeStyle = appConstants.colors.compassNeedle
            ctx.lineWidth = Math.max(2, outer * 0.022)
            ctx.beginPath()
            ctx.moveTo(cx, cy - innerR)
            ctx.lineTo(cx, cy - (tipR - headLen))
            ctx.stroke()

            ctx.fillStyle = appConstants.colors.compassNeedle
            ctx.strokeStyle = appConstants.colors.dialHalo
            ctx.lineWidth = Math.max(2, outer * 0.014)
            ctx.beginPath()
            ctx.moveTo(cx, cy - tipR)
            ctx.lineTo(cx - headHalf, cy - (tipR - headLen))
            ctx.lineTo(cx + headHalf, cy - (tipR - headLen))
            ctx.closePath()
            ctx.fill()
            ctx.stroke()
            ctx.lineCap = "butt"
        }
    }

    // Layer 3: sun indicator overlay above the magnetic needle.
    Canvas {
        id: sunCanvas
        anchors.fill: parent
        onPaint: {
            var ctx = getContext("2d")
            if (width <= 0 || height <= 0)
                return
            ctx.clearRect(0, 0, width, height)
            if (!dial.hasSun)
                return
            var cx = width / 2
            var cy = height / 2
            var outer = dial.outerRadius(width, height)
            var ringOuter = outer * 0.83
            var ringInner = outer * 0.68
            var sa = dial.degToRad(dial.azimuth)
            var cosA = Math.cos(sa)
            var sinA = Math.sin(sa)
            var safeStartR = outer * 0.43
            var dotR = outer * 0.54
            var dotSize = outer * 0.040
            var shaftEndR = dotR - dotSize

            ctx.lineCap = "round"
            if (dial.belowHorizon) {
                ctx.strokeStyle = dial.themeSecondary
                ctx.lineWidth = Math.max(2, outer * 0.022)
                var dash = outer * 0.04
                var gap = outer * 0.028
                var pos = safeStartR
                while (pos < shaftEndR) {
                    var segEnd = Math.min(pos + dash, shaftEndR)
                    ctx.beginPath()
                    ctx.moveTo(cx + cosA * pos, cy + sinA * pos)
                    ctx.lineTo(cx + cosA * segEnd, cy + sinA * segEnd)
                    ctx.stroke()
                    pos = segEnd + gap
                }
            } else {
                ctx.strokeStyle = dial.themeHighlight
                ctx.lineWidth = Math.max(2, outer * 0.022)
                ctx.beginPath()
                ctx.moveTo(cx + cosA * safeStartR, cy + sinA * safeStartR)
                ctx.lineTo(cx + cosA * shaftEndR, cy + sinA * shaftEndR)
                ctx.stroke()
            }

            ctx.strokeStyle = dial.themeHighlight
            ctx.lineWidth = Math.max(2, outer * 0.015)
            ctx.beginPath()
            ctx.moveTo(cx + cosA * ringInner, cy + sinA * ringInner)
            ctx.lineTo(cx + cosA * ringOuter, cy + sinA * ringOuter)
            ctx.stroke()
            ctx.lineCap = "butt"

            var sx = cx + cosA * dotR
            var sy = cy + sinA * dotR
            var sunYellow = appConstants.colors.sun
            var darkOutline = "rgba(20, 20, 20, 0.85)"
            var rayInner = dotSize * 1.35
            var rayOuter = dotSize * 1.85
            var rayCount = 8

            // Rays: dark outline pass then yellow pass; below horizon rays have gaps.
            for (var pass = 0; pass < 2; ++pass) {
                ctx.strokeStyle = pass === 0 ? darkOutline : sunYellow
                ctx.lineWidth = pass === 0 ? Math.max(3, outer * 0.020)
                                           : Math.max(1.5, outer * 0.010)
                for (var r = 0; r < rayCount; ++r) {
                    var ra = (r * 360 / rayCount) * Math.PI / 180
                    var rx = Math.cos(ra)
                    var ry = Math.sin(ra)
                    if (dial.belowHorizon) {
                        ctx.beginPath()
                        ctx.moveTo(sx + rx * rayInner, sy + ry * rayInner)
                        ctx.lineTo(sx + rx * (rayInner + (rayOuter - rayInner) * 0.35), sy + ry * (rayInner + (rayOuter - rayInner) * 0.35))
                        ctx.stroke()
                        ctx.beginPath()
                        ctx.moveTo(sx + rx * (rayInner + (rayOuter - rayInner) * 0.65), sy + ry * (rayInner + (rayOuter - rayInner) * 0.65))
                        ctx.lineTo(sx + rx * rayOuter, sy + ry * rayOuter)
                        ctx.stroke()
                    } else {
                        ctx.beginPath()
                        ctx.moveTo(sx + rx * rayInner, sy + ry * rayInner)
                        ctx.lineTo(sx + rx * rayOuter, sy + ry * rayOuter)
                        ctx.stroke()
                    }
                }
            }

            ctx.beginPath()
            ctx.arc(sx, sy, dotSize, 0, Math.PI * 2, false)
            if (dial.belowHorizon) {
                ctx.fillStyle = "rgba(20, 20, 20, 0.25)"
                ctx.fill()
                ctx.strokeStyle = darkOutline
                ctx.lineWidth = Math.max(3, outer * 0.020)
                ctx.stroke()
                ctx.strokeStyle = sunYellow
                ctx.lineWidth = Math.max(2, outer * 0.012)
                ctx.stroke()
            } else {
                ctx.fillStyle = sunYellow
                ctx.fill()
                ctx.strokeStyle = darkOutline
                ctx.lineWidth = Math.max(2, outer * 0.016)
                ctx.stroke()
            }
        }
    }

    // Layer 4: static labels and the fixed MN tag, above moving art.
    Canvas {
        id: labelsCanvas
        anchors.fill: parent
        onPaint: {
            var ctx = getContext("2d")
            if (width <= 0 || height <= 0)
                return
            ctx.clearRect(0, 0, width, height)
            var cx = width / 2
            var cy = height / 2
            var outer = dial.outerRadius(width, height)
            var labelR = outer * 0.93
            var labelSize = Math.max(11, Math.round(outer * 0.10))
            var numberSize = Math.max(9, Math.round(outer * 0.074))

            ctx.textAlign = "center"
            ctx.textBaseline = "middle"
            var cardinals = [["N", 0], ["E", 90], ["S", 180], ["W", 270]]
            for (var i = 0; i < cardinals.length; ++i) {
                var ca = dial.degToRad(cardinals[i][1])
                var isNorth = cardinals[i][1] === 0
                ctx.fillStyle = isNorth ? dial.themePrimary : dial.themeSecondary
                ctx.font = (isNorth ? "bold " : "") + labelSize + "px sans-serif"
                ctx.fillText(cardinals[i][0], cx + Math.cos(ca) * labelR, cy + Math.sin(ca) * labelR)
            }

            var bearings = [30, 60, 120, 150, 210, 240, 300, 330]
            ctx.fillStyle = dial.themeSecondary
            ctx.font = numberSize + "px sans-serif"
            for (var b = 0; b < bearings.length; ++b) {
                var ba = dial.degToRad(bearings[b])
                ctx.fillText(String(bearings[b]), cx + Math.cos(ba) * labelR, cy + Math.sin(ba) * labelR)
            }

            if (dial.hasDeclination) {
                var mn = dial.degToRad(dial.declinationDeg)
                var mnR = outer * 0.66
                var mnX = cx + Math.cos(mn) * mnR
                var mnY = cy + Math.sin(mn) * mnR
                ctx.fillStyle = "rgba(20, 20, 20, 0.82)"
                ctx.beginPath()
                ctx.arc(mnX, mnY, outer * 0.040, 0, Math.PI * 2, false)
                ctx.fill()
                ctx.fillStyle = appConstants.colors.compassNeedle
                ctx.font = "bold " + Math.round(outer * 0.060) + "px sans-serif"
                ctx.fillText("MN", mnX, mnY)
            }
        }
    }

    Connections {
        target: dial
        onAzimuthChanged: sunCanvas.requestPaint()
        onElevationChanged: sunCanvas.requestPaint()
        onBelowHorizonChanged: sunCanvas.requestPaint()
        onWindowsChanged: backgroundCanvas.requestPaint()
        onSunriseAvailableChanged: backgroundCanvas.requestPaint()
        onSunriseAzimuthChanged: backgroundCanvas.requestPaint()
        onSunriseReasonChanged: backgroundCanvas.requestPaint()
        onSunsetAvailableChanged: backgroundCanvas.requestPaint()
        onSunsetAzimuthChanged: backgroundCanvas.requestPaint()
        onSunsetReasonChanged: backgroundCanvas.requestPaint()
        onSolarNoonAvailableChanged: backgroundCanvas.requestPaint()
        onSolarNoonAzimuthChanged: backgroundCanvas.requestPaint()
        onHasSunChanged: {
            sunCanvas.requestPaint()
            backgroundCanvas.requestPaint()
        }
        onHasDeclinationChanged: {
            backgroundCanvas.requestPaint()
            labelsCanvas.requestPaint()
        }
        onDeclinationDegChanged: {
            backgroundCanvas.requestPaint()
            labelsCanvas.requestPaint()
        }
        onWidthChanged: repaintAll()
        onHeightChanged: repaintAll()
        onVisibleChanged: if (visible) repaintAll()
    }

    Column {
        anchors.centerIn: parent
        width: Math.min(dial.width, dial.height) * 0.34
        spacing: Theme.paddingSmall / 2
        visible: dial.hasSun

        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            text: appController.formatDegrees(dial.azimuth)
            font.pixelSize: Theme.fontSizeExtraLarge
            font.bold: true
            color: dial.themePrimary
        }

        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            text: appController.formatSignedDegrees(dial.elevation)
            font.pixelSize: Theme.fontSizeMedium
            color: dial.belowHorizon ? dial.themeSecondary : dial.themeHighlight
        }

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            font.pixelSize: Theme.fontSizeExtraSmall
            color: dial.themeSecondary
            text: dial.belowHorizon ? qsTr("below horizon") : qsTr("above horizon")
        }
    }

    Label {
        anchors.centerIn: parent
        visible: !dial.hasSun
        text: qsTr("Loading…")
        color: dial.themeSecondary
    }
}
