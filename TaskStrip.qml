pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls as QQC
import org.kde.kirigami as Kirigami
import org.kde.taskmanager as Tasks

// The panel owns its background, menu button and system tray. Only the space
// between those elements belongs to this component.
Item {
    id: strip
    implicitWidth: 550
    implicitHeight: 52
    property int iconSize: 32
    property color accent: "white"
    property Item sampleWindow: null
    readonly property bool animate: desk.prefs.motion !== "off"
    // A keyboard-interactive layer can temporarily deactivate the client.
    // Preserve the last active indicator while it owns keyboard focus.
    property string activeKey: ""
    property bool menuFocus: false
    Timer {
        id: release
        interval: 145
        onTriggered: strip.menuFocus = false
    }
    Connections {
        target: desk
        function onOpened() {
            release.stop();
            if (desk.popup)
                strip.menuFocus = true;
            else
                release.start();
        }
    }
    property bool preview: typeof appMode !== "undefined" && appMode === "preview"
    Pins {
        id: pins
    }
    readonly property var entries: pins.entries
    Connections {
        target: desk
        function onSettingsRequested(page) {
            if (strip.preview || !strip.tasks)
                return;
            for (let i = 0; i < repeats.count; i++) {
                const t = repeats.itemAt(i);
                if (t && t.key === "settings" && t.running) {
                    strip.tasks.requestActivate(t.at(0));
                    break;
                }
            }
        }
    }
    readonly property var names: ({
            "files": "Файлы",
            "settings": "Настройки",
            "notes": "Заметки",
            "calc": "Калькулятор",
            "clock": "Часы",
            "music": "Музыка",
            "photos": "Фотографии",
            "terminal": "Терминал",
            "firefox.desktop": "Firefox",
            "com.discord.libdiscord.desktop": "Discord",
            "org.kde.dolphin.desktop": "Dolphin"
        })
    readonly property var icons: ({
            "photos": "files/photos",
            "files": "files/folder",
            "clock": "clock",
            "settings": "settings",
            "notes": "notes",
            "music": "music",
            "calc": "calc",
            "terminal": "terminal"
        })
    readonly property var systemIcons: ({
            "firefox.desktop": "firefox",
            "com.discord.libdiscord.desktop": "com.discord.libdiscord",
            "org.kde.dolphin.desktop": "org.kde.dolphin",
            "photos": "org.kde.gwenview"
        })
    function appFromURL(url) {
        const id = String(url).replace(/^.*[:/]/, "").split("?")[0];
        if (id.startsWith("local.lunaria."))
            return id.slice(14, -8);
        return id === "org.kde.konsole.desktop" ? "terminal" : id;
    }

    // The preview has no compositor. The session directly observes KWin tasks
    // including grouped windows, minimized state, and startup notification.
    Loader {
        id: taskSource
        active: !strip.preview
        sourceComponent: Component {
            Tasks.TasksModel {
                sortMode: Tasks.TasksModel.SortManual
                groupMode: Tasks.TasksModel.GroupApplications
                groupInline: false
                groupingWindowTasksThreshold: -1
                launchInPlace: true
                separateLaunchers: false
                hideActivatedLaunchers: true
                launcherList: strip.entries
            }
        }
    }
    readonly property var tasks: taskSource.item
    Flickable {
        id: viewport
        anchors.fill: parent
        clip: true
        contentHeight: height
        contentWidth: line.width
        flickableDirection: Flickable.HorizontalFlick
        boundsBehavior: Flickable.StopAtBounds
        interactive: contentWidth > width
        WheelHandler {
            enabled: viewport.interactive
            onWheel: event => {
                const distance = (event.angleDelta.y || event.angleDelta.x) / 120 * 50;
                viewport.contentX = Math.max(0, Math.min(viewport.contentWidth - viewport.width, viewport.contentX - distance));
                event.accepted = true;
            }
        }
        Row {
            id: line
            height: viewport.height
            Repeater {
                id: repeats
                model: strip.preview ? strip.entries : strip.tasks
                delegate: Item {
                    id: tile
                    required property int index
                    required property var model
                    width: Math.min(50, Math.max(38, Math.floor(viewport.width / Math.max(1, repeats.count))))
                    height: line.height
                    readonly property bool grouped: !strip.preview && !!model.IsGroupParent
                    readonly property bool running: !strip.preview && (!!model.IsWindow || grouped)
                    readonly property bool sample: strip.preview && key === "settings" && !!strip.sampleWindow && strip.sampleWindow.visible
                    readonly property bool selected: running && !!model.IsActive
                    function trackActive() {
                        if (selected && key)
                            strip.activeKey = key;
                    }
                    onSelectedChanged: trackActive()
                    onKeyChanged: trackActive()
                    Component.onCompleted: trackActive()
                    readonly property bool current: sample || selected || (running && strip.menuFocus && strip.activeKey === key && !model.IsMinimized)
                    Connections {
                        target: desk
                        function onOpened() {
                            hoverWait.stop();
                            hideWait.stop();
                            if (desk.popup && details.visible)
                                details.close();
                        }
                    }
                    readonly property bool pinned: strip.preview || !!model.IsLauncher || !!model.HasLauncher
                    readonly property string url: String(strip.preview ? strip.entries[index] : model.LauncherUrlWithoutIcon || model.LauncherUrl || "")
                    readonly property string key: strip.appFromURL(url || (model.StorageId || ""))
                    readonly property string title: strip.names[key] || model.AppName || model.display || key
                    readonly property var symbol: strip.icons[key] ? Qt.resolvedUrl(strip.icons[key] + ".svg") : (strip.preview ? strip.systemIcons[key] || "application-x-executable" : model.decoration)
                    readonly property int windows: grouped ? Number(model.ChildCount) : (running ? 1 : 0)
                    function at(child) {
                        return grouped ? strip.tasks.makeModelIndex(index, child) : strip.tasks.makeModelIndex(index);
                    }
                    function openTask() {
                        const switching = !!desk.popup;
                        desk.closeMenu();
                        if (key === "settings") {
                            desk.openSettings();
                        } else if (strip.preview) {
                            desk.launch(key);
                        } else if (grouped) {
                            details.actions = false;
                            details.open();
                        } else if (!switching && selected && model.IsMinimizable && !model.IsMinimized) {
                            strip.tasks.requestToggleMinimized(at(0));
                        } else if (!model.IsStartup) {
                            strip.tasks.requestActivate(at(0));
                        }
                    }
                    function togglePin() {
                        if (!strip.tasks || !url)
                            return;
                        const changed = pinned ? strip.tasks.requestRemoveLauncher(url) : strip.tasks.requestAddLauncher(url);
                        if (changed && typeof desk !== "undefined")
                            desk.save("pinnedApplications", JSON.stringify(Array.from(strip.tasks.launcherList)));
                    }
                    Accessible.role: Accessible.Button
                    Accessible.name: title
                    Accessible.onPressAction: openTask()
                    Rectangle {
                        width: parent.width - 4
                        height: Math.min(parent.height - 6, 46)
                        anchors.centerIn: parent
                        radius: 10
                        color: pointer.pressed ? "#41ffffff" : pointer.containsMouse || details.visible ? "#28ffffff" : tile.current ? "#18ffffff" : (!strip.preview && tile.model.IsDemandingAttention ? "#68ffb83b" : "transparent")
                        border.color: pointer.containsMouse || details.visible ? "#44ffffff" : "transparent"
                        Behavior on color {
                            enabled: strip.animate
                            ColorAnimation {
                                duration: 100
                            }
                        }
                    }
                    Kirigami.Icon {
                        anchors.centerIn: parent
                        width: Math.min(parent.width - 4, strip.iconSize)
                        height: width
                        source: tile.symbol
                        fallback: "application-x-executable"
                        animated: false
                    }
                    Rectangle {
                        anchors.bottom: parent.bottom
                        anchors.bottomMargin: 1
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: tile.current ? 21 : tile.grouped ? 8 : 3
                        height: 3
                        radius: 1.5
                        visible: tile.running || tile.sample
                        color: strip.accent
                        Behavior on width {
                            enabled: strip.animate
                            NumberAnimation {
                                duration: 96
                                easing.type: Easing.OutCubic
                            }
                        }
                    }
                    MouseArea {
                        id: pointer
                        anchors.fill: parent
                        hoverEnabled: true
                        acceptedButtons: Qt.LeftButton | Qt.MiddleButton | Qt.RightButton
                        onClicked: event => {
                            if (event.button !== Qt.LeftButton)
                                desk.closeMenu();
                            hoverWait.stop();
                            details.close();
                            if (event.button === Qt.LeftButton)
                                tile.openTask();
                            else if (!strip.preview && event.button === Qt.RightButton) {
                                details.actions = true;
                                details.open();
                            } else if (!strip.preview && event.button === Qt.MiddleButton && !tile.grouped && tile.running && tile.model.IsClosable) {
                                strip.tasks.requestClose(tile.at(0));
                            }
                        }
                        onEntered: {
                            hideWait.stop();
                            if (!desk.popup)
                                hoverWait.restart();
                        }
                        onExited: {
                            hoverWait.stop();
                            if (!details.actions)
                                hideWait.restart();
                        }
                    }
                    Timer {
                        id: hoverWait
                        interval: 450
                        onTriggered: if (desk.prefs.hints !== false && !desk.popup && !details.visible && pointer.containsMouse) {
                            details.actions = false;
                            details.open();
                        }
                    }
                    Timer {
                        id: hideWait
                        interval: 320
                        onTriggered: if (!pointer.containsMouse && !overPopup.hovered && !details.actions)
                            details.close()
                    }
                    QQC.Popup {
                        id: details
                        enter: Transition {}
                        exit: Transition {}
                        property bool actions: false
                        property var sampleImage
                        onAboutToShow: if (tile.sample) {
                            strip.sampleWindow.grabToImage(result => {
                                if (details.visible)
                                    details.sampleImage = result;
                            }, Qt.size(334, 172));
                        }
                        onClosed: sampleImage = null
                        parent: tile
                        x: Math.round((tile.width - width) / 2)
                        y: -height - 9
                        padding: 8
                        popupType: strip.preview ? QQC.Popup.Item : QQC.Popup.Window
                        focus: false
                        closePolicy: QQC.Popup.CloseOnPressOutside | QQC.Popup.CloseOnEscape
                        background: Rectangle {
                            color: "#f1222730"
                            border.color: "#3dffffff"
                            radius: 15
                        }
                        contentItem: Column {
                            spacing: 3
                            HoverHandler {
                                id: overPopup
                                onHoveredChanged: if (!hovered && !details.actions)
                                    hideWait.restart()
                            }
                            Column {
                                visible: tile.sample
                                spacing: 4
                                Item {
                                    width: 184
                                    height: 97
                                    Image {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        y: 8
                                        width: 167
                                        height: 86
                                        source: details.sampleImage ? details.sampleImage.url : ""
                                        fillMode: Image.PreserveAspectFit
                                    }
                                    MouseArea {
                                        anchors.fill: parent
                                        onClicked: details.close()
                                    }
                                }
                                Item {
                                    width: 184
                                    height: 28
                                    Text {
                                        anchors.verticalCenter: parent.verticalCenter
                                        text: tile.title + " — Lunaria"
                                        font.bold: true
                                        font.pixelSize: 12
                                        color: "white"
                                    }
                                    Rectangle {
                                        anchors.right: parent.right
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: 27
                                        height: 27
                                        radius: 7
                                        color: dismiss.containsMouse ? "#c94350" : "transparent"
                                        Text {
                                            anchors.centerIn: parent
                                            text: "×"
                                            color: "white"
                                            font.pixelSize: 19
                                        }
                                        MouseArea {
                                            id: dismiss
                                            anchors.fill: parent
                                            hoverEnabled: true
                                            onClicked: {
                                                details.close();
                                                strip.sampleWindow.visible = false;
                                            }
                                        }
                                    }
                                }
                            }
                            Text {
                                visible: !tile.sample
                                text: tile.title
                                font.bold: true
                                font.pixelSize: 13
                                color: "white"
                                elide: Text.ElideRight
                                leftPadding: 8
                                rightPadding: 8
                                topPadding: 5
                                bottomPadding: 5
                                width: tile.running || details.actions ? 245 : Math.min(245, implicitWidth)
                            }
                            ListView {
                                visible: tile.running
                                width: 245
                                height: Math.min(280, count * 40)
                                clip: true
                                model: details.visible ? tile.windows : 0
                                delegate: Rectangle {
                                    id: win
                                    required property int index
                                    width: 245
                                    height: 40
                                    radius: 9
                                    color: activate.containsMouse ? "#354e6b" : "#17ffffff"
                                    Kirigami.Icon {
                                        x: 8
                                        y: 8
                                        width: 24
                                        height: 24
                                        source: tile.symbol
                                    }
                                    Text {
                                        x: 41
                                        width: 163
                                        anchors.verticalCenter: parent.verticalCenter
                                        color: "white"
                                        font.pixelSize: 12
                                        text: tile.grouped ? strip.tasks.data(tile.at(win.index), Qt.DisplayRole) || tile.title : tile.model.display || tile.title
                                        elide: Text.ElideRight
                                    }
                                    MouseArea {
                                        id: activate
                                        width: parent.width - 39
                                        height: parent.height
                                        hoverEnabled: true
                                        onClicked: {
                                            const target = tile.at(win.index);
                                            details.close();
                                            strip.tasks.requestActivate(target);
                                        }
                                    }
                                    Rectangle {
                                        anchors.right: parent.right
                                        anchors.rightMargin: 5
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: 30
                                        height: 30
                                        radius: 8
                                        color: closeButton.containsMouse ? "#c94350" : "transparent"
                                        Text {
                                            anchors.centerIn: parent
                                            text: "×"
                                            color: "white"
                                            font.pixelSize: 19
                                        }
                                        MouseArea {
                                            id: closeButton
                                            hoverEnabled: true
                                            anchors.fill: parent
                                            onClicked: {
                                                const target = tile.at(win.index);
                                                details.close();
                                                strip.tasks.requestClose(target);
                                            }
                                        }
                                    }
                                }
                            }
                            Rectangle {
                                visible: details.actions && !!tile.url
                                width: 245
                                height: 36
                                radius: 9
                                color: pin.containsMouse ? "#354e6b" : "#17ffffff"
                                Text {
                                    anchors.centerIn: parent
                                    text: tile.pinned ? "Открепить от панели" : "Закрепить на панели"
                                    color: "white"
                                    font.pixelSize: 13
                                }
                                MouseArea {
                                    id: pin
                                    hoverEnabled: true
                                    anchors.fill: parent
                                    onClicked: {
                                        details.close();
                                        tile.togglePin();
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
