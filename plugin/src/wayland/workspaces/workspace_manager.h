#pragma once

#include <QList>
#include <QMap>
#include <QObject>
#include <QtWaylandClient>

#include "ns_wayland_workspaces_export.h"
#include "qwayland-ext-workspace-v1.h"
#include "wayland-ext-workspace-v1-client-protocol.h"
#include "workspace_handle.h"

namespace ns::wayland::workspaces {
class WorkspaceHandle;

class NS_WAYLAND_WORKSPACES_EXPORT WorkspaceManager
    : public QWaylandClientExtensionTemplate<WorkspaceManager>,
      public QtWayland::ext_workspace_manager_v1 {
  Q_OBJECT

public:
  explicit WorkspaceManager(CompositorData *compositorData,
                            QObject        *parent = nullptr);

  [[nodiscard]] QMap<QString, WorkspaceHandle *> workspaces() const;

  void ext_workspace_manager_v1_workspace(
      ::ext_workspace_handle_v1 *handle) override;
  void ext_workspace_manager_v1_workspace_group(
      ::ext_workspace_group_handle_v1 *handle) override;
  void ext_workspace_manager_v1_done() override;
  void ext_workspace_manager_v1_finished() override;

signals:
  void workspacesAdded(const QList<WorkspaceHandle *> &newWorkspaces);
  void workspaceRemoved(WorkspaceHandle *workspace);
  void workspacesCleared();

private slots:
  void onWorkspaceDestroyed();

private:
  CompositorData *m_compositorData;

  QList<WorkspaceHandle *>         m_stagingWorkspaces;
  QMap<QString, WorkspaceHandle *> m_readyWorkspaces;
};
} // namespace ns::wayland::workspaces
