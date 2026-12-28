import QtQuick

// One subtitle line drawn by the app (ADR-0003) with hover scanning (FR-05, D-04).
Item {
    id: root
    property string role: "scanned"          // "scanned" or "second"
    property string text: ""
    property real fontScale: 1.0
    // The text item that answers geometry questions (positionAt, positionToRectangle): a TextEdit, because
    // Text has neither. It sits exactly over the visible Text.
    readonly property alias label: geo
    readonly property bool hovered: hover.hovered
    // Fires when the pointer rests on a character: index into `text`, and the character's rectangle.
    signal hoverChanged2()
    // Timing target marker (FR-21): always on the top line while it is the target, on the bottom line
    // only while the toast is up.
    readonly property bool targeted: session.timingTarget === role
    readonly property bool markerShown: targeted && (role === "second" || session.timingFlash)
    visible: text !== ""
    implicitWidth: shown.implicitWidth + 28
    implicitHeight: shown.implicitHeight + 12

    // Which characters the open popup is about.
    property int markStart: -1
    property int markLength: 0

    Rectangle {
        anchors.fill: parent
        radius: Math.min(theme.radius, 10)
        color: Qt.rgba(0, 0, 0, 0.55)
    }
    Rectangle {
        objectName: "targetMark"
        visible: root.markerShown
        x: 0
        y: 4
        width: 3
        height: parent.height - 8
        radius: 1.5
        color: theme.accent
    }
    Rectangle {
        id: mark
        visible: root.markStart >= 0 && root.markLength > 0
        color: Qt.rgba(Qt.color(theme.accent).r, Qt.color(theme.accent).g, Qt.color(theme.accent).b, 0.5)
        radius: 3
        property rect a: root.markStart >= 0 ? geo.positionToRectangle(root.markStart) : Qt.rect(0, 0, 0, 0)
        property rect b: root.markStart >= 0 ? geo.positionToRectangle(root.markStart + root.markLength) : Qt.rect(0, 0, 0, 0)
        x: geo.x + a.x
        y: geo.y + a.y
        width: Math.max(4, b.x - a.x)
        height: a.height
        z: 0
    }
    Text {
        id: shown
        anchors.centerIn: parent
        width: Math.min(implicitWidth, root.parent ? root.parent.width * 0.92 - 28 : implicitWidth)
        text: root.text
        color: root.role === "second" ? "#E8E8E8" : "#FFFFFF"
        font.family: settings.fontFamily
        font.pixelSize: Math.round(settings.fontSize * (root.role === "second" ? 0.72 : 1.0) * root.fontScale)
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        style: Text.Outline
        styleColor: "#000000"
    }
    TextEdit {
        id: geo
        x: shown.x; y: shown.y
        width: shown.width; height: shown.height
        text: root.text
        color: "transparent"
        readOnly: true
        enabled: false      // geometry only: it must not take mouse presses meant for the tap handler (FR-20)
        selectByMouse: false
        activeFocusOnPress: false
        font: shown.font
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
    }

    // The character under the pointer: positionAt() gives the nearest boundary, so the character is the
    // one whose rectangle contains x.
    function charIndexAt(px, py) {
        let i = geo.positionAt(px, py)
        const r = geo.positionToRectangle(i)
        if (px < r.x && i > 0) i -= 1
        return i
    }
    // Center of character i in window coordinates (used by the harness tests).
    function sceneCenterOf(i) {
        const r = geo.positionToRectangle(i)
        return geo.mapToItem(null, r.x + 3, r.y + r.height / 2)
    }
    function modifierDown(mods) {
        const k = settings.activationKey
        if (k === "none") return true
        if (k === "shift") return (mods & Qt.ShiftModifier) !== 0
        if (k === "ctrl") return (mods & Qt.ControlModifier) !== 0
        if (k === "alt") return (mods & Qt.AltModifier) !== 0
        return true
    }
    property point lastPoint
    function scanHere(mods) {
        if (!hover.hovered || root.text === "") return
        if (!modifierDown(mods)) return
        const p = hover.point.position
        const lp = geo.mapFromItem(root, p.x, p.y)
        if (lp.x < 0 || lp.y < 0 || lp.x > geo.width || lp.y > geo.height) return
        session.scan(root.role, charIndexAt(lp.x, lp.y))
    }
    // FR-20: a click targets this line. The stage's tap handler (pause) skips taps over a cue line.
    TapHandler {
        acceptedButtons: Qt.LeftButton
        onTapped: session.setTimingTarget(root.role)
    }
    HoverHandler {
        id: hover
        onPointChanged: root.scanHere(point.modifiers)
        onHoveredChanged: root.hoverChanged2()
    }
}
