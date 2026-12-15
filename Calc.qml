import QtQuick

LunaFrame {
    id: c
    title: "Калькулятор"
    property string display: "0"
    property string op: ""
    property real first: 0
    property bool fresh: true
    function press(k) {
        if (k === "AC") {
            display = "0";
            fresh = true;
            op = "";
            return;
        }
        if (k === "⌫") {
            display = display.length <= 1 || display === "Ошибка" ? "0" : display.slice(0, -1);
            return;
        }
        if ("0123456789.".includes(k)) {
            if (fresh || display === "Ошибка")
                display = "0";
            fresh = false;
            if (k === "." && display.includes("."))
                return;
            if (display.length < 15)
                display = display === "0" && k !== "." ? k : display + k;
            return;
        }
        let value = Number(display);
        if (k === "±" || k === "%") {
            display = String(k === "±" ? -value : value / 100);
            return;
        }
        if (op && (!fresh || k === "=")) {
            value = op === "+" ? first + value : op === "−" ? first - value : op === "×" ? first * value : first / value;
            display = isFinite(value) ? String(Number(value.toPrecision(12))) : "Ошибка";
        }
        first = value;
        fresh = true;
        op = k === "=" || !isFinite(value) ? "" : k;
    }
    Txt {
        x: 19
        y: 60
        width: parent.width - 40
        height: 60
        font.pixelSize: 42
        horizontalAlignment: Text.AlignRight
        fontSizeMode: Text.Fit
        minimumPixelSize: 18
        text: c.display.replace(".", ",")
    }
    Grid {
        x: 18
        y: 141
        columns: 4
        spacing: 9
        Repeater {
            model: ["AC", "±", "%", "÷", "7", "8", "9", "×", "4", "5", "6", "−", "1", "2", "3", "+", "⌫", "0", ".", "="]
            Tap {
                required property string modelData
                required property int index
                width: (c.width - 63) / 4
                height: (c.height - 200) / 5
                radius: 16
                label: modelData === "." ? "," : modelData
                base: index % 4 === 3 ? c.accent : index < 3 ? "#417399cf" : c.card
                fg: index % 4 === 3 ? "white" : c.fg
                size: 22
                onHit: c.press(modelData)
            }
        }
    }
    focus: true
    Keys.onPressed: e => {
        if (e.key === Qt.Key_Return || e.key === Qt.Key_Enter)
            c.press("=");
        else if (e.key === Qt.Key_Backspace)
            c.press("⌫");
        else if (e.key === Qt.Key_Escape)
            c.press("AC");
        else if (e.text && "0123456789.,+-*/=%".includes(e.text))
            c.press(({
                    "-": "−",
                    "*": "×",
                    "/": "÷",
                    ",": "."
                })[e.text] || e.text);
    }
}
