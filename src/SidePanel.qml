import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts

// Tracks, dictionaries and settings, one panel sliding in from the right.
Rectangle {
    id: root
    property string page: "tracks"
    signal closeRequested()
    signal importDictionary(string profile)
    width: 400
    color: theme.surface
    border.color: theme.border
    HoverHandler { id: hover }
    MouseArea { anchors.fill: parent; acceptedButtons: Qt.NoButton }

    property string dictProfile: "ja"
    property var dictionaryRows: dictionaries.dictionaryList(dictProfile)
    Connections { target: dictionaries; function onChanged() { root.dictionaryRows = dictionaries.dictionaryList(root.dictProfile) } }
    onDictProfileChanged: dictionaryRows = dictionaries.dictionaryList(dictProfile)

    component SectionTitle: Text { color: theme.muted; font.family: ui.mono; font.pixelSize: 11; font.letterSpacing: 1.2; font.capitalization: Font.AllUppercase }
    component Body: Text { color: theme.fg; font.family: ui.family; font.pixelSize: 14; wrapMode: Text.Wrap }
    component Segmented: Row {
        id: seg
        property var options: []        // [{value, label}]
        property string current
        signal picked(string value)
        spacing: 4
        Repeater {
            model: seg.options
            delegate: KitButton {
                required property var modelData
                text: modelData.label
                active: seg.current === modelData.value
                onClicked: seg.picked(modelData.value)
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 14
        RowLayout {
            Layout.fillWidth: true
            Text {
                Layout.fillWidth: true
                text: root.page === "tracks" ? qsTr("Subtitles and audio") : root.page === "dictionaries" ? qsTr("Dictionaries") : qsTr("Settings")
                color: theme.fg; font.family: ui.family; font.pixelSize: 20; font.weight: Font.DemiBold
            }
            KitButton { glyph: "close"; onClicked: root.closeRequested() }
        }

        // ---- tracks ----
        ScrollView {
            visible: root.page === "tracks"
            Layout.fillWidth: true; Layout.fillHeight: true
            contentWidth: availableWidth
            ColumnLayout {
                width: parent.width
                spacing: 12
                SectionTitle { text: qsTr("Scanned line (bottom) and second line (top)") }
                Body { visible: session.trackList.length === 0; text: session.indexing ? qsTr("Reading subtitles…") : qsTr("No text subtitles found. Put Name.<lang>.srt next to the video."); color: theme.muted }
                Repeater {
                    model: session.trackList
                    delegate: Rectangle {
                        required property var modelData
                        Layout.fillWidth: true
                        height: 66
                        radius: Math.min(theme.radius, 10)
                        color: theme.surface2
                        border.color: modelData.scanned ? theme.accent : theme.border
                        ColumnLayout {
                            anchors.fill: parent; anchors.margins: 10; spacing: 4
                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: modelData.label; color: theme.fg; font.family: ui.family; font.pixelSize: 14; font.weight: Font.Medium; Layout.fillWidth: true; elide: Text.ElideRight }
                                Text { text: modelData.offset; visible: modelData.offset !== "+0.000 s"; color: theme.muted; font.family: ui.mono; font.pixelSize: 11 }
                                KitButton { objectName: "delayMinus"; height: 22; implicitHeight: 22; implicitWidth: 26; pad: 6; text: "−"; onClicked: session.nudgeTrack(modelData.key, -100) }
                                KitButton { objectName: "delayPlus"; height: 22; implicitHeight: 22; implicitWidth: 26; pad: 6; text: "+"; onClicked: session.nudgeTrack(modelData.key, 100) }
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: modelData.detail; color: theme.faint; font.family: ui.mono; font.pixelSize: 11; Layout.fillWidth: true; elide: Text.ElideRight }
                                KitButton { height: 26; implicitHeight: 26; pad: 8; text: qsTr("Scan"); active: modelData.scanned; onClicked: session.setScanned(modelData.key) }
                                KitButton { height: 26; implicitHeight: 26; pad: 8; text: qsTr("Top"); active: modelData.second; onClicked: modelData.second ? session.setSecond("") : session.setSecond(modelData.key) }
                            }
                        }
                    }
                }
                SectionTitle { text: qsTr("Dictionary for this video") }
                Segmented {
                    options: [{value: "", label: qsTr("Auto")}, {value: "ja", label: "日本語"}, {value: "zh", label: "中文"}]
                    current: ""
                    onPicked: v => session.setProfileOverride(v)
                }
                Body { text: qsTr("Auto follows the subtitle language."); color: theme.muted; font.pixelSize: 12 }
                SectionTitle { text: qsTr("Audio"); visible: player.audioTracks.length > 1 }
                Repeater {
                    model: player.audioTracks.length > 1 ? player.audioTracks : []
                    delegate: KitButton {
                        required property var modelData
                        Layout.fillWidth: true
                        text: modelData.label
                        active: modelData.id === player.audioTrack
                        onClicked: player.setAudioTrack(modelData.id)
                    }
                }
            }
        }

        // ---- dictionaries ----
        ColumnLayout {
            visible: root.page === "dictionaries"
            Layout.fillWidth: true; Layout.fillHeight: true
            spacing: 12
            Segmented {
                options: [{value: "ja", label: "日本語"}, {value: "zh", label: "中文"}]
                current: root.dictProfile
                onPicked: v => root.dictProfile = v
            }
            ScrollView {
                Layout.fillWidth: true; Layout.fillHeight: true
                contentWidth: availableWidth
                ColumnLayout {
                    width: parent.width
                    spacing: 8
                    Body { visible: root.dictionaryRows.length === 0; text: qsTr("No dictionaries for this language yet."); color: theme.muted }
                    Repeater {
                        model: root.dictionaryRows
                        delegate: Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            height: 58
                            radius: Math.min(theme.radius, 10)
                            color: theme.surface2
                            border.color: theme.border
                            RowLayout {
                                anchors.fill: parent; anchors.margins: 10; spacing: 6
                                Switch { checked: modelData.enabled; focusPolicy: Qt.NoFocus; onToggled: dictionaries.toggleDictionary(root.dictProfile, modelData.dir, checked) }
                                ColumnLayout {
                                    Layout.fillWidth: true; spacing: 2
                                    Text { text: modelData.title; color: theme.fg; font.family: ui.family; font.pixelSize: 14; font.weight: Font.Medium; elide: Text.ElideRight; Layout.fillWidth: true }
                                    Text { text: modelData.kinds; color: theme.faint; font.family: ui.mono; font.pixelSize: 11 }
                                }
                                KitButton { glyph: "up"; pad: 4; onClicked: dictionaries.moveDictionary(root.dictProfile, modelData.dir, -1) }
                                KitButton { glyph: "down"; pad: 4; onClicked: dictionaries.moveDictionary(root.dictProfile, modelData.dir, 1) }
                                KitButton { glyph: "close"; pad: 4; onClicked: dictionaries.removeDictionary(root.dictProfile, modelData.dir) }
                            }
                        }
                    }
                }
            }
            Text { Layout.fillWidth: true; visible: importStatus.text !== ""; id: importStatus; color: theme.muted; font.family: ui.family; font.pixelSize: 13; wrapMode: Text.Wrap }
            ProgressBar { visible: fetcher.busy; Layout.fillWidth: true; value: fetcher.progress }
            Text { Layout.fillWidth: true; visible: fetcher.status !== "" && fetcher.busy; text: fetcher.status; color: theme.muted; font.family: ui.family; font.pixelSize: 13; wrapMode: Text.Wrap }
            RowLayout {
                Layout.fillWidth: true
                KitButton { glyph: "open"; text: qsTr("Import zip"); onClicked: root.importDictionary(root.dictProfile) }
                KitButton { primary: true; enabled: !fetcher.busy; text: qsTr("Download %1").arg(fetcher.labelFor(root.dictProfile)); onClicked: fetcher.start(root.dictProfile) }
            }
            Connections {
                target: dictionaries
                function onImportFinished(profile, ok, message) { importStatus.text = ok ? qsTr("Imported %1").arg(message) : message }
            }
            Connections { target: fetcher; function onFinished(profile, ok, message) { importStatus.text = message } }
        }

        // ---- settings ----
        ScrollView {
            visible: root.page === "settings"
            Layout.fillWidth: true; Layout.fillHeight: true
            contentWidth: availableWidth
            ColumnLayout {
                width: parent.width
                spacing: 12
                SectionTitle { text: qsTr("Scan with") }
                Segmented {
                    options: [{value: "none", label: qsTr("Hover")}, {value: "shift", label: "Shift"}, {value: "ctrl", label: "Ctrl"}, {value: "alt", label: "Alt"}]
                    current: settings.activationKey
                    onPicked: v => settings.activationKey = v
                }
                Body { text: settings.activationKey === "none" ? qsTr("Hover a word to look it up.") : qsTr("Hold the key while hovering a word."); color: theme.muted; font.pixelSize: 12 }
                RowLayout { Layout.fillWidth: true; Body { text: qsTr("Pause while the popup is open"); Layout.fillWidth: true }
                    Switch { checked: settings.pauseOnScan; focusPolicy: Qt.NoFocus; onToggled: settings.pauseOnScan = checked } }

                SectionTitle { text: qsTr("Subtitles") }
                Segmented {
                    options: [{value: "Noto Serif CJK JP", label: "Noto Serif JP"}, {value: "Noto Serif CJK SC", label: "Noto Serif SC"}, {value: "Yu Mincho", label: "Yu Mincho"}]
                    current: settings.fontFamily
                    onPicked: v => settings.fontFamily = v
                }
                RowLayout { Layout.fillWidth: true; Body { text: qsTr("Size"); Layout.preferredWidth: 90 }
                    Slider { Layout.fillWidth: true; focusPolicy: Qt.NoFocus; from: 20; to: 72; stepSize: 1; value: settings.fontSize; onMoved: settings.fontSize = Math.round(value) }
                    Text { text: settings.fontSize; color: theme.muted; font.family: ui.mono; font.pixelSize: 12 } }
                RowLayout { Layout.fillWidth: true; Body { text: qsTr("Bottom margin"); Layout.preferredWidth: 90 }
                    Slider { Layout.fillWidth: true; focusPolicy: Qt.NoFocus; from: 0; to: 240; stepSize: 4; value: settings.bottomMargin; onMoved: settings.bottomMargin = Math.round(value) }
                    Text { text: settings.bottomMargin; color: theme.muted; font.family: ui.mono; font.pixelSize: 12 } }

                SectionTitle { text: qsTr("Popup") }
                Body { text: qsTr("Pinyin tone colors") }
                Segmented {
                    options: [{value: "standard", label: qsTr("Standard")}, {value: "pleco", label: "Pleco"}]
                    current: settings.tonePalette
                    onPicked: v => settings.tonePalette = v
                }
                RowLayout { Layout.fillWidth: true; Body { text: qsTr("Pure black popup (OLED)"); Layout.fillWidth: true }
                    Switch { checked: settings.oledPopup; focusPolicy: Qt.NoFocus; onToggled: settings.oledPopup = checked } }

                SectionTitle { text: qsTr("Video") }
                Body { text: qsTr("Hardware decoding") }
                Segmented {
                    options: [{value: "auto", label: qsTr("Auto (VAAPI first)")}, {value: "no", label: qsTr("Off")}]
                    current: settings.hwdec
                    onPicked: v => { settings.hwdec = v; player.setHardwareDecoding(v) }
                }
                Body { visible: player.hwdec !== ""; text: qsTr("Decoding with: %1").arg(player.hwdec); color: theme.muted; font.pixelSize: 12 }
            }
        }
    }
}
