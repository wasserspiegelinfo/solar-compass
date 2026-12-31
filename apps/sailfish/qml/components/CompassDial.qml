import QtQuick 2.0
import Sailfish.Silica 1.0

Item {
    id: dial

    property bool hasSun: true
    property double azimuth: 0
    property double elevation: 0
    property bool belowHorizon: false
    property var windows: []
    property color morningBlueColor: "#3fa9d6"
    property color morningGoldenColor: "#f2b544"
    property color eveningGoldenColor: "#ef7d3c"
    property color eveningBlueColor: "#4b5fb8"

    implicitWidth: 320
    implicitHeight: 320

    function degToRad(deg) {
        return (deg - 90) * Math.PI / 180
    }

    function windowColor(id) {
        if (id === "morning_blue")
            return morningBlueColor
        if (id === "morning_golden")
            return morningGoldenColor
        if (id === "evening_golden")
            return eveningGoldenColor
        return eveningBlueColor
    }

    Canvas {
        id: canvas
        anchors.fill: parent
        onPaint: {
            var ctx = getContext("2d")
            if (width <= 0 || height <= 0)
                return
            ctx.clearRect(0, 0, width, height)
            var cx = width / 2
            var cy = height / 2
            // Outer-to-inner radial bands avoid any collision between cardinal labels,
            // light-window wedges, the sun marker/shaft, and the center readout.
            var outer = Math.min(width, height) * 0.48
            var ringOuter = outer * 0.83
            var wedgeOuter = outer * 0.81
            var wedgeInner = outer * 0.70
            var ringInner = outer * 0.68
            var labelR = outer * 0.93

            // Outer dial ring and degree ticks pointing inward.
            ctx.globalAlpha = 0.55
            ctx.strokeStyle = Theme.secondaryColor
            ctx.lineWidth = Math.max(1, outer * 0.01)
            ctx.beginPath()
            ctx.arc(cx, cy, ringOuter, 0, Math.PI * 2, false)
            ctx.stroke()

            // Inner dial ring framing the photographic light-window track.
            ctx.globalAlpha = 0.45
            ctx.lineWidth = Math.max(1, outer * 0.008)
            ctx.beginPath()
            ctx.arc(cx, cy, ringInner, 0, Math.PI * 2, false)
            ctx.stroke()
            ctx.globalAlpha = 1.0

            for (var deg = 0; deg < 360; deg += 15) {
                var a = degToRad(deg)
                var major = (deg % 90) === 0
                var tickLen = major ? outer * 0.06 : outer * 0.035
                ctx.globalAlpha = major ? 0.9 : 0.45
                ctx.strokeStyle = (deg === 0) ? Theme.primaryColor : Theme.secondaryColor
                ctx.lineWidth = major ? Math.max(2, outer * 0.018) : Math.max(1, outer * 0.008)
                ctx.beginPath()
                ctx.moveTo(cx + Math.cos(a) * (ringOuter - tickLen), cy + Math.sin(a) * (ringOuter - tickLen))
                ctx.lineTo(cx + Math.cos(a) * ringOuter, cy + Math.sin(a) * ringOuter)
                ctx.stroke()
            }
            ctx.globalAlpha = 1.0

            // Cardinal labels outside the dial ring so rings and sun marker never cross them.
            var labelSize = Math.max(11, Math.round(outer * 0.10))
            ctx.textAlign = "center"
            ctx.textBaseline = "middle"
            var labels = [["N", 0], ["E", 90], ["S", 180], ["W", 270]]
            for (var i = 0; i < labels.length; ++i) {
                var la = degToRad(labels[i][1])
                var isNorth = labels[i][1] === 0
                ctx.fillStyle = isNorth ? Theme.primaryColor : Theme.secondaryColor
                ctx.font = (isNorth ? "bold " : "") + labelSize + "px sans-serif"
                ctx.fillText(labels[i][0], cx + Math.cos(la) * labelR,
                             cy + Math.sin(la) * labelR)
            }

            // Photographic light window wedges (dedicated track between ringInner and ringOuter).
            for (var w = 0; w < windows.length; ++w) {
                var win = windows[w]
                if (!win || !win.available)
                    continue
                var startDeg = Number(win.startAzimuth)
                var endDeg = Number(win.endAzimuth)
                if (!isFinite(startDeg) || !isFinite(endDeg))
                    continue
                // Choose the short signed sweep so southern-hemisphere arcs do not wrap
                // almost the full dial; handles crossings of true north in both directions.
                var delta = endDeg - startDeg
                while (delta > 180)
                    delta -= 360
                while (delta <= -180)
                    delta += 360
                var s = degToRad(startDeg)
                var eEnd = degToRad(startDeg + delta)
                var anticlockwise = delta < 0
                ctx.beginPath()
                ctx.arc(cx, cy, wedgeOuter, s, eEnd, anticlockwise)
                ctx.arc(cx, cy, wedgeInner, eEnd, s, !anticlockwise)
                ctx.closePath()
                ctx.globalAlpha = 0.78
                ctx.fillStyle = windowColor(win.id)
                ctx.fill()
                ctx.globalAlpha = 1.0
            }

            // Sun azimuth indicator: starts outside the center readout zone and ends cleanly
            // at the inner sun dot, with a thin alignment tick across the wedge track.
            if (hasSun) {
                var sa = degToRad(azimuth)
                var cosA = Math.cos(sa)
                var sinA = Math.sin(sa)
                var safeStartR = outer * 0.43
                var dotR = outer * 0.60
                var dotSize = outer * 0.052
                var shaftEndR = dotR - dotSize
                var sx = cx + cosA * dotR
                var sy = cy + sinA * dotR
                var indicatorColor = belowHorizon ? Theme.secondaryColor : Theme.highlightColor

                ctx.strokeStyle = indicatorColor
                ctx.lineWidth = Math.max(2, outer * 0.022)
                ctx.lineCap = "round"
                if (belowHorizon) {
                    // Manual dashes: Qt 5.6 Canvas has no setLineDash().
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
                    ctx.beginPath()
                    ctx.moveTo(cx + cosA * safeStartR, cy + sinA * safeStartR)
                    ctx.lineTo(cx + cosA * shaftEndR, cy + sinA * shaftEndR)
                    ctx.stroke()
                }

                // Track alignment tick linking the dot to its exact position on the wedge band.
                ctx.lineWidth = Math.max(2, outer * 0.015)
                ctx.beginPath()
                ctx.moveTo(cx + cosA * ringInner, cy + sinA * ringInner)
                ctx.lineTo(cx + cosA * ringOuter, cy + sinA * ringOuter)
                ctx.stroke()

                ctx.beginPath()
                ctx.arc(sx, sy, dotSize, 0, Math.PI * 2, false)
                if (belowHorizon) {
                    ctx.strokeStyle = Theme.secondaryColor
                    ctx.lineWidth = Math.max(2, outer * 0.018)
                    ctx.stroke()
                } else {
                    ctx.fillStyle = Theme.highlightColor
                    ctx.fill()
                }
                ctx.lineCap = "butt"
            }
        }

        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
        onVisibleChanged: if (visible) requestPaint()
    }

    Connections {
        target: dial
        onAzimuthChanged: canvas.requestPaint()
        onElevationChanged: canvas.requestPaint()
        onBelowHorizonChanged: canvas.requestPaint()
        onWindowsChanged: canvas.requestPaint()
        onHasSunChanged: canvas.requestPaint()
        onMorningBlueColorChanged: canvas.requestPaint()
        onMorningGoldenColorChanged: canvas.requestPaint()
        onEveningGoldenColorChanged: canvas.requestPaint()
        onEveningBlueColorChanged: canvas.requestPaint()
    }

    Column {
        anchors.centerIn: parent
        width: Math.min(dial.width, dial.height) * 0.34
        spacing: Theme.paddingSmall / 2
        visible: dial.hasSun

        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            text: dial.azimuth.toFixed(1) + "°"
            font.pixelSize: Theme.fontSizeExtraLarge
            font.bold: true
            color: Theme.primaryColor
        }

        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            text: (dial.elevation >= 0 ? "+" : "") + dial.elevation.toFixed(1) + "°"
            font.pixelSize: Theme.fontSizeMedium
            color: dial.belowHorizon ? Theme.secondaryColor : Theme.highlightColor
        }

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            font.pixelSize: Theme.fontSizeExtraSmall
            color: Theme.secondaryColor
            text: dial.belowHorizon ? qsTr("below horizon") : qsTr("above horizon")
        }
    }

    Label {
        anchors.centerIn: parent
        visible: !dial.hasSun
        text: qsTr("Loading…")
        color: Theme.secondaryColor
    }
}
