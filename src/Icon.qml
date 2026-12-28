import QtQuick

// Small line icons drawn on a canvas, so the app needs no icon font or theme.
Canvas {
    id: root
    property string name
    property color color: "white"
    implicitWidth: 20
    implicitHeight: 20
    width: 20
    height: 20
    onNameChanged: requestPaint()
    onColorChanged: requestPaint()
    onPaint: {
        const c = getContext("2d")
        c.reset()
        c.strokeStyle = color
        c.fillStyle = color
        c.lineWidth = 1.7
        c.lineCap = "round"
        c.lineJoin = "round"
        const line = (x1, y1, x2, y2) => { c.beginPath(); c.moveTo(x1, y1); c.lineTo(x2, y2); c.stroke() }
        switch (name) {
        case "play": c.beginPath(); c.moveTo(6, 3.5); c.lineTo(16.5, 10); c.lineTo(6, 16.5); c.closePath(); c.fill(); break
        case "pause": c.fillRect(5, 4, 3.4, 12); c.fillRect(11.6, 4, 3.4, 12); break
        case "cc": c.beginPath(); c.roundedRect(2, 4, 16, 12, 3, 3); c.stroke()
            c.beginPath(); c.arc(7.6, 10, 2.4, 0.9 * Math.PI, 1.1 * Math.PI + Math.PI, false); c.stroke()
            c.beginPath(); c.arc(13.4, 10, 2.4, 0.9 * Math.PI, 1.1 * Math.PI + Math.PI, false); c.stroke(); break
        case "volume": c.beginPath(); c.moveTo(3, 8); c.lineTo(6.5, 8); c.lineTo(10.5, 4.5); c.lineTo(10.5, 15.5); c.lineTo(6.5, 12); c.lineTo(3, 12); c.closePath(); c.fill()
            c.beginPath(); c.arc(10.5, 10, 4.2, -0.9, 0.9); c.stroke(); c.beginPath(); c.arc(10.5, 10, 7, -0.8, 0.8); c.stroke(); break
        case "fullscreen": line(3, 7, 3, 3); line(3, 3, 7, 3); line(13, 3, 17, 3); line(17, 3, 17, 7); line(17, 13, 17, 17); line(17, 17, 13, 17); line(7, 17, 3, 17); line(3, 17, 3, 13); break
        case "settings": line(3, 5, 17, 5); line(3, 10, 17, 10); line(3, 15, 17, 15)
            c.fillRect(11, 3, 3, 4, 1); c.fillRect(5, 8, 3, 4); c.fillRect(12, 13, 3, 4); break
        case "book": c.beginPath(); c.moveTo(10, 5); c.quadraticCurveTo(6, 3, 2.5, 4.5); c.lineTo(2.5, 15.5); c.quadraticCurveTo(6, 14, 10, 16); c.quadraticCurveTo(14, 14, 17.5, 15.5); c.lineTo(17.5, 4.5); c.quadraticCurveTo(14, 3, 10, 5); c.moveTo(10, 5); c.lineTo(10, 16); c.stroke(); break
        case "folder": c.beginPath(); c.moveTo(2.5, 5.5); c.lineTo(8, 5.5); c.lineTo(10, 7.5); c.lineTo(17.5, 7.5); c.lineTo(17.5, 15.5); c.lineTo(2.5, 15.5); c.closePath(); c.stroke(); break
        case "open": line(10, 4, 10, 16); line(4, 10, 16, 10); break
        case "close": line(5, 5, 15, 15); line(15, 5, 5, 15); break
        case "up": line(5, 12, 10, 7); line(10, 7, 15, 12); break
        case "down": line(5, 8, 10, 13); line(10, 13, 15, 8); break
        case "audio": c.beginPath(); c.arc(10, 10, 6.5, 0, 2 * Math.PI); c.stroke(); line(10, 6, 10, 14); line(7, 8, 7, 12); line(13, 8, 13, 12); break
        }
    }
}
