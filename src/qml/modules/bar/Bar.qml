import org.nightshell.Configs

import ns.utils as UTILS

import QtQuick

Item {
  id: root

  required property UTILS.InstanceContext context

  readonly property int padding: 4

  implicitHeight: Styles.bar_height

  Workspaces {
    id: workspacesItem

    context: root.context

    anchors {
      top: parent.top
      topMargin: root.padding
      bottom: parent.bottom
      bottomMargin: root.padding
      horizontalCenter: parent.horizontalCenter
    }
  }
}
