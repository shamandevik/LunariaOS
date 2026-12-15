import QtQuick
import QtQuick.Controls.Basic

LunaFrame {
    id: p
    title: "Фото"
    property var pictures: desk.photos
    property int chosen: -1
    function open() {
        let files = desk.choose(false);
        if (files.length) {
            pictures = files.concat(pictures);
            chosen = 0;
        }
    }
    Tap {
        x: 12
        y: 10
        width: 112
        label: chosen >= 0 ? "‹   Галерея" : "Открыть"
        base: card
        onHit: if (chosen >= 0)
            chosen = -1
        else
            p.open()
    }
    GridView {
        id: grid
        x: 16
        y: 60
        width: parent.width - 32
        height: parent.height - y - 17
        visible: p.chosen < 0
        clip: true
        cellWidth: width / Math.max(2, Math.floor(width / 155))
        cellHeight: 145
        model: p.pictures
        cacheBuffer: 150
        delegate: Item {
            required property int index
            required property string modelData
            width: grid.cellWidth
            height: grid.cellHeight
            Image {
                anchors.fill: parent
                anchors.margins: 4
                source: modelData
                sourceSize.width: 360
                asynchronous: true
                cache: false
                fillMode: Image.PreserveAspectCrop
                clip: true
                autoTransform: true
            }
            MouseArea {
                anchors.fill: parent
                onClicked: p.chosen = index
            }
        }
        Column {
            visible: !p.pictures.length
            anchors.centerIn: parent
            spacing: 18
            Glyph {
                width: 90
                name: "org.kde.gwenview"
                anchors.horizontalCenter: parent.horizontalCenter
            }
            Tap {
                width: 216
                label: "Выбрать фотографии"
                base: p.accent
                fg: "white"
                onHit: p.open()
            }
        }
    }
    Image {
        id: photo
        visible: p.chosen >= 0
        x: 17
        y: 55
        width: p.width - 34
        height: p.height - 122
        source: visible ? p.pictures[p.chosen] : ""
        fillMode: Image.PreserveAspectFit
        autoTransform: true
        sourceSize.width: 2560
        asynchronous: true
    }
    Row {
        visible: p.chosen >= 0
        anchors.horizontalCenter: parent.horizontalCenter
        y: p.height - 54
        spacing: 10
        Tap {
            label: "‹"
            size: 28
            onHit: p.chosen = (p.chosen + p.pictures.length - 1) % p.pictures.length
        }
        Txt {
            height: 34
            text: (p.chosen + 1) + " / " + p.pictures.length
        }
        Tap {
            label: "›"
            size: 28
            onHit: p.chosen = (p.chosen + 1) % p.pictures.length
        }
    }
    Shortcut {
        sequence: "Escape"
        onActivated: p.chosen = -1
    }
}
