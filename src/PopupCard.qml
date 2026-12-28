import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts

// The compact Zhongwen-like popup (FR-14): headword line, then the gloss line joined by " ◆ ".
Rectangle {
    id: root
    property var entries: []
    property string profile: "ja"
    property string missingProfile: ""
    readonly property alias hover: hover
    readonly property real maxHeight: parent ? parent.height * 0.62 : 400
    width: Math.min(480, Math.max(280, content.implicitWidth + 32))
    height: Math.min(maxHeight, content.implicitHeight + 24)
    radius: Math.min(theme.radius, 12)
    color: settings.oledPopup ? "#000000" : theme.surface
    border.color: "#3a3a3a"
    border.width: 1
    clip: true

    HoverHandler { id: hover }

    Flickable {
        anchors.fill: parent
        anchors.margins: 12
        contentWidth: width
        contentHeight: content.implicitHeight
        interactive: contentHeight > height
        boundsBehavior: Flickable.StopAtBounds
        ColumnLayout {
            id: content
            width: parent.width
            spacing: 10

            // First run: this profile has no dictionary yet.
            ColumnLayout {
                visible: root.missingProfile !== ""
                spacing: 8
                Text {
                    Layout.fillWidth: true
                    text: root.missingProfile === "zh" ? qsTr("No Chinese dictionary yet.") : qsTr("No Japanese dictionary yet.")
                    color: theme.fg; font.family: ui.family; font.pixelSize: 15; font.weight: Font.DemiBold
                    wrapMode: Text.Wrap
                }
                Text {
                    Layout.fillWidth: true
                    text: fetcher.busy ? fetcher.status : qsTr("Download %1 (free, CC BY-SA 4.0) or import a Yomitan zip in the dictionaries panel.").arg(fetcher.labelFor(root.missingProfile))
                    color: theme.muted; font.family: ui.family; font.pixelSize: 13; wrapMode: Text.Wrap
                }
                ProgressBar { visible: fetcher.busy; Layout.fillWidth: true; value: fetcher.progress }
                KitButton {
                    visible: !fetcher.busy
                    primary: true
                    text: qsTr("Download %1").arg(fetcher.labelFor(root.missingProfile))
                    onClicked: fetcher.start(root.missingProfile)
                }
            }

            Repeater {
                model: root.entries
                delegate: ColumnLayout {
                    id: entry
                    required property var modelData
                    required property int index
                    Layout.fillWidth: true
                    spacing: 3
                    readonly property bool chinese: modelData.profile === "zh"

                    Flow {
                        Layout.fillWidth: true
                        spacing: 10
                        // Japanese: furigana above the expression, like Yomitan.
                        Column {
                            visible: !entry.chinese
                            spacing: -2
                            Text {
                                visible: modelData.reading !== ""
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: modelData.reading
                                color: theme.muted
                                font.family: settings.fontFamily
                                font.pixelSize: index === 0 ? 12 : 11
                            }
                            Text {
                                text: modelData.headword
                                color: "#FFFFFF"
                                font.family: settings.fontFamily
                                font.pixelSize: index === 0 ? 30 : 22
                                font.weight: Font.Medium
                            }
                        }
                        // Chinese: simplified, traditional, then pinyin colored by tone.
                        Text {
                            visible: entry.chinese
                            text: modelData.headword
                            color: "#7070e0"
                            font.family: settings.fontFamily
                            font.pixelSize: index === 0 ? 30 : 22
                            font.weight: Font.Medium
                        }
                        Text {
                            visible: entry.chinese && modelData.traditional !== ""
                            text: modelData.traditional
                            color: "#7070e0"
                            font.family: settings.fontFamily
                            font.pixelSize: index === 0 ? 30 : 22
                            font.weight: Font.Medium
                        }
                        Row {
                            visible: entry.chinese
                            spacing: 5
                            anchors.verticalCenter: undefined
                            height: 30
                            Repeater {
                                model: entry.chinese ? modelData.syllables : []
                                delegate: Text {
                                    required property var modelData
                                    text: modelData.text
                                    color: modelData.color
                                    font.family: ui.family
                                    font.pixelSize: index === 0 ? 20 : 16
                                    font.weight: Font.Medium
                                    anchors.baseline: undefined
                                    verticalAlignment: Text.AlignBottom
                                    height: 30
                                }
                            }
                        }
                    }
                    Text {
                        Layout.fillWidth: true
                        visible: modelData.gloss !== ""
                        text: modelData.gloss
                        color: "#FFFFFF"
                        font.family: ui.family
                        font.pixelSize: index === 0 ? 15 : 14
                        font.weight: Font.DemiBold
                        wrapMode: Text.Wrap
                        lineHeight: 1.15
                    }
                    Flow {
                        Layout.fillWidth: true
                        spacing: 6
                        visible: modelData.deinflection.length > 0 || modelData.frequencies.length > 0 || modelData.pitches.length > 0
                        Repeater {
                            model: modelData.deinflection
                            delegate: Chip { required property string modelData; label: modelData; tint: "#A78BFA" }
                        }
                        Repeater {
                            model: modelData.frequencies
                            delegate: Chip { required property var modelData; label: modelData.dict + "  " + modelData.value; tint: "#38BDF8" }
                        }
                        Repeater {
                            model: modelData.pitches
                            delegate: Chip { required property var modelData; label: "[" + modelData.position + "]"; tint: theme.accent }
                        }
                    }
                    Rectangle {
                        visible: index < root.entries.length - 1
                        Layout.fillWidth: true
                        Layout.topMargin: 6
                        height: 1
                        color: "#242424"
                    }
                }
            }
        }
    }

    component Chip: Rectangle {
        property string label
        property color tint: theme.muted
        implicitHeight: 20
        implicitWidth: chipText.implicitWidth + 14
        radius: 10
        color: Qt.rgba(tint.r, tint.g, tint.b, 0.12)
        Text {
            id: chipText
            anchors.centerIn: parent
            text: parent.label
            color: parent.tint
            font.family: ui.mono
            font.pixelSize: 11
        }
    }
}
