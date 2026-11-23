import QtQuick

// The fan curve: flat at the floor below the start temperature, a straight
// climb to full speed at the top one, and a dot where the machine is now.
Canvas {
    id: c
    property real inicio: 55
    property real tope: 80
    property int rpmMin: 790
    property int rpmMax: 2229
    property real actual: -1
    property color acento: "#ee0000"
    property color linea: "#2a2a2e"
    property color tenue: "#8a8a90"
    readonly property real tMin: 30
    readonly property real tMax: 100

    onInicioChanged: requestPaint()
    onTopeChanged: requestPaint()
    onActualChanged: requestPaint()
    onAcentoChanged: requestPaint()
    onWidthChanged: requestPaint()

    function px(t) { return 8 + (t - tMin) / (tMax - tMin) * (width - 16) }
    function py(f) { return height - 18 - f * (height - 30) }
    function fraccion(t) { return Math.max(0, Math.min(1, (t - inicio) / Math.max(1, tope - inicio))) }

    onPaint: {
        const g = getContext("2d")
        g.reset()
        g.strokeStyle = linea; g.lineWidth = 1
        for (let t = 40; t <= 100; t += 10) { g.beginPath(); g.moveTo(px(t), 8); g.lineTo(px(t), height - 18); g.stroke() }
        g.fillStyle = tenue; g.font = "10px sans-serif"
        for (let t = 40; t <= 100; t += 20) g.fillText(t + "°", px(t) - 8, height - 4)
        g.strokeStyle = acento; g.lineWidth = 2
        g.beginPath(); g.moveTo(px(tMin), py(0)); g.lineTo(px(inicio), py(0)); g.lineTo(px(tope), py(1)); g.lineTo(px(tMax), py(1)); g.stroke()
        if (actual >= tMin) {
            const t = Math.min(actual, tMax)
            g.fillStyle = "#ffffff"
            g.beginPath(); g.arc(px(t), py(fraccion(t)), 5, 0, Math.PI * 2); g.fill()
        }
    }
}
