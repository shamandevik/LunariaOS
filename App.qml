import QtQuick

Item {
    id: app
    Window.onWindowChanged: if (app.Window.window)
        app.Window.window.title = ({
                "notes": "Заметки",
                "music": "Музыка",
                "settings": "Настройки",
                "clock": "Часы",
                "calc": "Калькулятор",
                "photos": "Фото"
            })[appMode] + " — Lunaria"
    Loader {
        anchors.fill: parent
        source: ({
                "settings": "SettingsPane",
                "notes": "Notes",
                "music": "Music",
                "calc": "Calc",
                "photos": "Photos",
                "clock": "Clock"
            })[appMode] + ".qml"
    }
    Repeater {
        model: [Qt.LeftEdge, Qt.TopEdge, Qt.RightEdge, Qt.BottomEdge, Qt.TopEdge | Qt.LeftEdge, Qt.TopEdge | Qt.RightEdge, Qt.BottomEdge | Qt.LeftEdge, Qt.BottomEdge | Qt.RightEdge]
        MouseArea {
            required property int modelData
            property bool horiz: modelData & (Qt.LeftEdge | Qt.RightEdge)
            property bool vert: modelData & (Qt.TopEdge | Qt.BottomEdge)
            width: horiz ? (vert ? 12 : 5) : parent.width
            height: vert ? (horiz ? 12 : 5) : parent.height
            x: modelData & Qt.RightEdge ? parent.width - width : 0
            y: modelData & Qt.BottomEdge ? parent.height - height : 0
            cursorShape: horiz && vert ? (modelData == 3 || modelData == 12 ? Qt.SizeFDiagCursor : Qt.SizeBDiagCursor) : horiz ? Qt.SizeHorCursor : Qt.SizeVerCursor
            onPressed: app.Window.window.startSystemResize(modelData)
        }
    }
}
