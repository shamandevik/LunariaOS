import QtQuick

// Keep the base readable even before the first Canvas paint. The lighting
// is static, so a reveal only changes opacity, never the gradient texture.
Rectangle {
    id: surface
    anchors.fill: parent
    radius: 17
    property string finish: "satin"
    readonly property bool light: !!desk.prefs.light
    readonly property bool glass: finish === "glass"
    readonly property bool translucent: glass && blurAvailable
    color: translucent ? Qt.rgba(.045, .085, .15, light ? .86 : .81) : light ? "#344052" : "#101924"
    antialiasing: true

    Canvas {
        anchors.fill: parent
        visible: surface.finish !== "solid"
        opacity: surface.translucent ? .25 : 1
        property bool light: surface.light
        property bool subtle: surface.glass
        onLightChanged: requestPaint()
        onSubtleChanged: requestPaint()
        onCanvasSizeChanged: requestPaint()
        onPaint: {
            const c = getContext("2d"), w = width, h = height;
            c.reset();
            c.beginPath();
            c.roundedRect(0, 0, w, h, surface.radius, surface.radius);
            c.clip();
            const g = c.createLinearGradient(0, h * .06, w * .95, h * .23);
            g.addColorStop(0, light ? "#324a65" : "#0a2460");
            g.addColorStop(.46, light ? "#394961" : "#0e2952");
            g.addColorStop(.78, light ? "#3d4753" : "#090e15");
            g.addColorStop(1, light ? "#414e5e" : "#090b10");
            c.fillStyle = g;
            c.fillRect(0, 0, w, h);
            function glow(x, y, r, col, aspect) {
                c.save();
                c.translate(x * w, y * h);
                c.scale(1, aspect);
                const brush = c.createRadialGradient(0, 0, 0, 0, 0, w * r);
                brush.addColorStop(0, col);
                brush.addColorStop(1, "rgba(0,0,0,0)");
                c.fillStyle = brush;
                c.fillRect(-w * r, -w * r, 2 * w * r, 2 * w * r);
                c.restore();
            }
            if (subtle) {
                glow(.12, .22, .85, "rgba(114,164,217,.32)", 1.25);
                glow(.76, 1, .8, "rgba(16,123,176,.32)", .80);
            } else {
                glow(.44, -.06, .48, "rgba(95,137,255,.40)", 1.5);
                glow(.30, 1.08, .94, "rgba(0,20,27,.95)", .86);
                glow(.14, .74, .62, "rgba(50,149,201,.45)", 1.04);
                glow(-.09, .61, .68, "rgba(0,90,160,.60)", 1.4);
                glow(.89, .48, .55, "rgba(69,107,196,.34)", .32);
            }
        }
    }
    Rectangle {
        anchors.fill: parent
        radius: surface.radius
        color: "transparent"
        border.color: "#42ffffff"
        antialiasing: true
    }
}
