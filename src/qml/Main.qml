pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window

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

    width: 320
    height: 96

    LayerWindow.wlrNamespace: "nightshell_bar"
    LayerWindow.layer: WlrLayer.Top
    LayerWindow.anchors: LayerAnchor.Top | LayerAnchor.Left | LayerAnchor.Right
    LayerWindow.screen: modelData.screen
  }
}
