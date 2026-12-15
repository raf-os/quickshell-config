import org.nightshell.Configs
import ns.plugins.Core

import ns.utils as UTILS

import QtQuick

Item {
  id: root

  required property UTILS.InstanceContext context

  readonly property int padding: 4

  implicitHeight: Styles.bar_height

  WorkspaceModelProxy {
    id: wpModel
    parentModel: root.context.screen.workspaces
  }

  ActiveToplevelViewer {
    shellGlobal: ShellGlobal
    model: root.context.screen.workspaces
  }

  BarLeft {
    id: barLeft

    context: root.context

    anchors {
      top: parent.top
      bottom: parent.bottom
      left: parent.left
      right: workspacesItem.left
    }
  }

  Workspaces {
    id: workspacesItem

    context: root.context
    workspaceModel: wpModel

    anchors {
      top: parent.top
      topMargin: root.padding
      bottom: parent.bottom
      bottomMargin: root.padding
      horizontalCenter: parent.horizontalCenter
    }
  }
}
