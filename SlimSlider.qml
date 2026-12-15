import QtQuick
import QtQuick.Controls.Basic

Slider {
    id: s
    property color tone: desk.prefs.accent || "#4185ff"
    property color trackColor: desk.prefs.light ? "#26090708" : "#4dffffff"
    leftPadding: 8
    rightPadding: 8
    background: Rectangle {
        x: s.leftPadding
        y: (s.height - height) / 2
        width: s.availableWidth
        height: 5
        radius: 3
        color: s.trackColor
        Rectangle {
            width: parent.width * s.visualPosition
            height: 5
            radius: 3
            color: s.tone
        }
    }
    handle: Rectangle {
        x: s.leftPadding + (s.availableWidth - width) * s.visualPosition
        y: (s.height - height) / 2
        width: s.pressed ? 18 : 15
        height: width
        radius: 10
        color: s.tone
        border.width: 2
        border.color: "white"
        SoftShadow {
            spread: 4
            strength: .14
            drop: 1
            curve: 8
        }
    }
}
