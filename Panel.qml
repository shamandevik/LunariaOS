import QtQuick

Item {
    id: bar
    property Item sampleWindow: null
    property var dataNow: new Date()
    Timer {
        interval: 1000
        running: true
        repeat: true
        onTriggered: bar.dataNow = new Date()
    }
    Rectangle {
        id: backdrop
        objectName: "barBackground"
        readonly property string finish: desk.prefs.material || "satin"
        anchors {
            left: parent.left
            right: parent.right
            bottom: parent.bottom
            margins: desk.prefs.flush ? 0 : 10
        }
        height: 54
        radius: desk.prefs.flush ? 0 : 16
        readonly property bool light: !!desk.prefs.light
        readonly property bool satin: finish === "satin"
        readonly property bool glass: finish === "glass" && blurAvailable
        readonly property color ink: glass ? Qt.rgba(.026, .06, .094, .84) : light ? "#293747" : "#09151f"
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop {
                position: 0
                color: backdrop.satin ? (backdrop.light ? "#32445b" : "#0d3043") : backdrop.ink
            }
            GradientStop {
                position: .17
                color: backdrop.ink
            }
            GradientStop {
                position: .34
                color: backdrop.ink
            }
            GradientStop {
                position: .55
                color: backdrop.satin ? (backdrop.light ? "#3b4d60" : "#193845") : backdrop.ink
            }
            GradientStop {
                position: 1
                color: backdrop.satin ? (backdrop.light ? "#263442" : "#062232") : backdrop.ink
            }
        }
        border.width: 1
        border.color: "#38ffffff"
        Rectangle {
            x: 5
            y: 5
            width: 43
            height: 44
            radius: 10
            color: moon.pressed ? "#38ffffff" : desk.popup === "menu" ? "#1cffffff" : moon.containsMouse ? "#1effffff" : "transparent"
            Behavior on color {
                enabled: desk.prefs.motion !== "off"
                ColorAnimation {
                    duration: 75
                }
            }
            Rectangle {
                visible: desk.popup === "menu"
                height: 3
                width: 19
                radius: 2
                anchors.horizontalCenter: parent.horizontalCenter
                y: 44
                color: desk.prefs.accent || "#86baff"
            }
            Glyph {
                anchors.centerIn: parent
                width: 32
                name: ":moon"
                tint: "white"
            }
            MouseArea {
                id: moon
                anchors.fill: parent
                hoverEnabled: true
                onClicked: desk.toggle("menu")
            }
        }
        Rectangle {
            x: 50
            y: 20
            width: 2
            height: 14
            color: "#ceffffff"
        }
        TaskStrip {
            sampleWindow: bar.sampleWindow
            x: 56
            y: 1
            width: Math.max(0, sys.x - 63)
            height: 52
            iconSize: 32
        }
        Row {
            id: sys
            anchors.right: parent.right
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            spacing: 10
            Rectangle {
                visible: playback.remoteTitle !== "" && bar.width > 1080
                width: 180
                height: 26
                y: 5
                radius: 14
                color: "#39000000"
                border.color: "#72ffffff"
                Glyph {
                    x: 7
                    y: 5
                    width: 16
                    name: ":music"
                }
                Txt {
                    x: 29
                    width: 142
                    height: 26
                    color: "white"
                    text: playback.remoteTitle
                    font.pixelSize: 11
                    font.weight: 550
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        desk.closeMenu();
                        playback.send("play-pause");
                    }
                }
            }
            Repeater {
                model: tray.icons.slice(0, 5)
                Rectangle {
                    required property var modelData
                    width: 23
                    height: 32
                    color: "transparent"
                    Glyph {
                        anchors.centerIn: parent
                        width: 18
                        name: modelData.icon
                    }
                    MouseArea {
                        anchors.fill: parent
                        acceptedButtons: Qt.LeftButton | Qt.RightButton
                        onClicked: mouse => {
                            desk.closeMenu();
                            tray.click(modelData.id, mouse.button === Qt.RightButton);
                        }
                    }
                }
            }
            Rectangle {
                radius: 15
                height: 28
                y: 4
                width: states.width + 24
                color: desk.popup === "quick" ? "#48ffffff" : quick.containsMouse ? "#38ffffff" : "#20ffffff"
                border.color: "#69ffffff"
                Row {
                    id: states
                    spacing: 8
                    anchors.centerIn: parent
                    Glyph {
                        name: desk.status.net === "wired" ? "network-wired" : desk.status.net === "wifi" ? "network-wireless" : "network-wired-disconnected"
                        width: 16
                        tint: "white"
                    }
                    Glyph {
                        name: desk.status.mute ? "audio-volume-muted" : "audio-volume-high"
                        width: 16
                        tint: "white"
                    }
                    Glyph {
                        visible: desk.status.battery !== undefined
                        name: "battery-full"
                        width: 16
                        tint: "white"
                    }
                    Txt {
                        visible: desk.status.battery !== undefined
                        text: (desk.status.battery || 0) + "%"
                        font.pixelSize: 12
                        color: "white"
                    }
                }
                MouseArea {
                    id: quick
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: desk.toggle("quick")
                    onWheel: event => desk.volume((desk.status.volume || 0) + (event.angleDelta.y > 0 ? 1 : -1) * Number(desk.prefs.volumeStep || 5))
                }
            }
            Tap {
                width: 112
                height: 36
                fg: "white"
                size: 13
                strong: true
                base: desk.popup === "calendar" ? "#23ffffff" : "transparent"
                label: Qt.locale("ru_RU").toString(bar.dataNow, desk.prefs.seconds ? "ddd d hh:mm:ss" : "ddd d hh:mm")
                onHit: desk.toggle("calendar")
            }
            Tap {
                width: 32
                height: 36
                fg: "white"
                base: desk.popup === "notifications" ? "#23ffffff" : "transparent"
                glyph: desk.messages.length ? "" : "notifications"
                label: desk.messages.length ? String(desk.messages.length) : ""
                onHit: desk.toggle("notifications")
            }
        }
    }
}
