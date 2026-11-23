import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 560
    height: 760
    minimumWidth: 480
    minimumHeight: 640
    visible: true
    title: "Ventila"
    color: "#0e0e10"

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    property bool helpVisible: false
    // Space toggles full speed and back to whatever mode was in use.
    property string modoAnterior: "curva"
    readonly property color texto: "#e6e6e6"
    readonly property color tenue: "#8a8a90"
    readonly property color borde: "#2a2a2e"

    function grados(v) { return v < 0 ? "—" : qsTr("%1 °C").arg(Math.round(v).toLocaleString(Qt.locale(), 'f', 0)) }
    function rpmTexto(v) { return qsTr("%1 rpm").arg(v.toLocaleString(Qt.locale(), 'f', 0)) }
    function alternarMaximo() {
        if (backend.modo === "maximo") backend.setModo(modoAnterior)
        else { modoAnterior = backend.modo; backend.setModo("maximo") }
    }

    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut { sequence: "Q"; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }
    Shortcut { sequence: "Esc"; context: Qt.ApplicationShortcut; enabled: win.helpVisible; onActivated: win.helpVisible = false }
    Shortcut { sequence: "Space"; context: Qt.ApplicationShortcut; onActivated: win.alternarMaximo() }
    Shortcut { sequence: "1"; context: Qt.ApplicationShortcut; onActivated: backend.setModo("auto") }
    Shortcut { sequence: "2"; context: Qt.ApplicationShortcut; onActivated: backend.setModo("fijo") }
    Shortcut { sequence: "3"; context: Qt.ApplicationShortcut; onActivated: backend.setModo("curva") }
    Shortcut { sequence: "4"; context: Qt.ApplicationShortcut; onActivated: backend.setModo("maximo") }
    Shortcut { sequence: "+"; context: Qt.ApplicationShortcut; enabled: backend.modo === "fijo"; onActivated: backend.setRpmFijo(Math.min(backend.rpmMax, backend.rpmFijo + 100)) }
    Shortcut { sequence: "-"; context: Qt.ApplicationShortcut; enabled: backend.modo === "fijo"; onActivated: backend.setRpmFijo(Math.max(backend.rpmMin, backend.rpmFijo - 100)) }

    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        Flickable {
            anchors.fill: parent
            contentHeight: columna.implicitHeight + 48
            clip: true

            ColumnLayout {
                id: columna
                x: 24; y: 24
                width: parent.width - 48
                spacing: 16

                // Problems are said in the window, never hidden.
                Rectangle {
                    Layout.fillWidth: true
                    visible: backend.error !== "" || backend.errorGuardar !== ""
                    implicitHeight: avisoTexto.implicitHeight + 20
                    radius: Math.min(4, theme.radius)
                    color: "transparent"
                    border.color: theme.accent
                    Label {
                        id: avisoTexto
                        anchors.fill: parent; anchors.margins: 10
                        wrapMode: Text.WordWrap
                        color: win.texto
                        text: backend.errorGuardar !== "" ? backend.errorGuardar : backend.error
                    }
                }

                // The fan right now.
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    Label { text: qsTr("FAN"); color: win.tenue; font.pixelSize: 12; font.letterSpacing: 2 }
                    RowLayout {
                        Label {
                            text: backend.servicio ? backend.rpm.toLocaleString(Qt.locale(), 'f', 0) : "—"
                            font.pixelSize: 56; font.weight: Font.Bold; color: win.texto
                        }
                        Label { text: qsTr("rpm"); color: win.tenue; font.pixelSize: 18; Layout.alignment: Qt.AlignBaseline }
                        Item { Layout.fillWidth: true }
                        Label {
                            visible: backend.servicio
                            text: backend.seguridad ? qsTr("Too hot: full speed") : qsTr("Target %1").arg(win.rpmTexto(backend.objetivo))
                            color: backend.seguridad ? theme.accent : win.tenue
                        }
                    }
                    Rectangle {
                        Layout.fillWidth: true; height: 6; color: win.borde; radius: Math.min(3, theme.radius)
                        Rectangle {
                            height: parent.height; radius: parent.radius; color: theme.accent
                            width: parent.width * Math.max(0, Math.min(1, (backend.rpm - backend.rpmMin) / Math.max(1, backend.rpmMax - backend.rpmMin)))
                            Behavior on width { NumberAnimation { duration: 400 } }
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: win.rpmTexto(backend.rpmMin); color: win.tenue; font.pixelSize: 11 }
                        Item { Layout.fillWidth: true }
                        Label { text: win.rpmTexto(backend.rpmMax); color: win.tenue; font.pixelSize: 11 }
                    }
                }

                // Temperatures: the hottest one drives the curve in "all" mode.
                GridLayout {
                    Layout.fillWidth: true
                    columns: 4; columnSpacing: 8
                    Repeater {
                        model: [
                            { nombre: qsTr("CPU"), valor: backend.cpu },
                            { nombre: qsTr("GPU 1"), valor: backend.gpu1 },
                            { nombre: qsTr("GPU 2"), valor: backend.gpu2 },
                            { nombre: qsTr("Memory"), valor: backend.memoria }
                        ]
                        delegate: Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: 72
                            radius: Math.min(4, theme.radius)
                            color: "transparent"
                            border.color: modelData.valor >= 75 ? theme.accent : win.borde
                            Column {
                                anchors.centerIn: parent
                                spacing: 2
                                Label { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.nombre; color: win.tenue; font.pixelSize: 12 }
                                Label {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: win.grados(modelData.valor); font.pixelSize: 20; font.weight: Font.DemiBold
                                    color: modelData.valor >= 75 ? theme.accent : win.texto
                                }
                            }
                        }
                    }
                }

                Label { text: qsTr("MODE"); color: win.tenue; font.pixelSize: 12; font.letterSpacing: 2; Layout.topMargin: 8 }
                GridLayout {
                    Layout.fillWidth: true
                    columns: 2; columnSpacing: 8; rowSpacing: 8
                    Repeater {
                        model: [
                            { id: "auto", nombre: qsTr("Automatic"), tecla: "1" },
                            { id: "fijo", nombre: qsTr("Fixed speed"), tecla: "2" },
                            { id: "curva", nombre: qsTr("By temperature"), tecla: "3" },
                            { id: "maximo", nombre: qsTr("Maximum"), tecla: "4" }
                        ]
                        delegate: Button {
                            id: boton
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: 48
                            flat: true
                            readonly property bool activo: backend.modo === modelData.id
                            // The active mode is filled with the accent; the others are outlined.
                            background: Rectangle {
                                radius: Math.min(4, theme.radius)
                                color: boton.activo ? theme.accent : (boton.hovered ? "#1c1c20" : "transparent")
                                border.color: boton.activo ? theme.accent : win.borde
                            }
                            contentItem: RowLayout {
                                Label {
                                    Layout.fillWidth: true; Layout.leftMargin: 12
                                    text: boton.modelData.nombre; font.weight: Font.DemiBold
                                    color: boton.activo ? theme.accentForeground : win.texto
                                }
                                Label {
                                    Layout.rightMargin: 12
                                    text: boton.modelData.tecla; font.pixelSize: 12
                                    color: boton.activo ? theme.accentForeground : win.tenue
                                }
                            }
                            onClicked: backend.setModo(modelData.id)
                        }
                    }
                }

                // What each mode does, and its controls.
                Label {
                    Layout.fillWidth: true; wrapMode: Text.WordWrap; color: win.tenue
                    text: backend.modo === "auto" ? qsTr("The Mac's own chip decides. On Linux it does not hear about the GPUs, so it usually stays slow.")
                        : backend.modo === "fijo" ? qsTr("The fan stays at this speed. It still speeds up if the machine gets too hot.")
                        : backend.modo === "curva" ? qsTr("The fan follows a temperature: slow below the start, full speed at the top.")
                        : qsTr("The fan at full speed all the time.")
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    visible: backend.modo === "fijo"
                    Label { text: win.rpmTexto(sliderFijo.value); color: win.texto; font.pixelSize: 18 }
                    Slider {
                        id: sliderFijo
                        Layout.fillWidth: true
                        from: backend.rpmMin; to: backend.rpmMax; stepSize: 50
                        value: backend.rpmFijo
                        onPressedChanged: if (!pressed) backend.setRpmFijo(Math.round(value))
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    visible: backend.modo === "curva"
                    spacing: 10
                    RowLayout {
                        Label { text: qsTr("Follow"); color: win.texto }
                        ComboBox {
                            Layout.fillWidth: true
                            textRole: "nombre"; valueRole: "id"
                            model: [
                                { id: "todos", nombre: qsTr("The hottest of all") },
                                { id: "gpu", nombre: qsTr("GPUs") },
                                { id: "cpu", nombre: qsTr("CPU") },
                                { id: "memoria", nombre: qsTr("Memory") }
                            ]
                            currentIndex: Math.max(0, ["todos", "gpu", "cpu", "memoria"].indexOf(backend.sensor))
                            onActivated: backend.setSensor(currentValue)
                        }
                    }
                    Label {
                        color: win.texto
                        text: qsTr("Starts speeding up at %1 · full speed at %2").arg(win.grados(rango.first.value)).arg(win.grados(rango.second.value))
                    }
                    RangeSlider {
                        id: rango
                        Layout.fillWidth: true
                        from: 30; to: 100; stepSize: 1
                        first.value: backend.inicio; second.value: backend.tope
                        first.onPressedChanged: if (!first.pressed) backend.setCurva(Math.round(first.value), Math.round(second.value))
                        second.onPressedChanged: if (!second.pressed) backend.setCurva(Math.round(first.value), Math.round(second.value))
                    }
                    CurvaFan {
                        Layout.fillWidth: true
                        implicitHeight: 140
                        inicio: rango.first.value; tope: rango.second.value
                        rpmMin: backend.rpmMin; rpmMax: backend.rpmMax
                        actual: backend.sensor === "cpu" ? backend.cpu : backend.sensor === "gpu" ? Math.max(backend.gpu1, backend.gpu2)
                              : backend.sensor === "memoria" ? backend.memoria : Math.max(backend.cpu, backend.gpu1, backend.gpu2, backend.memoria)
                        acento: theme.accent; linea: win.borde; tenue: win.tenue
                    }
                }

                Label { text: qsTr("AT STARTUP"); color: win.tenue; font.pixelSize: 12; font.letterSpacing: 2; Layout.topMargin: 8 }
                RowLayout {
                    Layout.fillWidth: true
                    RadioButton { text: qsTr("Keep the last mode"); checked: backend.alArrancar === "recordar"; onClicked: backend.setAlArrancar("recordar") }
                    RadioButton { text: qsTr("Start in automatic"); checked: backend.alArrancar === "auto"; onClicked: backend.setAlArrancar("auto") }
                }

                Label {
                    Layout.fillWidth: true; wrapMode: Text.WordWrap; color: win.tenue; font.pixelSize: 12; Layout.topMargin: 8
                    text: qsTr("At 88 °C the fan goes to full speed in every mode. It cannot spin slower than %1. The service keeps working with this window closed.")
                          .arg(win.rpmTexto(backend.rpmMin))
                }
                Label { text: qsTr("Press ? for shortcuts"); color: win.tenue; font.pixelSize: 12 }
            }
        }

        // Every shortcut, on ?.
        Rectangle {
            anchors.fill: parent
            visible: win.helpVisible
            color: "#e60e0e10"
            MouseArea { anchors.fill: parent; onClicked: win.helpVisible = false }
            GridLayout {
                anchors.centerIn: parent
                columns: 2; columnSpacing: 24; rowSpacing: 10
                Repeater {
                    // Key, then what it does: two cells per row.
                    model: [
                        "1", qsTr("Automatic"), "2", qsTr("Fixed speed"), "3", qsTr("By temperature"), "4", qsTr("Maximum"),
                        qsTr("Space"), qsTr("Full speed on / off"), "+  −", qsTr("Fixed speed up / down 100 rpm"),
                        "?", qsTr("Show / hide shortcuts"), "Q", qsTr("Quit (the fan keeps its mode)")
                    ]
                    delegate: Label {
                        required property var modelData
                        required property int index
                        text: modelData
                        color: index % 2 === 0 ? theme.accent : win.texto
                        font.weight: index % 2 === 0 ? Font.Bold : Font.Normal
                    }
                }
            }
        }
    }
}
