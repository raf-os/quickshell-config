pragma ComponentBehavior: Bound

import ns.utils

import ns.plugins.Core
import org.nightshell.Configs

import QtQuick

Item {
  id: root

  required property InstanceContext context

  WorkspaceModelProxy {
    id: workspaceModel
    parentModel: ShellGlobal.workspaces
    filterer: WorkspaceFilterScreen {
      screen: root.context.screen
    }
  }

  implicitWidth: Math.min(listView.contentWidth, 256)

  ListView {
    id: listView

    spacing: Styles.spacing_sm

    anchors {
      top: parent.top
      bottom: parent.bottom
      horizontalCenter: parent.horizontalCenter
    }

    implicitWidth: parent.implicitWidth
    acceptedButtons: Qt.NoButton
    clip: true

    orientation: ListView.Horizontal

    model: workspaceModel

    delegate: WorkspaceItem {
      size: listView.height
    }
  }
}
