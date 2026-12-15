import QtQuick

Rectangle {
    id: c
    property bool embedded: false
    property string url: ""
    property bool large: false
    clip: true
    radius: large ? 16 : 6
    gradient: Gradient {
        GradientStop {
            position: 0
            color: "#563981"
        }
        GradientStop {
            position: 1
            color: "#231439"
        }
    }
    Glyph {
        anchors.centerIn: parent
        name: ":music"
        width: parent.width * .60
    }
    Image {
        anchors.fill: parent
        source: c.embedded ? "image://cover/" + encodeURIComponent(c.url) : ""
        sourceSize: Qt.size(c.large ? 460 : 110, c.large ? 460 : 110)
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
    }
}
