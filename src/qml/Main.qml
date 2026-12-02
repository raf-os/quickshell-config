pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window

import org.nightshell.Components
import org.nightshell.Wayland
import org.nightshell

ScreenObjectRepeater {
  id: root
  screens: ShellGlobal.screens

  Window {
    id: bwin

    required property ShellScreen modelData

    WorkspaceModel {
      id: workspaceModel
      shellGlobal: ShellGlobal
      screenFilter: bwin.modelData
    }

    ListView {
      anchors.fill: parent
      model: workspaceModel
      orientation: ListView.Horizontal
      spacing: 4
      delegate: Rectangle {
        required property Workspace modelData
        implicitWidth: 32
        implicitHeight: 32
        color: modelData.state === WorkspaceState.Active ? "red" : "black"
      }
    }

    color: "white"
    visible: true

    // width: 320
    height: 96

    WindowMask.mask: winMask

    WindowMask {
      id: winMask

      method: WindowMask.Xor
      x: 0
      y: 0
      width: bwin.width
      height: bwin.height

      WindowMask {
        method: WindowMask.Not
        x: 100
        y: 0
        width: bwin.width - 100
        height: bwin.height
      }
    }

    LayerWindow.wlrNamespace: "nightshell_bar"
    LayerWindow.layer: WlrLayer.Top
    LayerWindow.anchors: LayerAnchor.Top | LayerAnchor.Left | LayerAnchor.Right
    LayerWindow.screen: modelData.screen
  }
}
