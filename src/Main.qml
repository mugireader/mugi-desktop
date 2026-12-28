import QtQuick
import QtQuick.Controls.Material
import QtQuick.Dialogs
import QtQuick.Layouts
import Mugi

ApplicationWindow {
    id: win
    width: 1280
    height: 720
    minimumWidth: 640
    minimumHeight: 400
    visible: true
    title: session.videoPath === "" ? "Mugi" : session.title + " — Mugi"
    color: theme.bg
    visibility: fullscreen ? Window.FullScreen : Window.Windowed

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    property bool fullscreen: false
    property bool helpVisible: false
    property string panel: ""
    property bool controlsAwake: true
    readonly property bool controlsVisible: controlsAwake || player.paused || panel !== "" || controls.hovered || session.videoPath === ""
    // Where the hovered word is, so the popup opens right above or below it.
    readonly property real anchorX: {
        if (!session.popupVisible) return width / 2
        const cue = session.popupRole === "second" ? topCue : bottomCue
        const r = cue.label.positionToRectangle(session.hoverStart)
        return cue.label.mapToItem(stage, r.x, r.y).x
    }
    readonly property bool anyHover: topCue.hovered || bottomCue.hovered || popup.hover.hovered
    readonly property string offerProfile: {
        dictionaries.revision
        const p = session.profile
        return session.videoPath !== "" && p !== "" && !dictionaries.hasProfileDictionaries(p) && settings.skippedDownloads.indexOf(p) < 0 ? p : ""
    }

    function openDialog(purpose, directory) { filePicker.open(purpose, directory) }
    function toggleFullscreen() { fullscreen = !fullscreen }
    // A tap on a subtitle line targets it (FR-20) instead of pausing; `p` is in stage coordinates.
    function onCue(p) {
        for (const c of [topCue, bottomCue]) {
            const q = c.mapFromItem(stage, p.x, p.y)
            if (c.visible && q.x >= 0 && q.y >= 0 && q.x <= c.width && q.y <= c.height) return true
        }
        return false
    }
    function togglePanel(which) { panel = panel === which ? "" : which }

    Connections {
        target: filePicker
        function onPicked(purpose, path) {
            if (purpose === "video" || purpose === "folder") session.open(path)
            else if (purpose.startsWith("dictionary:")) dictionaries.importAsync(purpose.substring(11), "file://" + path)
        }
        function onUnavailable(purpose, directory) {
            fallbackPurpose = purpose
            if (directory) folderDialog.open(); else fileDialog.open()
        }
    }
    property string fallbackPurpose: ""
    FileDialog { id: fileDialog; onAccepted: filePicker.picked(win.fallbackPurpose, selectedFile.toString().replace("file://", "")) }
    FolderDialog { id: folderDialog; onAccepted: filePicker.picked(win.fallbackPurpose, selectedFolder.toString().replace("file://", "")) }

    // ---- keys (FR-06) ----
    Shortcut { sequence: "Space"; context: Qt.ApplicationShortcut; onActivated: session.togglePause() }
    Shortcut { sequence: "Ctrl+Left"; context: Qt.ApplicationShortcut; onActivated: session.previousCue() }
    Shortcut { sequence: "Ctrl+Right"; context: Qt.ApplicationShortcut; onActivated: session.nextCue() }
    Shortcut { sequence: "Ctrl+Shift+Left"; context: Qt.ApplicationShortcut; onActivated: session.alignToPrevious() }
    Shortcut { sequence: "Ctrl+Shift+Right"; context: Qt.ApplicationShortcut; onActivated: session.alignToNext() }
    Shortcut { sequence: "z"; context: Qt.ApplicationShortcut; onActivated: session.nudge(-100) }
    Shortcut { sequence: "Shift+Z"; context: Qt.ApplicationShortcut; onActivated: session.nudge(100) }
    Shortcut { sequence: "Tab"; context: Qt.ApplicationShortcut; onActivated: session.toggleTimingTarget() }
    Shortcut { sequence: "j"; context: Qt.ApplicationShortcut; onActivated: session.cycleTrack(1) }
    Shortcut { sequence: "Shift+J"; context: Qt.ApplicationShortcut; onActivated: session.cycleTrack(-1) }
    Shortcut { sequence: "Ctrl+T"; context: Qt.ApplicationShortcut; onActivated: session.swapLines() }
    Shortcut { sequences: ["?", "Shift+/"]; context: Qt.ApplicationShortcut; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut { sequence: "q"; context: Qt.ApplicationShortcut; onActivated: { session.commit(); Qt.quit() } }
    Shortcut { sequence: "f"; context: Qt.ApplicationShortcut; onActivated: win.toggleFullscreen() }
    Shortcut { sequence: "Left"; context: Qt.ApplicationShortcut; onActivated: session.seekBy(-5) }
    Shortcut { sequence: "Right"; context: Qt.ApplicationShortcut; onActivated: session.seekBy(5) }
    Shortcut { sequence: "Down"; context: Qt.ApplicationShortcut; onActivated: session.seekBy(-60) }
    Shortcut { sequence: "Up"; context: Qt.ApplicationShortcut; onActivated: session.seekBy(60) }
    Shortcut { sequences: [">", "Shift+."]; context: Qt.ApplicationShortcut; onActivated: session.nextFile() }
    Shortcut { sequences: ["<", "Shift+,"]; context: Qt.ApplicationShortcut; onActivated: session.previousFile() }
    Shortcut { sequence: "Ctrl+O"; context: Qt.ApplicationShortcut; onActivated: win.openDialog("video", false) }
    Shortcut { sequence: "Esc"; context: Qt.ApplicationShortcut; onActivated: {
        if (win.helpVisible) win.helpVisible = false
        else if (session.popupVisible) session.closePopup()
        else if (win.panel !== "") win.panel = ""
        else if (win.fullscreen) win.fullscreen = false
    } }

    // Holding the activation key over a word scans it without moving the pointer (D-04).
    Item {
        focus: true
        Keys.onPressed: ev => {
            const k = settings.activationKey
            const hit = (k === "shift" && ev.key === Qt.Key_Shift) || (k === "ctrl" && ev.key === Qt.Key_Control) || (k === "alt" && ev.key === Qt.Key_Alt)
            if (!hit) return
            const mods = k === "shift" ? Qt.ShiftModifier : k === "ctrl" ? Qt.ControlModifier : Qt.AltModifier
            if (bottomCue.hovered) bottomCue.scanHere(mods)
            else if (topCue.hovered) topCue.scanHere(mods)
        }
    }

    Item {
        id: stage
        anchors.fill: parent
        LayoutMirroring.enabled: false

        // Video layer
        Loader {
            id: videoLoader
            anchors.fill: parent
            sourceComponent: ui.software ? swVideo : glVideo
        }
        Component { id: glVideo; MpvVideo { player: appPlayer } }
        Component { id: swVideo; MpvVideoSw { player: appPlayer } }
        Image { anchors.fill: parent; source: ui.stillFrame; fillMode: Image.PreserveAspectCrop; visible: ui.stillFrame != "" && ui.stillFrame !== undefined }

        HoverHandler {
            id: stageHover
            cursorShape: win.controlsVisible ? Qt.ArrowCursor : Qt.BlankCursor
            onPointChanged: { win.controlsAwake = true; hideTimer.restart() }
        }
        TapHandler {
            acceptedButtons: Qt.LeftButton
            onTapped: (point, button) => { if (session.videoPath !== "" && !win.onCue(point.position)) session.togglePause() }
            onDoubleTapped: (point, button) => { if (!win.onCue(point.position)) win.toggleFullscreen() }
        }
        DropArea {
            anchors.fill: parent
            onDropped: drop => { if (drop.hasUrls) session.open(drop.urls[0].toString().replace("file://", "")) }
        }
        Timer { id: hideTimer; interval: 2600; onTriggered: win.controlsAwake = false }

        // Empty state
        ColumnLayout {
            visible: session.videoPath === ""
            anchors.centerIn: parent
            spacing: 14
            Image { source: "qrc:/mugi.svg"; sourceSize: Qt.size(112, 112); Layout.alignment: Qt.AlignHCenter }
            Text { text: "Mugi"; color: theme.fg; font.family: ui.family; font.pixelSize: 34; font.weight: Font.DemiBold; Layout.alignment: Qt.AlignHCenter }
            Text { text: qsTr("Watch with subtitles you can scan."); color: theme.muted; font.family: ui.family; font.pixelSize: 16; Layout.alignment: Qt.AlignHCenter }
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 8
                spacing: 10
                KitButton { primary: true; glyph: "open"; text: qsTr("Open video"); onClicked: win.openDialog("video", false) }
                KitButton { glyph: "folder"; text: qsTr("Open folder"); onClicked: win.openDialog("folder", true) }
                KitButton { glyph: "book"; text: qsTr("Dictionaries"); onClicked: win.togglePanel("dictionaries") }
            }
            Text { text: qsTr("or drop a file here · press ? for shortcuts"); color: theme.faint; font.family: ui.mono; font.pixelSize: 12; Layout.alignment: Qt.AlignHCenter }
            Text { visible: session.error !== ""; text: session.error; color: theme.danger; font.family: ui.family; font.pixelSize: 14; Layout.alignment: Qt.AlignHCenter }
        }

        // Subtitle lines: second line on top, scanned line at the bottom (FR-11)
        CueText {
            id: topCue
            objectName: "topCue"
            role: "second"
            text: session.secondText
            anchors.top: parent.top
            anchors.topMargin: 36
            anchors.horizontalCenter: parent.horizontalCenter
            markStart: session.popupVisible && session.popupRole === "second" ? session.hoverStart : -1
            markLength: session.hoverLength
            onHoverChanged2: win.hoverMoved()
        }
        CueText {
            id: bottomCue
            objectName: "bottomCue"
            role: "scanned"
            text: session.scannedText
            anchors.bottom: parent.bottom
            anchors.bottomMargin: settings.bottomMargin
            anchors.horizontalCenter: parent.horizontalCenter
            markStart: session.popupVisible && session.popupRole === "scanned" ? session.hoverStart : -1
            markLength: session.hoverLength
            onHoverChanged2: win.hoverMoved()
        }

        PopupCard {
            id: popup
            objectName: "popup"
            visible: session.popupVisible
            entries: session.popup
            profile: session.popupProfile
            missingProfile: session.missingProfile
            x: Math.max(12, Math.min(win.anchorX - 28, stage.width - width - 12))
            y: session.popupRole === "second" ? topCue.y + topCue.height + 10
                                              : Math.max(8, bottomCue.y - height - 10)
        }

        // Toast
        Rectangle {
            id: toast
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: 14
            visible: opacity > 0
            opacity: session.toast !== "" ? 1 : 0
            Behavior on opacity { NumberAnimation { duration: 140 } }
            width: toastText.implicitWidth + 28
            height: 32
            radius: Math.min(theme.radius, 16)
            color: Qt.rgba(0.08, 0.08, 0.08, 0.92)
            border.color: theme.border
            Text { id: toastText; anchors.centerIn: parent; text: session.toast; color: theme.fg; font.family: ui.family; font.pixelSize: 13 }
        }

        // First-run dictionary offer (FR-09, OQ-01)
        Rectangle {
            visible: win.offerProfile !== "" && !fetcher.busy || (fetcher.busy && win.offerProfile !== "")
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 16
            width: 340
            height: offerCol.implicitHeight + 28
            radius: Math.min(theme.radius, 12)
            color: theme.surface
            border.color: theme.border
            MouseArea { anchors.fill: parent }
            ColumnLayout {
                id: offerCol
                anchors.fill: parent
                anchors.margins: 14
                spacing: 8
                Text { Layout.fillWidth: true; wrapMode: Text.Wrap; color: theme.fg; font.family: ui.family; font.pixelSize: 14; font.weight: Font.DemiBold
                       text: win.offerProfile === "zh" ? qsTr("Look up Chinese with CC-CEDICT?") : qsTr("Look up Japanese with Jitendex?") }
                Text { Layout.fillWidth: true; wrapMode: Text.Wrap; color: theme.muted; font.family: ui.family; font.pixelSize: 12
                       text: fetcher.busy ? fetcher.status : qsTr("Free dictionary, about %1 MB, downloaded once.").arg(win.offerProfile === "zh" ? 8 : 39) }
                ProgressBar { visible: fetcher.busy; Layout.fillWidth: true; value: fetcher.progress }
                RowLayout {
                    visible: !fetcher.busy
                    KitButton { primary: true; text: qsTr("Download"); onClicked: fetcher.start(win.offerProfile) }
                    KitButton { text: qsTr("Not now"); onClicked: settings.skipDownloadOffer(win.offerProfile) }
                }
            }
        }

        ControlBar {
            id: controls
            anchors.left: parent.left
            anchors.right: sidePanel.left
            anchors.bottom: parent.bottom
            opacity: win.controlsVisible && session.videoPath !== "" ? 1 : 0
            visible: opacity > 0
            Behavior on opacity { NumberAnimation { duration: 160 } }
            panelOpen: win.panel === "tracks"
            fullscreen: win.fullscreen
            onTogglePanel: which => win.togglePanel(which)
            onToggleFullscreen: win.toggleFullscreen()
        }

        SidePanel {
            id: sidePanel
            x: win.panel !== "" ? parent.width - width : parent.width
            Behavior on x { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }
            height: parent.height
            page: win.panel === "" ? "tracks" : win.panel
            onCloseRequested: win.panel = ""
            onImportDictionary: profile => win.openDialog("dictionary:" + profile, false)
        }

        ShortcutsOverlay {
            objectName: "helpOverlay"
            anchors.fill: parent
            visible: win.helpVisible
            onDismissed: win.helpVisible = false
        }
    }

    // Popup anchoring and leaving (FR-05): the popup stays while the pointer is on the cue or on the popup.
    function hoverMoved() { if (!anyHover && session.popupVisible) leaveTimer.restart(); else leaveTimer.stop() }
    onAnyHoverChanged: hoverMoved()
    Timer { id: leaveTimer; interval: 250; onTriggered: if (!win.anyHover) session.closePopup() }
}
