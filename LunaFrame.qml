import QtQuick

Rectangle {
    id: f
    property bool light: !!desk.prefs.light
    property color bg: light ? "#f5f8fb" : "#0c0e10"
    property color fg: light ? "#15171a" : "white"
    property color card: light ? "white" : "#1c1e22"
    property color accent: desk.prefs.accent || "#4a80ff"
    property real side: 0
    property string title: ""
    radius: 24
    color: light ? "#e8ebee" : "#282a2d"
    Rectangle {
        x: 4
        y: 4
        width: f.side
        height: parent.height - 8
        radius: 20
        visible: f.side > 0
        color: f.bg
    }
    Rectangle {
        x: f.side + (f.side ? 8 : 4)
        y: 4
        width: parent.width - x - 4
        height: parent.height - 8
        radius: 20
        color: f.bg
    }
    DragBar {}
    Txt {
        height: 52
        width: f.side || (parent.width < 400 ? parent.width - 116 : parent.width)
        horizontalAlignment: Text.AlignHCenter
        text: f.title
        font.pixelSize: 18
        font.weight: 560
    }
    WinButtons {
        z: 15
        anchors.right: parent.right
        anchors.rightMargin: 10
        y: 10
    }
}
