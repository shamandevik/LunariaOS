import QtQuick

LunaFrame {
    id: c
    title: "Часы"
    property date now: new Date()
    property double startTime: 0
    property double saved: 0
    Timer {
        interval: c.startTime ? 80 : 500
        repeat: true
        running: true
        onTriggered: c.now = new Date()
    }
    Txt {
        anchors.horizontalCenter: parent.horizontalCenter
        y: parent.height * .2
        font.pixelSize: 54
        font.weight: 550
        text: Qt.formatTime(c.now, "hh:mm:ss")
    }
    Txt {
        anchors.horizontalCenter: parent.horizontalCenter
        y: parent.height * .2 + 79
        text: Qt.locale("ru_RU").toString(c.now, "dddd, d MMMM yyyy")
    }
    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        width: parent.width - 44
        y: parent.height - 160
        height: 138
        radius: 20
        color: c.card
        property double t: c.saved + (c.startTime ? Math.max(0, c.now.getTime() - c.startTime) : 0)
        Txt {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 18
            font.pixelSize: 26
            text: Math.floor(parent.t / 60000) + ":" + String(Math.floor(parent.t / 1000) % 60).padStart(2, "0") + "." + Math.floor(parent.t / 100) % 10
        }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 75
            spacing: 12
            Tap {
                width: 135
                label: c.startTime ? "Пауза" : "Старт"
                fg: "white"
                base: c.accent
                onHit: if (c.startTime) {
                    c.saved += Date.now() - c.startTime;
                    c.startTime = 0;
                } else {
                    c.startTime = Date.now();
                }
            }
            Tap {
                width: 135
                base: c.bg
                label: "Сброс"
                onHit: {
                    c.saved = 0;
                    c.startTime = 0;
                }
            }
        }
    }
}
