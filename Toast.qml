import QtQuick

Item {
    Rectangle {
        anchors.fill: parent
        anchors.margins: 10
        color: !!desk.prefs.light ? "#344052" : "#101924"
        radius: 16
        border.color: "#55ffffff"
        property var msg: desk.messages[0] || {}
        Txt {
            x: 14
            y: 11
            width: parent.width - 65
            color: "white"
            font.weight: 600
            text: parent.msg.title || ""
        }
        Txt {
            x: 14
            y: 34
            width: parent.width - 28
            color: "white"
            font.pixelSize: 13
            text: parent.msg.body || ""
        }
        Txt {
            anchors.right: parent.right
            anchors.rightMargin: 15
            y: 12
            color: "#ccffffff"
            font.pixelSize: 12
            text: parent.msg.time || ""
        }
        MouseArea {
            anchors.fill: parent
            onClicked: desk.toggle("notifications")
        }
    }
}
