import QtQuick
import QtQuick.Controls.Basic

Item {
    id: root
    // Keep the previous geometry while hidden to avoid moving the
    // menu to the opposite screen edge during the last frame.
    property string page: ""
    readonly property string motion: desk.prefs.motion || "quiet"
    readonly property string finish: desk.prefs.material || "satin"
    property real reveal: 0
    visible: false
    focus: true
    function present() {
        const next = desk.popup;
        fade.stop();
        if (next) {
            if (visible && page !== next)
                reveal = 1;
            page = next;
            visible = true;
            if (next === "menu") {
                launch.category = 1;
                query.clear();
                query.navigating = false;
                apps.currentIndex = 0;
                apps.positionViewAtBeginning();
                query.forceActiveFocus();
            } else {
                root.forceActiveFocus();
            }
        }
        let target = next ? 1 : 0;
        if (motion === "off" || Math.abs(target - reveal) < 0.02) {
            reveal = target;
            if (!next)
                visible = false;
            return;
        }
        fade.from = reveal;
        fade.to = target;
        fade.duration = Math.max(40, Math.round(Math.abs(target - reveal) * (next ? (motion === "lift" ? 165 : 125) : 100)));
        fade.start();
    }
    Connections {
        target: desk
        function onOpened() {
            root.present();
        }
    }
    NumberAnimation {
        id: fade
        target: root
        property: "reveal"
        easing.type: to === 1 ? Easing.OutCubic : Easing.InOutQuad
        onFinished: if (!desk.popup)
            root.visible = false
    }
    Keys.onEscapePressed: desk.closeMenu()
    Shortcut {
        sequence: "Escape"
        enabled: !!desk.popup
        onActivated: desk.closeMenu()
    }
    MouseArea {
        anchors.fill: parent
        enabled: !!desk.popup
        onClicked: desk.closeMenu()
    }
    Rectangle {
        id: fly
        objectName: "popupBox"
        property bool menu: root.page === "menu"
        width: Math.min(root.width - 20, menu ? 400 : 364)
        height: Math.min(root.height - 20, menu ? 480 : root.page === "exit" ? 180 : root.page === "quick" ? 240 : 395)
        x: menu ? 10 : parent.width - width - 10
        y: parent.height - height - 10
        radius: 17
        color: "transparent"
        enabled: !!desk.popup
        // Text is fully hidden
        // while the background is blending with the desktop.
        readonly property real split: 0.43
        Frost {
            finish: root.finish
            opacity: Math.min(1, root.reveal / fly.split)
            layer.enabled: opacity > 0 && opacity < 1
        }
        MouseArea {
            anchors.fill: parent
        }
        Item {
            id: contents
            anchors.fill: parent
            opacity: Math.max(0, (root.reveal - fly.split) / (1 - fly.split))
            transform: Translate {
                y: root.motion === "lift" ? Math.round((1 - contents.opacity) * 6) : 0
            }
            Item {
                id: launch
                anchors.fill: parent
                visible: fly.menu
                property int category: 1
                TextField {
                    id: query
                    x: 14
                    y: 14
                    width: parent.width - 28
                    height: 32
                    leftPadding: 39
                    color: "white"
                    placeholderText: "Поиск приложений"
                    placeholderTextColor: "#cce5eaff"
                    font.pixelSize: 13
                    background: Rectangle {
                        radius: 9
                        color: "#25ffffff"
                        border.color: "#23ffffff"
                    }
                    Glyph {
                        x: 11
                        anchors.verticalCenter: parent.verticalCenter
                        name: "edit-find"
                        tint: "white"
                        width: 18
                    }
                    property bool navigating: false
                    onTextChanged: {
                        navigating = false;
                        apps.currentIndex = 0;
                    }
                    Keys.onPressed: event => {
                        if (!apps.count)
                            return;
                        const k = event.key;
                        if (k === Qt.Key_Up || k === Qt.Key_Down || ((k === Qt.Key_Left || k === Qt.Key_Right) && (!text || navigating))) {
                            let delta = k === Qt.Key_Up ? -5 : k === Qt.Key_Down ? 5 : k === Qt.Key_Left ? -1 : 1;
                            apps.currentIndex = navigating ? Math.max(0, Math.min(apps.count - 1, apps.currentIndex + delta)) : 0;
                            navigating = true;
                            event.accepted = true;
                        }
                    }
                    onAccepted: if (apps.count)
                        desk.launch(apps.model[Math.max(0, apps.currentIndex)].id)
                }
                Row {
                    x: 14
                    y: 56
                    spacing: 6
                    Repeater {
                        model: ["Все", "Основные", "Разработка", "Медиа", "Игры"]
                        Tap {
                            required property string modelData
                            required property int index
                            width: [46, 80, 93, 68, 57][index]
                            height: 24
                            size: 11
                            label: modelData
                            strong: true
                            base: launch.category === index ? "white" : "#40ffffff"
                            fg: launch.category === index ? "#0b172a" : "white"
                            border.color: "#45ffffff"
                            onHit: {
                                launch.category = index;
                                query.clear();
                                query.navigating = false;
                                apps.currentIndex = 0;
                                apps.positionViewAtBeginning();
                                query.forceActiveFocus();
                            }
                        }
                    }
                }
                GridView {
                    id: apps
                    x: 14
                    y: 96
                    width: parent.width - 28
                    height: parent.height - 153
                    cellWidth: width / 5
                    cellHeight: 78
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    model: desk.apps.filter(a => query.text ? (a.name + " " + a.extra + " " + a.id).toLowerCase().includes(query.text.toLowerCase()) : launch.category === 1 ? !a.id.includes(".") : !launch.category || a.cat.match([/./, /Office|Utility/, /Development|System/, /AudioVideo|Graphics/, /Game/][launch.category]))
                    delegate: Rectangle {
                        required property var modelData
                        width: apps.cellWidth
                        height: 74
                        radius: 11
                        color: m.pressed ? "#42ffffff" : m.containsMouse || (query.navigating && index === apps.currentIndex) ? "#25ffffff" : "transparent"
                        required property int index
                        Glyph {
                            width: 39
                            anchors.horizontalCenter: parent.horizontalCenter
                            y: 3
                            name: modelData.id === "photos" ? ":files/photos" : modelData.icon
                        }
                        Txt {
                            width: parent.width - 4
                            anchors.horizontalCenter: parent.horizontalCenter
                            horizontalAlignment: Text.AlignHCenter
                            y: 48
                            font.pixelSize: 11
                            color: "white"
                            text: modelData.name
                        }
                        MouseArea {
                            id: m
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: desk.launch(modelData.id)
                        }
                        ToolTip.visible: m.containsMouse
                        ToolTip.text: modelData.name
                        ToolTip.delay: 500
                    }
                }
                Rectangle {
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 52
                    x: 14
                    width: parent.width - 28
                    height: 1
                    color: "#40ffffff"
                }
                Row {
                    x: 16
                    y: parent.height - 43
                    spacing: 10
                    Rectangle {
                        width: 25
                        height: 25
                        y: 4
                        radius: 15
                        color: "#4279db"
                        border.color: "white"
                        Txt {
                            anchors.centerIn: parent
                            color: "white"
                            text: desk.user.slice(0, 1).toUpperCase()
                        }
                    }
                    Txt {
                        height: 34
                        color: "white"
                        text: desk.user
                        font.pixelSize: 13
                        width: 145
                    }
                }
                Row {
                    anchors.right: parent.right
                    anchors.rightMargin: 8
                    y: parent.height - 43
                    Tap {
                        glyph: "system-shutdown"
                        hint: "Завершить сеанс"
                        fg: "white"
                        onHit: desk.toggle("exit")
                    }
                    Tap {
                        glyph: "folder"
                        hint: "Файлы"
                        fg: "white"
                        onHit: desk.launch("files")
                    }
                    Tap {
                        glyph: "preferences-system"
                        hint: "Настройки"
                        fg: "white"
                        onHit: desk.launch("settings")
                    }
                }
            }
            Column {
                visible: !fly.menu
                x: 20
                y: 18
                width: parent.width - 40
                spacing: 14
                Txt {
                    text: ({
                            "quick": "Быстрые настройки",
                            "exit": "Завершить сеанс?",
                            "calendar": Qt.locale("ru_RU").standaloneMonthName(new Date().getMonth()) + " " + new Date().getFullYear(),
                            "notifications": "Уведомления"
                        })[root.page] || ""
                    color: "white"
                    font.pixelSize: 19
                    font.weight: 600
                }
                Column {
                    visible: root.page === "exit"
                    spacing: 15
                    Txt {
                        text: "Сохраните изменения в открытых окнах."
                        color: "white"
                        font.pixelSize: 14
                    }
                    Row {
                        spacing: 10
                        Tap {
                            width: 146
                            label: "Отмена"
                            fg: "white"
                            base: "#36ffffff"
                            onHit: desk.closeMenu()
                        }
                        Tap {
                            width: 146
                            label: "Выйти"
                            fg: "white"
                            base: "#d3494a"
                            onHit: desk.launch("exit")
                        }
                    }
                }
                Column {
                    visible: root.page === "quick"
                    spacing: 9
                    Row {
                        spacing: 5
                        Tap {
                            width: 155
                            label: desk.status.net ? "Сеть подключена" : "Настройки сети"
                            size: 14
                            fg: "white"
                            base: "#4468a4"
                            onHit: desk.openSettings(0)
                        }
                        Tap {
                            width: 155
                            label: desk.prefs.light ? "Тёмная тема" : "Светлая тема"
                            size: 14
                            fg: "white"
                            base: "#30ffffff"
                            onHit: desk.save("light", !desk.prefs.light)
                        }
                    }
                    Row {
                        Tap {
                            glyph: desk.status.mute ? "audio-volume-muted" : "audio-volume-high"
                            fg: "white"
                            onHit: desk.mute()
                        }
                        SlimSlider {
                            trackColor: "#47ffffff"
                            width: 240
                            from: 0
                            to: 100
                            value: desk.status.volume || 0
                            onMoved: desk.volume(Math.round(value))
                        }
                        Txt {
                            height: 34
                            color: "white"
                            text: (desk.status.volume || 0) + "%"
                            font.pixelSize: 13
                        }
                    }
                    Row {
                        spacing: 4
                        Repeater {
                            model: ["previous", "play-pause", "next"]
                            Tap {
                                required property string modelData
                                glyph: modelData === "play-pause" ? "media-playback-start" : "media-skip-" + modelData
                                fg: "white"
                                onHit: if (appMode !== "preview")
                                    playback.send(modelData)
                            }
                        }
                        Tap {
                            width: 188
                            label: "Параметры"
                            base: "#28ffffff"
                            fg: "white"
                            onHit: desk.launch("settings")
                        }
                    }
                    Row {
                        spacing: 5
                        Tap {
                            width: 155
                            label: "Блокировка"
                            fg: "white"
                            onHit: desk.launch("lock")
                        }
                        Tap {
                            width: 155
                            label: "Выйти"
                            fg: "white"
                            onHit: desk.toggle("exit")
                        }
                    }
                }
                Column {
                    visible: root.page === "calendar"
                    spacing: 8
                    DayOfWeekRow {
                        width: 320
                        locale: Qt.locale("ru_RU")
                        delegate: Txt {
                            required property string shortName
                            text: shortName
                            color: "white"
                            horizontalAlignment: Text.AlignHCenter
                        }
                    }
                    MonthGrid {
                        width: 320
                        height: 260
                        locale: Qt.locale("ru_RU")
                        month: new Date().getMonth()
                        year: new Date().getFullYear()
                        delegate: Rectangle {
                            required property var model
                            radius: 19
                            color: model.today ? "#477fff" : "transparent"
                            Txt {
                                anchors.centerIn: parent
                                text: model.day
                                color: "white"
                                opacity: model.month === new Date().getMonth() ? 1 : .35
                            }
                        }
                    }
                }
                Column {
                    visible: root.page === "notifications"
                    ListView {
                        width: 320
                        height: 290
                        model: desk.messages
                        clip: true
                        delegate: Column {
                            required property var modelData
                            width: 318
                            spacing: 5
                            Txt {
                                text: modelData.title
                                color: "white"
                                font.bold: true
                                width: 318
                            }
                            Txt {
                                text: modelData.body
                                color: "white"
                                font.pixelSize: 13
                                wrapMode: Text.Wrap
                                width: 318
                                bottomPadding: 13
                            }
                        }
                        Txt {
                            visible: !desk.messages.length
                            text: "Новых уведомлений нет"
                            color: "#bdcee2"
                        }
                    }
                    Tap {
                        label: "Очистить"
                        width: 320
                        base: "#26ffffff"
                        fg: "white"
                        onHit: desk.clear()
                    }
                }
            }
        }
    }
}
