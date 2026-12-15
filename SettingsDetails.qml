import QtQuick
import QtQuick.Controls.Basic

Flickable {
    id: view
    required property var pane
    readonly property int page: pane.page
    readonly property var info: controls.data
    readonly property color secondary: pane.light ? "#536073" : "#abb5c4"
    readonly property bool preview: appMode === "preview" || capture
    readonly property int inner: width - 24
    readonly property string device: info.device || ""
    readonly property var batteryStates: ({
            "Charging": "Идёт зарядка",
            "Discharging": "От батареи",
            "Full": "Заряжено",
            "Not charging": "От сети"
        })
    readonly property var profileNames: ({
            "performance": "Производительность",
            "balanced": "Баланс",
            "power-saver": "Экономия энергии"
        })
    readonly property var apps: desk.apps.filter(a => !a.id.includes("."))
    Pins {
        id: pins
    }
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    contentHeight: stack.height + 22
    ScrollBar.vertical: ScrollBar {}
    onPageChanged: contentY = 0

    component Heading: Txt {
        width: view.inner
        height: 34
        font.weight: 600
        font.pixelSize: 15
        topPadding: 6
    }
    component Line: Rectangle {
        id: line
        property string title
        property string detail: ""
        property string symbol: ""
        property string note: ""
        property bool checkable: false
        property bool checked: false
        property string module: ""
        property bool actionable: checkable || module !== ""
        property bool linked: module !== ""
        property bool available: true
        signal activated
        onActivated: if (module)
            controls.module(module)
        width: view.inner
        height: note ? 68 : 54
        radius: 14
        color: hit.containsMouse && actionable && available ? (pane.light ? "#e6edf9" : "#242a34") : pane.card
        border.color: pane.light ? "#0e000000" : "#06ffffff"
        activeFocusOnTab: actionable && available
        Accessible.role: checkable ? Accessible.CheckBox : actionable ? Accessible.Button : Accessible.StaticText
        Accessible.name: title + (detail ? ", " + detail : "") + (note ? ", " + note : "")
        Accessible.checked: checked
        Accessible.onPressAction: if (actionable && available)
            activated()
        Keys.onSpacePressed: if (actionable && available)
            activated()
        Keys.onReturnPressed: if (actionable && available)
            activated()
        Glyph {
            visible: !!line.symbol
            name: line.symbol
            x: 16
            anchors.verticalCenter: parent.verticalCenter
            width: 26
        }
        Column {
            x: line.symbol ? 54 : 16
            anchors.verticalCenter: parent.verticalCenter
            width: end.x - x - 10
            spacing: 4
            Txt {
                text: line.title
                width: parent.width
                color: line.available ? pane.fg : view.secondary
                font.pixelSize: 15
            }
            Txt {
                visible: !!line.note
                text: line.note
                width: parent.width
                color: view.secondary
                font.pixelSize: 12
            }
        }
        Row {
            id: end
            anchors.right: parent.right
            anchors.rightMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            spacing: 10
            Txt {
                height: 24
                visible: !!line.detail
                text: line.detail
                horizontalAlignment: Text.AlignRight
                width: Math.min(implicitWidth, line.width * .57)
                font.pixelSize: 14
                color: view.secondary
            }
            Txt {
                height: 24
                visible: line.linked
                text: "›"
                font.pixelSize: 25
                color: view.secondary
            }
            Rectangle {
                visible: line.checkable
                width: 42
                height: 24
                radius: 12
                color: line.checked ? pane.accent : pane.light ? "#bec8d5" : "#434953"
                opacity: line.available ? 1 : .48
                Rectangle {
                    x: line.checked ? 21 : 3
                    y: 3
                    width: 18
                    height: 18
                    radius: 9
                    color: "white"
                }
            }
        }
        MouseArea {
            id: hit
            anchors.fill: parent
            enabled: line.actionable && line.available
            hoverEnabled: true
            onClicked: line.activated()
        }
        Rectangle {
            visible: line.activeFocus
            anchors.fill: parent
            radius: 14
            color: "transparent"
            border.color: pane.accent
        }
    }
    component Level: Rectangle {
        id: level
        property string title
        property int amount: 0
        property int minimum: 0
        property int maximum: 100
        property int step: 1
        property string unit: "%"
        property bool available: true
        signal chosen(int amount)
        width: view.inner
        height: 80
        radius: 14
        color: pane.card
        border.color: pane.light ? "#0e000000" : "#06ffffff"
        Txt {
            x: 16
            y: 12
            text: level.title
            font.pixelSize: 15
        }
        Txt {
            anchors.right: parent.right
            anchors.rightMargin: 16
            y: 12
            text: level.available ? Math.round(slider.value) + level.unit : "Недоступно"
            font.pixelSize: 14
            color: view.secondary
        }
        SlimSlider {
            id: slider
            x: 9
            y: 34
            height: 42
            width: parent.width - 18
            enabled: level.available
            opacity: enabled ? 1 : .4
            from: level.minimum
            to: level.maximum
            stepSize: level.step
            snapMode: Slider.SnapAlways
            Accessible.name: level.title
            value: level.amount
            property bool changedByUser: false
            onMoved: {
                changedByUser = true;
                if (!pressed)
                    commit();
            }
            onPressedChanged: if (!pressed && changedByUser)
                commit()
            function commit() {
                changedByUser = false;
                level.chosen(Math.round(value));
                value = Qt.binding(() => level.amount);
            }
        }
    }
    Column {
        id: stack
        x: 12
        width: view.inner
        spacing: 10
        Rectangle {
            width: parent.width
            height: 86
            radius: 16
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop {
                    position: 0
                    color: Qt.tint(pane.card, Qt.alpha(pane.accent, pane.light ? .16 : .26))
                }
                GradientStop {
                    position: 1
                    color: pane.card
                }
            }
            Rectangle {
                x: 16
                y: 19
                width: 48
                height: 48
                radius: 15
                color: pane.accent
                Glyph {
                    anchors.centerIn: parent
                    width: 27
                    tint: "white"
                    name: view.page === 10 ? ":moon" : pane.icons[view.page]
                }
            }
            Column {
                x: 80
                width: parent.width - 94
                anchors.verticalCenter: parent.verticalCenter
                spacing: 5
                Txt {
                    width: parent.width
                    font.pixelSize: 18
                    font.weight: 600
                    text: [view.device ? "Подключено" : "Нет активного подключения", info.bluetooth === undefined ? "Bluetooth" : info.bluetooth ? "Bluetooth включён" : "Bluetooth выключен", Screen.name || "Основной экран", "Звук и микрофон", info.battery !== undefined ? "Заряд " + info.battery + "%" : "Питание", "", "Приложения Lunaria", desk.prefs.quiet ? "Не беспокоить" : "Уведомления включены", "Клавиатура и раскладки", "Указатель и прокрутка", "Lunaria"][view.page] || ""
                }
                Txt {
                    width: parent.width
                    font.pixelSize: 13
                    color: view.secondary
                    text: [view.device || "Проверьте кабель или Wi-Fi", info.paired !== undefined ? "Сопряжённых устройств — " + info.paired : "Подключение и сопряжение устройств", Screen.width + " × " + Screen.height + "  ·  " + Math.round(Screen.pixelDensity * 25.4) + " точек/дюйм", "Устройства по умолчанию", view.batteryStates[info.charge] || "Управление энергопотреблением", "", "Закрепление на панели задач и настройки запуска", desk.prefs.quiet ? "Сообщения остаются в центре уведомлений" : "Показ сообщений и длительность баннеров", "Сочетания клавиш рабочего стола", "Поведение рабочего стола и панели задач", (info.os || "Linux") + "  ·  " + (capture ? "Предпросмотр" : Qt.platform.pluginName) + "  ·  Qt " + (info.qt || "")][view.page] || ""
                }
            }
        }
        Rectangle {
            visible: !!controls.error
            width: parent.width
            height: 54
            radius: 12
            color: "#24ef8054"
            Txt {
                x: 14
                width: parent.width - 56
                height: parent.height
                wrapMode: Text.Wrap
                text: controls.error
                font.pixelSize: 13
            }
            Tap {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                label: "×"
                onHit: controls.dismiss()
            }
        }
        Column {
            visible: view.page === 0
            spacing: 10
            Line {
                title: "Wi-Fi"
                checkable: true
                checked: !!info.wifi
                available: info.wifi !== undefined && !info.wifiBusy
                note: available ? "Беспроводная связь" : "Управление Wi-Fi недоступно"
                onActivated: controls.apply("wifi", !checked)
            }
            Heading {
                text: "Подключения"
            }
            Line {
                title: "Сетевые подключения"
                note: "Проводная сеть, Wi-Fi и VPN"
                module: "kcm_networkmanagement"
            }
            Line {
                title: "Прокси-сервер"
                module: "kcm_proxy"
            }
            Line {
                title: "Сетевые интерфейсы"
                module: "kcm_network"
            }
        }
        Column {
            visible: view.page === 1
            spacing: 10
            Line {
                title: "Bluetooth"
                checkable: true
                checked: !!info.bluetooth
                available: info.bluetooth !== undefined && !info.bluetoothBusy
                note: available ? "Беспроводные устройства" : "Адаптер недоступен"
                onActivated: controls.apply("bluetooth", !checked)
            }
            Heading {
                text: "Устройства"
            }
            Line {
                title: "Подключить устройство"
                note: "Поиск, сопряжение и список подключений"
                module: "kcm_bluetooth"
            }
        }
        Column {
            visible: view.page === 2
            spacing: 10
            Level {
                title: "Яркость экрана"
                minimum: 5
                available: info.brightness !== undefined && !view.preview
                amount: info.brightness || 0
                onChosen: amount => controls.apply("brightness", amount)
            }
            Line {
                title: "Масштаб интерфейса"
                detail: Math.round(Screen.devicePixelRatio * 100) + "%"
                module: "kcm_kscreen"
            }
            Line {
                title: "Разрешение и расположение"
                module: "kcm_kscreen"
            }
            Line {
                title: "Ночной цвет"
                note: "Температура экрана и расписание"
                module: "kcm_nightlight"
            }
        }
        Column {
            visible: view.page === 3
            spacing: 10
            Level {
                title: "Громкость"
                available: !!info.sound
                amount: info.sound?.volume || 0
                onChosen: amount => controls.apply("sound", amount)
            }
            Line {
                title: "Выключить звук"
                available: !!info.sound && !info.soundBusy
                checkable: true
                checked: !!info.sound?.mute
                onActivated: controls.apply("sound", !checked)
            }
            Level {
                title: "Чувствительность микрофона"
                available: !!info.mic
                amount: info.mic?.volume || 0
                onChosen: amount => controls.apply("mic", amount)
            }
            Line {
                title: "Выключить микрофон"
                available: !!info.mic && !info.micBusy
                checkable: true
                checked: !!info.mic?.mute
                onActivated: controls.apply("mic", !checked)
            }
            Line {
                title: "Устройства и громкость приложений"
                module: "kcm_pulseaudio"
            }
        }
        Column {
            visible: view.page === 4
            spacing: 10
            Heading {
                visible: !!info.profiles?.length
                text: "Режим питания"
            }
            Repeater {
                model: info.profiles || []
                Line {
                    required property string modelData
                    title: view.profileNames[modelData] || modelData
                    detail: info.profile === modelData ? "✓" : ""
                    actionable: true
                    available: !info.profileBusy
                    onActivated: controls.apply("profile", modelData)
                }
            }
            Line {
                title: "Энергосбережение"
                note: "Спящий режим, экран и кнопка питания"
                module: "kcm_powerdevilprofilesconfig"
            }
            Line {
                title: "Статистика энергопотребления"
                module: "kcm_energyinfo"
            }
        }
        Column {
            visible: view.page === 6
            spacing: 10
            Line {
                title: "Приложения по умолчанию"
                module: "kcm_componentchooser"
            }
            Line {
                title: "Автозапуск"
                module: "kcm_autostart"
            }
            Heading {
                text: "Закрепить на панели задач"
            }
            Repeater {
                model: view.apps
                Line {
                    required property var modelData
                    title: modelData.name
                    symbol: modelData.icon
                    checkable: true
                    checked: pins.entries.includes("applications:local.lunaria." + modelData.id + ".desktop")
                    onActivated: pins.toggle(modelData.id)
                }
            }
        }
        Column {
            visible: view.page === 7
            spacing: 10
            Line {
                title: "Не беспокоить"
                checkable: true
                checked: !!desk.prefs.quiet
                onActivated: desk.save("quiet", !checked)
            }
            Line {
                title: "Всплывающие баннеры"
                note: "История доступна по нажатию на колокольчик"
                checkable: true
                checked: desk.prefs.toasts !== false
                available: !desk.prefs.quiet
                onActivated: desk.save("toasts", !checked)
            }
            Level {
                title: "Время показа"
                amount: Number(desk.prefs.timeout || 5)
                minimum: 2
                maximum: 15
                unit: " с"
                available: desk.prefs.toasts !== false && !desk.prefs.quiet
                onChosen: amount => desk.save("timeout", amount)
            }
            Line {
                title: "Звуки событий"
                module: "kcm_soundtheme"
            }
        }
        Column {
            visible: view.page === 8
            spacing: 10
            Line {
                title: "Раскладки и повтор клавиш"
                module: "kcm_keyboard"
            }
            Line {
                title: "Настроить сочетания клавиш"
                module: "kcm_keys"
            }
            Heading {
                text: "В сеансе Lunaria по умолчанию"
            }
            Repeater {
                model: [["Пуск и поиск", "Meta + Пробел"], ["Настройки", "Meta + I"], ["Файлы", "Meta + E"], ["Терминал", "Meta + Enter"], ["Диалог выхода", "Meta + Shift + Q"]]
                Line {
                    required property var modelData
                    title: modelData[0]
                    detail: modelData[1]
                }
            }
        }
        Column {
            visible: view.page === 9
            spacing: 10
            Line {
                title: "Открывать ярлыки одним нажатием"
                checkable: true
                checked: !!desk.prefs.singleClick
                onActivated: desk.save("singleClick", !checked)
            }
            Line {
                title: "Подсказки на панели задач"
                note: "Показывать окна при наведении"
                checkable: true
                checked: desk.prefs.hints !== false
                onActivated: desk.save("hints", !checked)
            }
            Level {
                title: "Шаг громкости при прокрутке"
                minimum: 1
                maximum: 10
                amount: Number(desk.prefs.volumeStep || 5)
                onChosen: amount => desk.save("volumeStep", amount)
            }
            Line {
                title: "Скорость указателя и кнопки"
                module: "kcm_mouse"
            }
            Line {
                title: "Сенсорная панель"
                module: "kcm_touchpad"
            }
        }
        Column {
            visible: view.page === 10
            spacing: 10
            Line {
                title: "Процессор"
                note: info.cpu || info.arch || ""
                module: "kcm_cpu"
            }
            Line {
                title: "Оперативная память"
                detail: info.memory || "—"
                module: "kcm_memory"
            }
            Line {
                title: "Свободно в домашнем разделе"
                detail: info.free || "—"
            }
            Line {
                title: "Ядро Linux"
                detail: info.kernel || "—"
            }
            Line {
                title: "Сведения о системе"
                module: "kcm_about-distro"
            }
        }
    }
}
