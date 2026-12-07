import ns.components

import ns.plugins.Components
import ns.plugins.Core
import org.nightshell.Configs

import QtQuick
import QtQuick.Effects

SMouseArea {
  id: root

  required property int size
  required property Workspace modelData

  readonly property bool isActive: (modelData.state & WorkspaceState.Active) === WorkspaceState.Active
  readonly property bool isUrgent: (modelData.state & WorkspaceState.Urgent) === WorkspaceState.Urgent
  readonly property bool isHidden: (modelData.state & WorkspaceState.Hidden) === WorkspaceState.Hidden

  readonly property bool canActivate: (modelData.capabilities & WorkspaceCapabilities.Activate) === WorkspaceCapabilities.Activate

  enabled: canActivate
  visible: !isHidden
  hoverEnabled: true

  readonly property int animDuration: 300

  implicitWidth: size
  implicitHeight: size

  onClicked: {
    root.modelData.requestActive();
  }

  RectangularShadow {
    id: bgGlow
  }

  ChamferRect {
    id: bgRect

    anchors.fill: parent
    color: Colors.primaryContent
    bottomRightChamfer: 6

    borderWidth: 1
    borderColor: Colors.primaryMuted

    states: [
      State {
        name: "urgent"
        when: root.isUrgent
        PropertyChanges {
          bgRect.color: Colors.accent
          bgRect.borderColor: Colors.accent
        }
      },
      State {
        name: "active"
        when: root.isActive
        PropertyChanges {
          bgRect.color: Colors.secondary
          bgRect.borderColor: Colors.secondary
        }
      },
      State {
        name: "hover"
        when: root.containsMouse && root.canActivate
        PropertyChanges {
          bgRect.color: Colors.primaryMuted
          bgRect.borderColor: Colors.primary
        }
      },
      State {
        name: ""
        PropertyChanges {
          bgRect.color: Colors.primaryContent
          bgRect.borderColor: Colors.primaryMuted
        }
      }
    ]

    transitions: [
      Transition {
        to: "urgent"
        SequentialAnimation {
          loops: Animation.Infinite

          ColorAnimation {
            from: Colors.accent
            to: Colors.accentContent
            duration: 750
            easing.type: Easing.InQuart
          }
          ColorAnimation {
            from: Colors.accentContent
            to: Colors.accent
            duration: 750
            easing.type: Easing.OutQuart
          }
        }
      },
      Transition {
        ColorAnimation {
          duration: root.animDuration
          easing.type: Easing.OutCubic
        }
      }
    ]
  }
}
