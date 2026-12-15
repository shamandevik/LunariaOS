import QtQuick

Item {
    id: shadow
    property real curve: 16
    property real spread: 9
    property real strength: desk.prefs.light ? 0.13 : 0.32
    property real drop: 3
    anchors.fill: parent
    z: -1
    Repeater {
        model: 10
        Rectangle {
            required property int index
            anchors.fill: parent
            anchors.margins: -(index + 1) * shadow.spread / 10
            anchors.topMargin: anchors.margins + shadow.drop
            anchors.bottomMargin: anchors.margins - shadow.drop
            color: "black"
            radius: shadow.curve - anchors.margins
            opacity: shadow.strength * (.22 - .02 * index)
        }
    }
}
