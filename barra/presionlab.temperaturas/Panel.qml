import QtQuick
import Quickshell
import Quickshell.Io
import qs.Commons
import qs.Commons as Commons
import qs.Ui

// The hottest part of the Mac Pro in the bar, and every reading in the panel.
// Readings come from the Ventila service (/run/ventila/estado.json), which
// already polls the SMC as root, so the shell never touches the hardware.
Panel {
  id: root
  moduleName: "presionlab.temperaturas"
  ipcTarget: "presionlab.temperaturas"

  property var estado: ({})
  property var config: ({})
  property bool cursorActive: false
  property int modeIndex: 0

  readonly property var modos: ["auto", "fijo", "curva", "maximo"]
  readonly property bool vivo: estado.tiempo !== undefined && (Date.now() / 1000 - Number(estado.tiempo)) < 10
  readonly property var lecturas: [
    { key: "cpu", value: num(estado.cpu) },
    { key: "gpu1", value: num(estado.gpu1) },
    { key: "gpu2", value: num(estado.gpu2) },
    { key: "memory", value: num(estado.memoria) }
  ]
  readonly property var masCaliente: {
    var best = { key: "", value: -1 }
    for (var i = 0; i < lecturas.length; i++) if (lecturas[i].value > best.value) best = lecturas[i]
    return best
  }
  readonly property bool caliente: masCaliente.value >= 75
  readonly property color colorCaliente: Commons.Color.accent
  // The bar can be briefly null while the shell reloads plugins.
  readonly property color fg: bar ? bar.foreground : Commons.Color.foreground
  readonly property string ff: bar ? bar.fontFamily : Style.font.family

  Commons.Translations { id: strings; directory: Qt.resolvedUrl("i18n") }

  function num(v) { var n = Number(v); return isFinite(n) ? n : -1 }
  function grados(v) { return v < 0 ? "—" : Commons.I18n.formatNumber(Math.round(v)) + "°" }
  function setMode(m) {
    if (!root.bar) return
    // Fixed mode keeps the speed last chosen in Ventila.
    var rpm = Math.round(num(config.rpm)) > 0 ? Math.round(num(config.rpm)) : 1400
    var args = { auto: "auto", fijo: "fixed " + rpm, curva: "curve", maximo: "max" }[m]
    if (args) root.bar.run("ventila mode " + args)
    Qt.callLater(function() { estadoFile.reload(); configFile.reload() })
  }
  function toggleMax() { setMode(estado.modo === "maximo" ? "curva" : "maximo") }

  FileView {
    id: estadoFile
    path: "/run/ventila/estado.json"
    printErrors: false
    onLoaded: { try { root.estado = JSON.parse(text()) } catch (e) { root.estado = ({}) } }
    onLoadFailed: root.estado = ({})
  }
  FileView {
    id: configFile
    path: "/var/lib/ventila/config.json"
    printErrors: false
    onLoaded: { try { root.config = JSON.parse(text()) } catch (e) { root.config = ({}) } }
  }
  // The service rewrites its file by renaming, which a watch can miss, so re-read on a beat.
  Timer {
    interval: 2000; running: true; repeat: true; triggeredOnStart: true
    onTriggered: { estadoFile.reload(); if (root.opened) configFile.reload() }
  }

  onOpenedChanged: if (opened) {
    configFile.reload()
    modeIndex = Math.max(0, modos.indexOf(estado.modo))
    cursorActive = false
  }

  implicitWidth: button.implicitWidth
  implicitHeight: button.implicitHeight
  readonly property real openPanelIndicatorWidth: !button.vertical ? button.glyphPaintedWidth : 0

  BarIconButton {
    id: button
    anchors.fill: parent
    bar: root.bar
    text: ""
    labelText: !vertical ? (root.vivo ? root.grados(root.masCaliente.value) : "—") : ""
    slotSize: Style.bar.iconSlot * (!vertical ? 2.2 : 1)
    foreground: root.caliente ? root.colorCaliente : root.fg
    tooltipText: ""
    onPressed: function(b) {
      if (b === Qt.RightButton) { if (root.bar) root.bar.run("ventila") }
      else if (b === Qt.MiddleButton) root.toggleMax()
      else root.toggle()
    }
  }

  KeyboardPanel {
    id: panel
    anchorItem: button
    owner: root
    bar: root.bar
    open: root.opened
    focusTarget: panel.loadedContent
    contentWidth: panel.fittedContentWidth(Style.space(360))
    contentHeight: panel.fittedContentHeight(panel.loadedContentHeight)

    content: PanelKeyCatcher {
      anchors.fill: parent
      implicitHeight: column.implicitHeight
      onMoveRequested: function(dx, dy) {
        if (!root.cursorActive) { root.cursorActive = true; return }
        var d = dx !== 0 ? dx : dy
        root.modeIndex = (root.modeIndex + d + root.modos.length) % root.modos.length
      }
      onActivateRequested: if (root.cursorActive) root.setMode(root.modos[root.modeIndex])
      onCloseRequested: root.close()
      onTabRequested: function(direction) { root.switchPanel(direction) }

      Column {
        id: column
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        spacing: Style.space(12)

        // Hero: the hottest reading and what it means.
        Item {
          width: parent.width
          implicitHeight: Math.max(heroIcon.implicitHeight, heroLabels.implicitHeight)
          Text {
            id: heroIcon
            textFormat: Text.PlainText
            text: ""
            color: root.caliente ? root.colorCaliente : root.fg
            font.family: root.ff
            font.pixelSize: Style.font.display
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
          }
          Column {
            id: heroLabels
            anchors.left: heroIcon.right
            anchors.leftMargin: Style.space(14)
            anchors.right: heroValue.left
            anchors.verticalCenter: parent.verticalCenter
            spacing: Style.space(2)
            Text {
              textFormat: Text.PlainText
              text: strings.t("title")
              color: root.fg
              font.family: root.ff
              font.pixelSize: Style.font.title
              font.bold: true
            }
            Text {
              textFormat: Text.PlainText
              text: (!root.vivo ? strings.t("status.off")
                    : root.estado.seguridad ? strings.t("status.hot")
                    : root.caliente ? strings.t("status.warm").arg(strings.t(root.masCaliente.key))
                    : strings.t("status.ok")).toUpperCase()
              color: root.caliente || !root.vivo ? root.colorCaliente : Qt.darker(root.fg, 1.4)
              font.family: root.ff
              font.pixelSize: Style.font.caption
              font.bold: true
              font.letterSpacing: 1.2
              elide: Text.ElideRight
              width: parent.width
            }
          }
          Text {
            id: heroValue
            textFormat: Text.PlainText
            text: root.vivo ? root.grados(root.masCaliente.value) : "—"
            color: root.caliente ? root.colorCaliente : root.fg
            font.family: root.ff
            font.pixelSize: Style.font.displayLarge
            font.bold: true
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
          }
        }

        PanelSeparator { width: parent.width }

        // One row per component: name, a 30–100 °C bar, and the reading.
        Repeater {
          model: root.lecturas
          delegate: Item {
            required property var modelData
            width: column.width
            implicitHeight: Style.space(22)
            readonly property bool alto: modelData.value >= 75
            Text {
              id: nombre
              textFormat: Text.PlainText
              text: strings.t(modelData.key)
              color: root.fg
              font.family: root.ff
              font.pixelSize: Style.font.body
              width: Style.space(96)
              anchors.verticalCenter: parent.verticalCenter
            }
            Rectangle {
              anchors.left: nombre.right
              anchors.right: valor.left
              anchors.rightMargin: Style.space(10)
              anchors.verticalCenter: parent.verticalCenter
              height: Style.space(4)
              color: Qt.rgba(root.fg.r, root.fg.g, root.fg.b, 0.12)
              Rectangle {
                height: parent.height
                width: parent.width * Math.max(0, Math.min(1, (modelData.value - 30) / 70))
                color: alto ? root.colorCaliente : root.fg
                Behavior on width { NumberAnimation { duration: Style.duration(180); easing.type: Easing.OutCubic } }
              }
            }
            Text {
              id: valor
              textFormat: Text.PlainText
              text: root.grados(modelData.value)
              color: alto ? root.colorCaliente : root.fg
              font.family: root.ff
              font.pixelSize: Style.font.body
              font.bold: true
              horizontalAlignment: Text.AlignRight
              width: Style.space(44)
              anchors.right: parent.right
              anchors.verticalCenter: parent.verticalCenter
            }
          }
        }

        PanelSeparator { width: parent.width }

        // The fan: speed and how far it is between its floor and its top.
        Item {
          width: parent.width
          implicitHeight: Style.space(22)
          Text {
            id: fanName
            textFormat: Text.PlainText
            text: strings.t("fan")
            color: root.fg
            font.family: root.ff
            font.pixelSize: Style.font.body
            width: Style.space(96)
            anchors.verticalCenter: parent.verticalCenter
          }
          Rectangle {
            anchors.left: fanName.right
            anchors.right: fanValue.left
            anchors.rightMargin: Style.space(10)
            anchors.verticalCenter: parent.verticalCenter
            height: Style.space(4)
            color: Qt.rgba(root.fg.r, root.fg.g, root.fg.b, 0.12)
            Rectangle {
              height: parent.height
              color: Commons.Color.accent
              width: parent.width * Math.max(0, Math.min(1, (root.num(root.estado.rpm) - root.num(root.estado.rpmMin)) / Math.max(1, root.num(root.estado.rpmMax) - root.num(root.estado.rpmMin))))
              Behavior on width { NumberAnimation { duration: Style.duration(180); easing.type: Easing.OutCubic } }
            }
          }
          Text {
            id: fanValue
            textFormat: Text.PlainText
            text: root.vivo ? strings.t("rpm").arg(Commons.I18n.formatNumber(Math.round(root.num(root.estado.rpm)))) : "—"
            color: root.fg
            font.family: root.ff
            font.pixelSize: Style.font.body
            font.bold: true
            horizontalAlignment: Text.AlignRight
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
          }
        }

        PanelSectionHeader {
          text: strings.t("fanMode")
          foreground: root.fg
          fontFamily: root.ff
        }
        ButtonGroup {
          width: parent.width
          options: root.modos.map(function(m) { return { value: m, label: strings.t("modeShort." + m), tooltip: strings.t("mode." + m) } })
          value: root.estado.modo || ""
          foreground: root.fg
          fontFamily: root.ff
          cursorIndex: root.cursorActive ? root.modeIndex : -1
          onChanged: function(v) { root.setMode(v) }
          onHovered: function(i, isHovered) { if (isHovered) { root.cursorActive = true; root.modeIndex = i } }
        }

        Button {
          width: parent.width
          text: strings.t("openApp")
          bordered: true
          foreground: root.fg
          fontFamily: root.ff
          onClicked: { if (root.bar) root.bar.run("ventila"); root.close() }
        }

        Text {
          width: parent.width
          textFormat: Text.PlainText
          text: strings.t("hint")
          wrapMode: Text.WordWrap
          color: Qt.darker(root.fg, 1.6)
          font.family: root.ff
          font.pixelSize: Style.font.caption
        }
      }
    }
  }
}
