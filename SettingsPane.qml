import QtQuick
import QtQuick.Controls.Basic

Rectangle {
    id: root
    property bool sample: false
    property bool light: !!desk.prefs.light
    property color bg: light ? "#f5f8fb" : "#0c0e10"
    property color fg: light ? "#15171a" : "white"
    property color card: light ? "#ffffff" : "#17191c"
    property color accent: desk.prefs.accent || "#4a80ff"
    property int page: 5
    property int side: Math.min(240, width * 0.31)
    property var sections: ["Сеть", "Bluetooth", "Экраны", "Звук", "Питание", "Оформление", "Приложения", "Уведомления", "Клавиатура", "Мышь", "О системе"]
    property var icons: ["network-wired", "preferences-system-bluetooth", "video-display", "audio-volume-high", "battery-full", "draw-brush", "view-grid", "notifications", "input-keyboard", "input-mouse", "help-about"]
    readonly property var keywords: ["wifi wi-fi интернет vpn прокси подключение", "блютуз устройства сопряжение", "яркость дисплей разрешение масштаб ночной цвет", "громкость динамик микрофон аудио", "батарея заряд сон экономия", "обои тема цвет панель пуск прозрачность анимация фон время часы секунды ярлыки", "закрепить автозапуск по умолчанию программы", "баннеры не беспокоить", "раскладки язык горячие клавиши сочетания", "указатель прокрутка курсор тачпад подсказки", "память процессор ядро версия linux"]
    readonly property var matches: sections.map((s, i) => i).filter(i => (sections[i] + " " + keywords[i]).toLowerCase().includes(find.text.trim().toLowerCase()))
    function go(index) {
        if (index < 0 || index >= sections.length)
            return;
        root.page = index;
        if (index === 5 && find.text.toLowerCase().includes("обои"))
            appearance.contentY = Math.max(0, appearance.contentHeight - appearance.height);
        let pos = matches.indexOf(index);
        if (pos >= 0)
            sectionsView.positionViewAtIndex(pos, ListView.Contain);
    }
    function clearSearch() {
        find.clear();
        find.visible = false;
    }
    function search() {
        find.visible = true;
        find.forceActiveFocus();
        find.selectAll();
    }
    function selectPage(index) {
        clearSearch();
        go(index);
    }
    onPageChanged: controls.select(visible ? page : -1)
    onVisibleChanged: controls.select(visible ? page : -1)
    Component.onCompleted: controls.select(visible ? page : -1)
    Connections {
        target: desk
        function onSettingsRequested(index) {
            root.visible = true;
            if (index >= 0)
                root.selectPage(index);
            else
                root.clearSearch();
        }
    }
    Shortcut {
        sequence: "Ctrl+F"
        enabled: root.visible && !desk.popup
        onActivated: root.search()
    }
    Shortcut {
        sequence: "Escape"
        enabled: root.visible && find.visible && !desk.popup
        onActivated: root.clearSearch()
    }
    component OptionRow: Rectangle {
        id: option
        required property string title
        required property string key
        required property var values
        required property var labels
        readonly property string choice: desk.prefs[key] || values[0]
        width: settings.width
        height: 56
        radius: 14
        color: root.card
        border.color: root.light ? "#10000000" : "transparent"
        Txt {
            x: 16
            height: parent.height
            width: track.x - 20
            text: option.title
        }
        Rectangle {
            id: track
            anchors.right: parent.right
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            width: Math.min(310, parent.width - 114)
            height: 36
            radius: 11
            color: root.light ? "#edf1f7" : "#0d1014"
            Row {
                anchors.centerIn: parent
                Repeater {
                    model: option.labels
                    delegate: Rectangle {
                        id: segment
                        required property string modelData
                        required property int index
                        readonly property bool chosen: option.choice === option.values[index]
                        width: Math.floor((track.width - 6) / option.values.length)
                        height: 30
                        radius: 8
                        color: chosen ? (root.light ? "white" : "#323a46") : hover.containsMouse ? "#228d99ae" : "transparent"
                        border.color: activeFocus ? root.accent : chosen ? Qt.alpha(root.accent, 0.65) : "transparent"
                        activeFocusOnTab: true
                        Accessible.role: Accessible.RadioButton
                        Accessible.name: option.title + ", " + modelData
                        Accessible.checked: chosen
                        Accessible.onPressAction: choose()
                        function choose() {
                            root.save(option.key, option.values[index]);
                        }
                        Keys.onSpacePressed: choose()
                        Keys.onReturnPressed: choose()
                        Txt {
                            anchors.centerIn: parent
                            text: segment.modelData
                            font.pixelSize: segment.width < 94 ? 12 : 13
                            font.weight: segment.chosen ? 600 : 450
                            color: segment.chosen ? root.fg : (root.light ? "#434d60" : "#c5cfdd")
                        }
                        MouseArea {
                            id: hover
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: segment.choose()
                        }
                    }
                }
            }
        }
    }
    SoftShadow {
        curve: 24
        spread: 19
        strength: root.light ? 0.14 : 0.30
        drop: 4
    }
    radius: 24
    color: light ? "#f2ffffff" : "#cf22262a"
    function save(k, v) {
        desk.save(k, v);
    }
    Rectangle {
        x: 4
        y: 4
        width: root.side
        height: parent.height - 8
        radius: 20
        color: root.bg
        ListView {
            id: sectionsView
            y: 50
            clip: true
            height: parent.height - 58
            x: 12
            width: parent.width - 24
            spacing: 6
            model: root.matches
            ScrollBar.vertical: ScrollBar {}
            Txt {
                visible: !sectionsView.count
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: "Ничего не найдено"
                font.pixelSize: 13
                y: 16
            }
            boundsBehavior: Flickable.StopAtBounds
            delegate: Rectangle {
                required property int modelData
                width: sectionsView.width
                height: 44
                radius: 13
                color: modelData === root.page ? root.accent : area.containsMouse ? "#23888890" : "transparent"
                Glyph {
                    x: 15
                    width: 18
                    anchors.verticalCenter: parent.verticalCenter
                    name: root.icons[modelData]
                    tint: modelData === root.page ? "white" : root.fg
                }
                Txt {
                    x: 46
                    height: parent.height
                    width: parent.width - 50
                    text: root.sections[modelData]
                    color: modelData === root.page ? "white" : root.fg
                }
                MouseArea {
                    id: area
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: root.go(modelData)
                }
            }
        }
    }
    Rectangle {
        id: right
        x: root.side + 8
        y: 4
        width: parent.width - x - 4
        height: parent.height - 8
        radius: 20
        color: root.bg
        Flickable {
            id: appearance
            visible: root.page === 5
            y: 54
            anchors.horizontalCenter: parent.horizontalCenter
            width: parent.width - 24
            height: parent.height - y
            clip: true
            ScrollBar.vertical: ScrollBar {}
            contentHeight: settings.height + 22
            boundsBehavior: Flickable.StopAtBounds
            Column {
                id: settings
                x: 12
                width: parent.width - 24
                spacing: 10
                Txt {
                    text: "Режим системы"
                    height: 36
                }
                Row {
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: Math.max(8, Math.min(40, parent.width - 386))
                    Repeater {
                        model: 2
                        Item {
                            required property int index
                            width: Math.min(192, (settings.width - 8) / 2)
                            height: 146
                            Rectangle {
                                width: parent.width
                                height: 120
                                radius: 16
                                color: "transparent"
                                border.width: 3
                                border.color: root.light === (index === 0) ? root.accent : "transparent"
                                Rectangle {
                                    anchors.fill: parent
                                    anchors.margins: 5
                                    radius: 12
                                    gradient: Gradient {
                                        GradientStop {
                                            position: 0
                                            color: index ? "#102644" : "#e4f0ff"
                                        }
                                        GradientStop {
                                            position: 1
                                            color: index ? "#050d1c" : "#82b6ff"
                                        }
                                    }
                                    Rectangle {
                                        anchors.fill: parent
                                        anchors.margins: 17
                                        radius: 9
                                        color: index ? "#0c121a" : "#d9e9ff"
                                        border.color: index ? "#667991" : "white"
                                        Rectangle {
                                            x: 4
                                            y: 4
                                            width: 29
                                            height: parent.height - 8
                                            radius: 6
                                            color: index ? "#050a10" : "white"
                                            border.color: index ? "#283442" : "white"
                                        }
                                        Rectangle {
                                            x: 37
                                            y: 4
                                            width: parent.width - 41
                                            height: parent.height - 8
                                            radius: 6
                                            color: index ? "#050a10" : "white"
                                            border.color: index ? "#283442" : "white"
                                        }
                                    }
                                }
                            }
                            Txt {
                                anchors.horizontalCenter: parent.horizontalCenter
                                y: 124
                                text: index ? "Тёмный" : "Светлый"
                                font.pixelSize: 14
                            }
                            MouseArea {
                                anchors.fill: parent
                                onClicked: root.save("light", index === 0)
                            }
                        }
                    }
                }
                Txt {
                    text: "Персонализация"
                    height: 32
                }
                OptionRow {
                    title: settings.width > 490 ? "Фон меню и панели" : "Фон меню"
                    key: "material"
                    values: ["satin", "glass", "solid"]
                    labels: ["Матовый", "Стекло", "Сплошной"]
                }
                OptionRow {
                    title: "Анимация"
                    key: "motion"
                    values: ["quiet", "lift", "off"]
                    labels: ["Плавно", "Сдвиг", "Выкл."]
                }
                Repeater {
                    model: ["Панель задач", "Ярлыки рабочего стола", "Акцентный цвет", "Секунды на часах"]
                    Rectangle {
                        required property int index
                        required property string modelData
                        width: settings.width
                        height: 56
                        radius: 14
                        color: hit.containsMouse && index !== 2 ? "#508599bf" : root.card
                        border.color: root.light ? "#08000000" : "transparent"
                        SoftShadow {
                            visible: root.light
                            curve: 14
                            spread: 7
                            drop: 2
                            strength: 0.11
                        }
                        Glyph {
                            visible: index !== 2
                            x: 16
                            anchors.verticalCenter: parent.verticalCenter
                            name: index === 3 ? "clock" : index ? "user-desktop" : "view-bottom"
                            width: 20
                            tint: root.fg
                        }
                        Txt {
                            x: index === 2 ? 16 : 47
                            height: 56
                            text: modelData
                            width: parent.width - (index === 2 ? palette.width + 27 : 100)
                        }
                        Txt {
                            visible: index !== 2
                            anchors.right: parent.right
                            anchors.rightMargin: 18
                            height: 56
                            font.pixelSize: 14
                            text: index === 0 ? (desk.prefs.flush ? "Без отступа" : "С отступом") : index === 3 ? (desk.prefs.seconds ? "Вкл." : "Выкл.") : (desk.prefs.icons === false ? "Выкл." : "Вкл.")
                        }
                        MouseArea {
                            id: hit
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: if (index === 0)
                                root.save("flush", !desk.prefs.flush)
                            else if (index === 1)
                                root.save("icons", desk.prefs.icons === false)
                            else if (index === 3)
                                root.save("seconds", !desk.prefs.seconds)
                        }
                        Row {
                            id: palette
                            visible: index === 2
                            anchors.right: parent.right
                            anchors.rightMargin: 16
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 12
                            Repeater {
                                model: ["#ef413c", "#ff970c", "#ffd016", "#22bc54", "#0085ff", "#ae5cea", "#4a80ff"]
                                Rectangle {
                                    required property string modelData
                                    width: Math.min(30, (settings.width - 240) / 7)
                                    height: width
                                    radius: 20
                                    color: modelData
                                    border.color: "#30000000"
                                    border.width: 2
                                    Txt {
                                        anchors.centerIn: parent
                                        text: root.accent.toString() === parent.modelData ? "✓" : ""
                                        color: "white"
                                        font.bold: true
                                    }
                                    MouseArea {
                                        anchors.fill: parent
                                        onClicked: root.save("accent", parent.modelData)
                                    }
                                }
                            }
                        }
                    }
                }
                Rectangle {
                    width: settings.width
                    height: 76
                    radius: 14
                    color: root.card
                    border.color: root.light ? "#10000000" : "transparent"
                    Image {
                        id: wallpaper
                        x: 12
                        y: 13
                        width: 80
                        height: 50
                        fillMode: Image.PreserveAspectCrop
                        clip: true
                        source: desk.prefs.wallpaper || (root.light ? "LunariaDay.png" : "LunariaNight.png")
                        sourceSize: Qt.size(200, 120)
                        asynchronous: true
                        autoTransform: true
                    }
                    Txt {
                        x: 106
                        height: parent.height
                        text: "Обои"
                    }
                    Row {
                        spacing: 6
                        anchors.right: parent.right
                        anchors.rightMargin: 12
                        anchors.verticalCenter: parent.verticalCenter
                        Tap {
                            visible: !!desk.prefs.wallpaper
                            label: "Сбросить"
                            width: 85
                            size: 13
                            onHit: {
                                wallError.text = "";
                                desk.save("wallpaper", "");
                            }
                        }
                        Tap {
                            label: "Выбрать…"
                            width: 102
                            size: 13
                            base: "#2884a8d7"
                            onHit: wallError.text = desk.chooseBackground()
                        }
                    }
                }
                Txt {
                    id: wallError
                    width: parent.width
                    visible: !!text
                    color: "#e77260"
                    font.pixelSize: 13
                }
            }
        }
        Loader {
            active: root.page !== 5
            y: 54
            anchors.horizontalCenter: parent.horizontalCenter
            width: parent.width - 24
            height: parent.height - y
            sourceComponent: SettingsDetails {
                pane: root
            }
        }
    }
    DragBar {
        enabled: !root.sample
    }
    Txt {
        visible: !find.visible
        x: 4
        width: root.side
        height: 56
        horizontalAlignment: Text.AlignHCenter
        text: "Настройки"
        font.pixelSize: 20
    }
    Txt {
        x: right.x + Math.min(115, Math.max(14, right.width - 330))
        width: right.x + right.width - x - 126
        height: 56
        horizontalAlignment: Text.AlignHCenter
        text: root.sections[root.page]
        font.pixelSize: right.width < 500 ? 17 : 20
    }
    Tap {
        x: 8
        y: 9
        glyph: "edit-find"
        iconSize: 22
        hint: capture ? "" : "Поиск  ·  Ctrl+F"
        onHit: find.visible ? root.clearSearch() : root.search()
    }
    Tap {
        id: more
        x: root.side - 36
        y: 9
        glyph: "application-menu"
        iconSize: 22
        hint: capture ? "" : "Быстрые переходы"
        onHit: links.open()
        Popup {
            id: links
            x: parent.width - width
            y: 40
            padding: 6
            background: Rectangle {
                color: root.card
                radius: 14
                border.color: "#40888888"
            }
            contentItem: Column {
                Repeater {
                    model: [5, 8, 10]
                    Tap {
                        required property int modelData
                        label: root.sections[modelData]
                        width: 170
                        height: 38
                        radius: 10
                        onHit: {
                            links.close();
                            root.selectPage(modelData);
                        }
                    }
                }
            }
        }
    }
    TextField {
        id: find
        visible: false
        x: 45
        y: 9
        width: root.side - 82
        height: 35
        placeholderText: "Найти"
        color: root.fg
        placeholderTextColor: root.light ? "#586476" : "#afb8c6"
        font.pixelSize: 14
        background: Rectangle {
            radius: 10
            color: root.card
            border.color: find.activeFocus ? root.accent : "#40888888"
        }
        onTextEdited: if (root.matches.length)
            root.go(root.matches[0])
        onAccepted: if (root.matches.length)
            root.selectPage(root.matches[0])
    }
    WinButtons {
        anchors.right: parent.right
        anchors.rightMargin: 10
        y: 10
        sample: root.sample
        onDismiss: root.visible = false
    }
}
