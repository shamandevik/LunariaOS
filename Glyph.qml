import QtQuick

Image {
    property string name: ""
    property color tint: "transparent"
    width: 18
    height: width
    sourceSize.width: Math.max(1, width * 2)
    source: name ? "image://icon/" + name + (tint.a > 0 ? "~" + tint.toString().slice(-6) : "") : ""
    fillMode: Image.PreserveAspectFit
    smooth: true
    mipmap: true
}
