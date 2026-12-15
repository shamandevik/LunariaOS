import QtQuick

Item {
    Shortcut {
        sequence: "Meta+I"
        onActivated: desk.openSettings()
    }
    Desktop {
        anchors.fill: parent
    }
    SettingsPane {
        id: example
        x: Math.max(8, (parent.width - width) / 2 + (desk.prefs.light ? -104 : 29))
        y: Math.max(6, (parent.height - height) / 2 + (desk.prefs.light ? 30 : -34))
        width: Math.min(parent.width - 16, desk.prefs.light ? 877 : 910)
        height: Math.min(parent.height - 80, desk.prefs.light ? 492 : 468)
        visible: !desk.prefs.hideSample
        sample: true
    }
    Panel {
        sampleWindow: example
        width: parent.width
        height: reservedPanelHeight
        anchors.bottom: parent.bottom
    }
    Flyouts {
        width: parent.width
        height: parent.height - reservedPanelHeight
    }
}
