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
            var outer = Math.min(width, height) * 0.46
            var inner = outer * 0.78
            var r = outer

            // Dial background ring and cardinal ticks.
            ctx.strokeStyle = Theme.secondaryColor
            ctx.lineWidth = Math.max(1, outer * 0.012)
            ctx.beginPath()
            ctx.arc(cx, cy, r, 0, Math.PI * 2, false)
            ctx.stroke()

            ctx.beginPath()
            ctx.arc(cx, cy, inner, 0, Math.PI * 2, false)
            ctx.stroke()

            for (var deg = 0; deg < 360; deg += 15) {
                var a = degToRad(deg)
                var major = (deg % 90) === 0
                var tickLen = major ? outer * 0.11 : outer * 0.05
                ctx.strokeStyle = major ? Theme.primaryColor : Theme.secondaryColor
                ctx.lineWidth = major ? Math.max(2, outer * 0.02) : Math.max(1, outer * 0.01)
                ctx.beginPath()
                ctx.moveTo(cx + Math.cos(a) * (r - tickLen), cy + Math.sin(a) * (r - tickLen))
                ctx.lineTo(cx + Math.cos(a) * r, cy + Math.sin(a) * r)
                ctx.stroke()
            }

            ctx.fillStyle = Theme.primaryColor
            ctx.font = "bold " + Math.max(12, Math.round(outer * 0.14)) + "px sans-serif"
            ctx.textAlign = "center"
            ctx.textBaseline = "middle"
            var labels = [["N", 0], ["E", 90], ["S", 180], ["W", 270]]
            for (var i = 0; i < labels.length; ++i) {
                var la = degToRad(labels[i][1])
                ctx.fillText(labels[i][0], cx + Math.cos(la) * (r - outer * 0.24),
                             cy + Math.sin(la) * (r - outer * 0.24))
            }

            // Photographic light window wedges (ring sectors).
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
                ctx.arc(cx, cy, outer * 0.96, s, eEnd, anticlockwise)
                ctx.arc(cx, cy, inner + outer * 0.02, eEnd, s, !anticlockwise)
                ctx.closePath()
                ctx.globalAlpha = 0.55
                ctx.fillStyle = windowColor(win.id)
                ctx.fill()
                ctx.globalAlpha = 1.0
            }

            // Sun azimuth indicator.
            if (hasSun) {
                var sa = degToRad(azimuth)
                var sx = cx + Math.cos(sa) * (inner - outer * 0.14)
                var sy = cy + Math.sin(sa) * (inner - outer * 0.14)
                ctx.strokeStyle = belowHorizon ? Theme.secondaryColor : Theme.highlightColor
                ctx.lineWidth = Math.max(2, outer * 0.025)
                if (belowHorizon) {
                    // Manual dashes: Qt 5.6 Canvas has no setLineDash().
                    var dx = sx - cx
                    var dy = sy - cy
                    var total = Math.sqrt(dx * dx + dy * dy)
                    if (total > 0) {
                        var ux = dx / total
                        var uy = dy / total
                        var dash = outer * 0.045
                        var gap = outer * 0.03
                        var pos = 0
                        while (pos < total) {
                            var segEnd = Math.min(pos + dash, total)
                            ctx.beginPath()
                            ctx.moveTo(cx + ux * pos, cy + uy * pos)
                            ctx.lineTo(cx + ux * segEnd, cy + uy * segEnd)
                            ctx.stroke()
                            pos = segEnd + gap
                        }
                    }
                } else {
                    ctx.beginPath()
                    ctx.moveTo(cx, cy)
                    ctx.lineTo(sx, sy)
                    ctx.stroke()
                }

                ctx.beginPath()
                ctx.arc(sx, sy, outer * 0.065, 0, Math.PI * 2, false)
                if (belowHorizon) {
                    ctx.strokeStyle = Theme.secondaryColor
                    ctx.lineWidth = Math.max(2, outer * 0.02)
                    ctx.stroke()
                } else {
                    ctx.fillStyle = Theme.highlightColor
                    ctx.fill()
                }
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
        spacing: Theme.paddingSmall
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
            color: Theme.highlightColor
        }

        Label {
            anchors.horizontalCenter: parent.horizontalCenter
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
