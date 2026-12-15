import QtQuick

MouseArea {
    height: 50
    width: parent.width
    onPressed: Window.window.startSystemMove()
}
