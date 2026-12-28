import QtQuick
import QtQuick.Layouts

// `?` shows every shortcut (FR-06).
Rectangle {
    id: root
    signal dismissed()
    color: Qt.rgba(0, 0, 0, 0.72)
    MouseArea { anchors.fill: parent; onClicked: root.dismissed() }

    readonly property var rows: [
        [qsTr("Pause or play"), "Space"],
        [qsTr("Previous / next subtitle line"), "Ctrl+←  Ctrl+→"],
        [qsTr("Align timing to previous / next line"), "Ctrl+Shift+←  Ctrl+Shift+→"],
        [qsTr("Subtitle delay −0.1 s / +0.1 s"), "z  Z"],
        [qsTr("Timing keys act on the top or bottom line"), "Tab"],
        [qsTr("Next / previous subtitle track"), "j  J"],
        [qsTr("Swap scanned line and second line"), "Ctrl+T"],
        [qsTr("Seek 5 seconds"), "←  →"],
        [qsTr("Seek 60 seconds"), "↓  ↑"],
        [qsTr("Next / previous file"), ">  <"],
        [qsTr("Fullscreen"), "f"],
        [qsTr("Close popup or leave fullscreen"), "Esc"],
        [qsTr("This help"), "?"],
        [qsTr("Quit"), "q"],
    ]

    Rectangle {
        anchors.centerIn: parent
        width: 560
        height: col.implicitHeight + 48
        radius: Math.min(theme.radius, 14)
        color: theme.surface
        border.color: theme.border
        MouseArea { anchors.fill: parent }
        ColumnLayout {
            id: col
            anchors.fill: parent
            anchors.margins: 24
            spacing: 9
            Text { text: qsTr("Shortcuts"); color: theme.fg; font.family: ui.family; font.pixelSize: 20; font.weight: Font.DemiBold }
            Text { text: qsTr("Scanning is by hover. Set the activation key in Settings."); color: theme.muted; font.family: ui.family; font.pixelSize: 13 }
            Repeater {
                model: root.rows
                delegate: RowLayout {
                    required property var modelData
                    Layout.fillWidth: true
                    Text { text: modelData[0]; color: theme.fg; font.family: ui.family; font.pixelSize: 14; Layout.fillWidth: true }
                    Text { text: modelData[1]; color: theme.accent; font.family: ui.mono; font.pixelSize: 13 }
                }
            }
        }
    }
}
