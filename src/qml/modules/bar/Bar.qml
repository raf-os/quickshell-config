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
    parentModel: ShellGlobal.workspaces
    filterer: WorkspaceFilterScreen {
      screen: root.context.screen
    }
  }

  readonly property Workspace activeWorkspace: wpModel.values.find(workspace => workspace.isActive === true) ?? null
  readonly property ToplevelInstance lastToplevel: activeWorkspace ? (activeWorkspace.toplevels.values[0] ?? null) : null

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
