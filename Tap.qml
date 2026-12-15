import QtQuick
import QtQuick.Controls.Basic

Rectangle {
    id: r
    property string label: ""
    property string glyph: ""
    property string hint: ""
    property color fg: desk.prefs.light ? "#15191e" : "white"
    property color base: "transparent"
    property int size: 15
    property int iconSize: 18
    property bool strong: false
    signal hit
    width: 38
    height: 34
    radius: height / 2
    color: ma.pressed ? "#60779bd9" : ma.containsMouse ? (desk.prefs.light ? "#307a9acc" : "#39b7cffa") : base
    Glyph {
        visible: !!r.glyph
        anchors.centerIn: parent
        name: r.glyph
        width: r.iconSize
        tint: r.fg
    }
    Txt {
        anchors.centerIn: parent
        text: r.label
        font.pixelSize: r.size
        color: r.fg
        font.weight: r.strong ? 600 : 450
    }
    MouseArea {
        id: ma
        anchors.fill: parent
        hoverEnabled: true
        onClicked: r.hit()
    }
    ToolTip.visible: ma.containsMouse && hint !== ""
    ToolTip.text: hint
    ToolTip.delay: 550
}
