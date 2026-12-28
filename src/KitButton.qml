import QtQuick
import QtQuick.Controls.Material

// A flat button in the Mugi style: icon and/or label, accent when active.
Button {
    id: control
    property string glyph
    property bool active: false
    property bool primary: false
    property int pad: 12
    implicitHeight: 34
    implicitWidth: Math.max(34, row.implicitWidth + pad * 2)
    hoverEnabled: true
    focusPolicy: Qt.NoFocus
    contentItem: Item {
      implicitWidth: row.implicitWidth
      implicitHeight: row.implicitHeight
      Row {
        id: row
        spacing: 7
        anchors.centerIn: parent
        Icon { visible: control.glyph !== ""; name: control.glyph; anchors.verticalCenter: parent.verticalCenter
               color: control.primary ? theme.accentForeground : control.active ? theme.accent : theme.fg }
        Text { visible: control.text !== ""; text: control.text; anchors.verticalCenter: parent.verticalCenter
               font.family: ui.family; font.pixelSize: 13; font.weight: Font.Medium
               color: control.primary ? theme.accentForeground : control.active ? theme.accent : theme.fg }
      }
    }
    background: Rectangle {
        radius: Math.min(theme.radius, 10)
        color: control.primary ? (control.down ? Qt.darker(theme.accent, 1.2) : theme.accent)
             : control.down ? "#2a2a2a" : control.hovered ? "#222222" : control.active ? Qt.rgba(1, 1, 1, 0.06) : "transparent"
        border.width: control.primary || control.active ? 0 : (control.hovered ? 1 : 0)
        border.color: theme.border
    }
}
