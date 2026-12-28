import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts

// Play controls (FR-02). Fades out after a moment without pointer movement while playing.
Rectangle {
    id: root
    property bool panelOpen: false
    signal openFile()
    signal openFolder()
    signal togglePanel(string which)
    signal toggleFullscreen()
    property bool fullscreen: false
    readonly property alias hovered: hover.hovered
    height: 60
    radius: 0
    gradient: Gradient {
        GradientStop { position: 0; color: "transparent" }
        GradientStop { position: 1; color: Qt.rgba(0, 0, 0, 0.82) }
    }
    HoverHandler { id: hover }

    function fmt(s) {
        s = Math.max(0, Math.floor(s))
        const h = Math.floor(s / 3600), m = Math.floor((s % 3600) / 60), x = s % 60
        const two = n => (n < 10 ? "0" : "") + n
        return h > 0 ? h + ":" + two(m) + ":" + two(x) : m + ":" + two(x)
    }

    RowLayout {
        anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
        anchors.margins: 12
        anchors.bottomMargin: 10
        spacing: 6
        KitButton { glyph: player.paused ? "play" : "pause"; onClicked: session.togglePause(); Accessible.name: qsTr("Play or pause") }
        Text {
            text: root.fmt(player.position)
            color: theme.fg; font.family: ui.mono; font.pixelSize: 12
            Layout.preferredWidth: 52; horizontalAlignment: Text.AlignRight
        }
        Slider {
            id: seek
            Layout.fillWidth: true
            focusPolicy: Qt.NoFocus
            from: 0; to: Math.max(1, player.duration)
            value: (seek.to, player.position)   // depends on `to` too, or a late duration leaves it clamped
            onMoved: player.seek(value, false, false)
            background: Rectangle {
                x: seek.leftPadding; y: seek.topPadding + seek.availableHeight / 2 - height / 2
                width: seek.availableWidth; height: 4; radius: 2; color: "#3a3a3a"
                Rectangle { width: seek.visualPosition * parent.width; height: parent.height; radius: 2; color: theme.accent }
            }
            handle: Rectangle {
                x: seek.leftPadding + seek.visualPosition * (seek.availableWidth - width); y: seek.topPadding + seek.availableHeight / 2 - height / 2
                width: seek.hovered || seek.pressed ? 14 : 10; height: width; radius: width / 2; color: "#ffffff"
            }
        }
        Text {
            text: root.fmt(player.duration)
            color: theme.muted; font.family: ui.mono; font.pixelSize: 12
            Layout.preferredWidth: 52
        }
        KitButton {
            text: player.speed === 1 ? "1×" : player.speed + "×"
            onClicked: { const s = [0.75, 1, 1.25, 1.5, 2]; const i = s.indexOf(player.speed); player.setSpeed(s[(i + 1) % s.length]) }
            Accessible.name: qsTr("Playback speed")
        }
        KitButton { glyph: "cc"; active: root.panelOpen; onClicked: root.togglePanel("tracks"); Accessible.name: qsTr("Subtitle tracks") }
        KitButton { glyph: "book"; onClicked: root.togglePanel("dictionaries"); Accessible.name: qsTr("Dictionaries") }
        KitButton { glyph: "settings"; onClicked: root.togglePanel("settings"); Accessible.name: qsTr("Settings") }
        Icon { name: "volume"; color: theme.muted; Layout.leftMargin: 6 }
        Slider {
            id: vol
            Layout.preferredWidth: 84
            focusPolicy: Qt.NoFocus
            from: 0; to: 130; value: player.volume
            onMoved: player.setVolume(Math.round(value))
            background: Rectangle {
                x: vol.leftPadding; y: vol.topPadding + vol.availableHeight / 2 - height / 2
                width: vol.availableWidth; height: 3; radius: 2; color: "#3a3a3a"
                Rectangle { width: vol.visualPosition * parent.width; height: parent.height; radius: 2; color: "#d0d0d0" }
            }
            handle: Rectangle {
                x: vol.leftPadding + vol.visualPosition * (vol.availableWidth - width); y: vol.topPadding + vol.availableHeight / 2 - height / 2
                width: 10; height: 10; radius: 5; color: "#ffffff"
            }
        }
        KitButton { glyph: "fullscreen"; onClicked: root.toggleFullscreen(); Accessible.name: qsTr("Fullscreen") }
    }
}
