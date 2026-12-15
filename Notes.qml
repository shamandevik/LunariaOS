import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs

LunaFrame {
    id: n
    side: Math.min(width * .31, 236)
    title: "Заметки"
    property var notes: []
    property int current: -1
    property bool trash: false
    property bool switching: false
    property int styleChoice: 8
    property bool editing: true
    function moveTop() {
        if (current <= 0)
            return;
        store();
        let copy = notes.slice();
        copy.unshift(copy.splice(current, 1)[0]);
        current = 0;
        notes = copy;
        desk.writeNotes(JSON.stringify(notes));
        list.positionViewAtBeginning();
    }
    function action(k) {
        if (current < 0 || trash)
            return;
        if (k === 4)
            editor.undo();
        else if (k === 5)
            editor.redo();
        else if (k === 9)
            file.open();
        else {
            desk.format(editor.textDocument, editor.selectionStart, editor.selectionEnd, k);
            if (k >= 6)
                styleChoice = k;
        }
        editor.forceActiveFocus();
    }
    function store() {
        if (current < 0 || switching)
            return;
        let copy = notes.slice();
        copy[current].body = editor.text;
        copy[current].plain = editor.getText(0, editor.length);
        notes = copy;
        desk.writeNotes(JSON.stringify(notes));
    }
    function open(i) {
        store();
        switching = true;
        current = i;
        editor.text = i < 0 ? "" : notes[i].body;
        styleChoice = 8;
        switching = false;
        editor.forceActiveFocus();
    }
    function create() {
        store();
        trash = false;
        current = -1;
        notes = [
            {
                plain: "",
                body: "",
                deleted: false
            }
        ].concat(notes);
        open(0);
        store();
    }
    function changeFolder() {
        open(-1);
        trash = !trash;
        open(notes.findIndex(t => t.deleted === trash));
    }
    function removeNote() {
        if (current < 0)
            return;
        store();
        notes[current].deleted = !trash;
        desk.writeNotes(JSON.stringify(notes));
        current = -1;
        notes = notes.slice();
        open(notes.findIndex(t => t.deleted === trash));
    }
    Component.onCompleted: {
        notes = JSON.parse(desk.notes());
        let i = notes.findIndex(t => !t.deleted);
        if (i < 0)
            create();
        else
            open(i);
    }
    Component.onDestruction: if (current >= 0 && editor)
        store()
    Timer {
        id: delay
        interval: 350
        onTriggered: n.store()
    }
    Tap {
        x: 10
        y: 10
        glyph: "edit-find"
        onHit: {
            search.visible = !search.visible;
            search.forceActiveFocus();
        }
    }
    Tap {
        x: n.side - 39
        y: 9
        label: "+"
        size: 25
        onHit: n.create()
    }
    TextField {
        id: search
        z: 4
        x: 49
        y: 10
        width: n.side - 92
        height: 32
        visible: false
        placeholderText: "Поиск"
        onAccepted: visible = false
    }
    ListView {
        id: list
        x: 16
        y: 62
        width: n.side - 24
        height: parent.height - 135
        spacing: 9
        clip: true
        model: n.notes
        delegate: Rectangle {
            required property var modelData
            required property int index
            width: list.width
            visible: modelData.deleted === n.trash && (!search.visible || modelData.plain.toLowerCase().includes(search.text.toLowerCase()))
            height: visible ? 56 : 0
            radius: 14
            color: n.card
            border.width: index === n.current ? 2 : 1
            border.color: index === n.current ? n.accent : "#22888888"
            SoftShadow {
                curve: 14
                spread: 7
                drop: 2
                strength: 0.11
            }
            Txt {
                x: 14
                y: 9
                width: parent.width - 28
                text: modelData.plain.split("\n")[0] || "Новая заметка"
                font.weight: 550
            }
            Txt {
                x: 14
                y: 31
                width: parent.width - 28
                font.pixelSize: 13
                opacity: .65
                text: modelData.plain.split("\n").slice(1).join(" ")
            }
            MouseArea {
                anchors.fill: parent
                onClicked: n.open(index)
            }
        }
    }
    Rectangle {
        x: 16
        y: Math.min(parent.height - 62, list.y + list.contentHeight + 14)
        width: n.side - 24
        radius: 12
        height: 44
        color: n.card
        SoftShadow {
            curve: 12
            spread: 7
            drop: 3
            strength: 0.11
        }
        Glyph {
            x: 11
            anchors.verticalCenter: parent.verticalCenter
            name: n.trash ? "view-grid" : "user-trash"
            tint: n.fg
        }
        Txt {
            x: 41
            height: 44
            text: n.trash ? "Все заметки" : "Корзина"
            font.weight: 550
        }
        Txt {
            anchors.right: parent.right
            anchors.rightMargin: 12
            opacity: .55
            height: 44
            text: n.trash ? "‹" : n.notes.filter(t => t.deleted).length + "  ›"
        }
        MouseArea {
            anchors.fill: parent
            onClicked: n.changeFolder()
        }
    }
    Rectangle {
        x: n.side + 14
        y: 10
        height: 32
        width: 162
        color: n.card
        radius: 17
        SoftShadow {
            curve: 17
            spread: 11
            strength: .12
        }
        Row {
            anchors.centerIn: parent
            spacing: 4
            Repeater {
                model: ["draw-freehand", "edit-undo", "go-up", "edit-find", n.trash ? "edit-undo" : "user-trash"]
                Tap {
                    required property int index
                    required property string modelData
                    width: 27
                    height: 26
                    iconSize: 16
                    glyph: modelData
                    hint: ["Редактирование", "Отменить", "Закрепить сверху", "Поиск по заметкам", n.trash ? "Восстановить" : "В корзину"][index]
                    fg: index === 0 && n.editing ? "white" : n.fg
                    base: index === 0 && n.editing ? n.accent : "transparent"
                    onHit: {
                        if (index === 0)
                            n.editing = !n.editing;
                        else if (index === 1)
                            n.action(4);
                        else if (index === 2)
                            n.moveTop();
                        else if (index === 3) {
                            search.visible = true;
                            search.forceActiveFocus();
                        } else
                            n.removeNote();
                    }
                }
            }
        }
    }
    FileDialog {
        id: file
        nameFilters: ["Изображения (*.jpg *.png *.webp)"]
        onAccepted: editor.insert(editor.cursorPosition, '<img width="' + Math.floor(scroll.width - 38) + '" src="' + selectedFile + '"><br>')
    }
    ScrollView {
        id: scroll
        x: n.side + 25
        y: 55
        width: parent.width - x - 20
        height: parent.height - y - 87
        clip: true
        TextArea {
            id: editor
            enabled: n.current >= 0 && !n.trash
            readOnly: n.trash || !n.editing
            placeholderText: n.current < 0 ? "" : "Начните писать…"
            placeholderTextColor: "#8c94a3"
            color: n.fg
            selectionColor: n.accent
            wrapMode: TextEdit.Wrap
            textFormat: TextEdit.RichText
            selectByMouse: true
            persistentSelection: true
            font.pixelSize: 17
            background: null
            onTextChanged: if (!n.switching)
                delay.restart()
        }
    }
    Rectangle {
        id: toolbar
        visible: n.editing && !n.trash
        width: Math.min(parent.width - n.side - 48, 526)
        height: 54
        x: n.side + (parent.width - n.side - width) / 2
        y: parent.height - 77
        radius: 28
        color: n.light ? "#e8eef4" : "#22252c"
        SoftShadow {
            curve: 27
            spread: 15
            strength: .15
            drop: 6
        }
        Row {
            anchors.centerIn: parent
            spacing: 5
            Repeater {
                model: [[0, 1, 2, 3], [4, 5], [6, 7, 8], [9, 10, 11]]
                Rectangle {
                    required property var modelData
                    required property int index
                    width: icons.width + 5
                    radius: 22
                    height: 40
                    color: index < 3 ? n.card : "transparent"
                    Row {
                        id: icons
                        anchors.centerIn: parent
                        Repeater {
                            model: parent.parent.modelData
                            Tap {
                                required property int modelData
                                property int k: modelData
                                width: Math.floor((toolbar.width - 46) / 12)
                                height: 36
                                label: ["B", "𝐼", "U̲", "S̶", "↶", "↷", "H1", "H2", "Aa", "", "", "+"][k]
                                glyph: k === 9 ? "image-x-generic" : k === 10 ? "edit-paste" : ""
                                hint: ["Полужирный", "Курсив", "Подчёркнутый", "Зачёркнутый", "Отменить", "Повторить", "Заголовок", "Подзаголовок", "Текст", "Вставить изображение", "Вставить", "Новая заметка"][k]
                                size: k === 11 ? 21 : k === 4 || k === 5 ? 18 : 13
                                strong: true
                                base: k === n.styleChoice ? n.accent : "transparent"
                                fg: k === n.styleChoice ? "white" : n.fg
                                onHit: {
                                    if (k === 11)
                                        n.create();
                                    else if (k === 10)
                                        editor.paste();
                                    else
                                        n.action(k);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    Shortcut {
        sequence: "Ctrl+N"
        onActivated: n.create()
    }
    Shortcut {
        sequence: "Ctrl+B"
        onActivated: n.action(0)
    }
    Shortcut {
        sequence: "Ctrl+I"
        onActivated: n.action(1)
    }
    Shortcut {
        sequence: "Ctrl+U"
        onActivated: n.action(2)
    }
}
