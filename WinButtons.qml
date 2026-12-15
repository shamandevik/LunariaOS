import QtQuick

Rectangle {
    id: win
    property bool sample: false
    signal dismiss
    width: 116
    height: 32
    radius: 17
    color: desk.prefs.light ? "white" : "#1d2024"
    SoftShadow {
        visible: !!desk.prefs.light
        curve: 16
        spread: 10
        strength: 0.095
        drop: 4
    }
    Row {
        anchors.centerIn: parent
        Tap {
            label: "−"
            size: 20
            strong: true
            height: 32
            onHit: if (win.sample)
                win.dismiss()
            else
                win.Window.window.showMinimized()
        }
        Tap {
            glyph: "window-restore"
            iconSize: 16
            height: 32
            onHit: if (!win.sample) {
                let w = win.Window.window;
                if (w.visibility === Window.Maximized)
                    w.showNormal();
                else
                    w.showMaximized();
            }
        }
        Tap {
            label: "×"
            size: 24
            height: 32
            onHit: if (win.sample)
                win.dismiss()
            else
                win.Window.window.close()
        }
    }
}
