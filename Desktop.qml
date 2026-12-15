import QtQuick

Item {
    Image {
        anchors.fill: parent
        source: desk.prefs.light ? "LunariaDay.png" : "LunariaNight.png"
        fillMode: Image.PreserveAspectCrop
    }
    Image {
        anchors.fill: parent
        source: desk.prefs.wallpaper || ""
        sourceSize: Qt.size(Math.max(1, width * Screen.devicePixelRatio), Math.max(1, height * Screen.devicePixelRatio))
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        autoTransform: true
        visible: status === Image.Ready
    }
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.RightButton | Qt.LeftButton
        onClicked: mouse => {
            if (mouse.button === Qt.RightButton)
                desk.launch("settings");
            else
                desk.closeMenu();
        }
    }
    Column {
        x: 13
        y: 13
        spacing: 36
        visible: desk.prefs.icons !== false
        Repeater {
            model: [["trash", "Корзина"], ["notes", "Заметки"], ["terminal", "Терминал"]]
            Rectangle {
                required property var modelData
                width: 98
                height: 105
                radius: 10
                color: hov.containsMouse ? "#22ffffff" : "transparent"
                Glyph {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 11
                    width: 49
                    name: ":" + modelData[0]
                }
                Txt {
                    y: 75
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: modelData[1]
                    font.pixelSize: 13
                    font.weight: 550
                    color: "white"
                    style: Text.Outline
                    styleColor: "#a437445c"
                }
                MouseArea {
                    id: hov
                    hoverEnabled: true
                    anchors.fill: parent
                    onClicked: if (desk.prefs.singleClick)
                        desk.launch(modelData[0])
                    onDoubleClicked: if (!desk.prefs.singleClick)
                        desk.launch(modelData[0])
                }
            }
        }
    }
}
