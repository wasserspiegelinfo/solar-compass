import QtQuick 2.0
import Sailfish.Silica 1.0

Item {
    id: icon

    property string kind: ""
    property color color: Theme.secondaryColor
    property color themeColor: Theme.secondaryColor
    property var themeColorScheme: Theme.colorScheme

    implicitWidth: Theme.iconSizeSmall
    implicitHeight: Theme.iconSizeSmall

    onKindChanged: canvas.requestPaint()
    onColorChanged: canvas.requestPaint()
    onThemeColorChanged: canvas.requestPaint()
    onThemeColorSchemeChanged: canvas.requestPaint()
    onWidthChanged: canvas.requestPaint()
    onHeightChanged: canvas.requestPaint()

    Canvas {
        id: canvas
        anchors.fill: parent
        onPaint: {
            var ctx = getContext("2d")
            if (width <= 0 || height <= 0)
                return
            ctx.clearRect(0, 0, width, height)
            var w = width
            var h = height
            var cx = w / 2
            var cy = h / 2
            var line = Math.max(1.2, Math.min(w, h) * 0.075)
            ctx.strokeStyle = icon.color
            ctx.fillStyle = icon.color
            ctx.lineWidth = line
            ctx.lineCap = "round"

            function ray(angle, inner, outer, originY) {
                ctx.beginPath()
                ctx.moveTo(cx + Math.cos(angle) * inner, originY + Math.sin(angle) * inner)
                ctx.lineTo(cx + Math.cos(angle) * outer, originY + Math.sin(angle) * outer)
                ctx.stroke()
            }

            if (icon.kind === appConstants.boundaryKind.solarNoon) {
                var noonRadius = Math.min(w, h) * 0.18
                ctx.beginPath()
                ctx.arc(cx, cy, noonRadius, 0, Math.PI * 2, false)
                ctx.stroke()
                for (var i = 0; i < 8; ++i) {
                    ray(i * Math.PI / 4, noonRadius + line * 1.4, noonRadius + line * 3.4, cy)
                }
            } else if (icon.kind === appConstants.boundaryKind.sunrise) {
                var horizon = h * 0.72
                var sunRadius = Math.min(w, h) * 0.22
                ctx.beginPath()
                ctx.arc(cx, horizon, sunRadius, Math.PI, 2 * Math.PI, false)
                ctx.stroke()
                for (var j = 0; j < 5; ++j) {
                    ray(Math.PI + (j + 1) * Math.PI / 6, sunRadius, sunRadius + line * 1.8,
                        horizon)
                }
                ctx.beginPath()
                ctx.moveTo(w * 0.1, horizon + line)
                ctx.lineTo(w * 0.9, horizon + line)
                ctx.stroke()
            } else if (icon.kind === appConstants.boundaryKind.sunset) {
                var horizonSet = h * 0.28
                var setRadius = Math.min(w, h) * 0.22
                ctx.beginPath()
                ctx.arc(cx, horizonSet, setRadius, 0, Math.PI, false)
                ctx.stroke()
                for (var k = 0; k < 5; ++k) {
                    ray((k + 1) * Math.PI / 6, setRadius, setRadius + line * 1.8,
                        horizonSet)
                }
                ctx.beginPath()
                ctx.moveTo(w * 0.1, horizonSet - line)
                ctx.lineTo(w * 0.9, horizonSet - line)
                ctx.stroke()
            }
        }
    }
}
