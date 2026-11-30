#include "workspace_manager.h"

#include <QLoggingCategory>

#include "compositor_support.h"
#include "ns_wayland_workspaces_debug.h"
#include "workspace_handle.h"

namespace ns::wayland::workspaces {
WorkspaceManager::WorkspaceManager(CompositorData *compositorData,
                                   QObject        *parent)
    : QWaylandClientExtensionTemplate(1, parent),
      m_compositorData(compositorData) {}

QMap<QString, WorkspaceHandle *> WorkspaceManager::workspaces() const {
  return m_readyWorkspaces;
}

void WorkspaceManager::ext_workspace_manager_v1_workspace(
    ::ext_workspace_handle_v1 *handle) {
  auto _handle = new WorkspaceHandle(m_compositorData, handle);

  QObject::connect(_handle, &QObject::destroyed, this,
                   &WorkspaceManager::onWorkspaceDestroyed);
  QObject::connect(_handle, &WorkspaceHandle::destroying, this,
                   &WorkspaceManager::onWorkspaceDestroyed);

  m_stagingWorkspaces.append(_handle);
}

void WorkspaceManager::ext_workspace_manager_v1_workspace_group(
    ::ext_workspace_group_handle_v1 *handle) {}

void WorkspaceManager::ext_workspace_manager_v1_done() {
  if (m_stagingWorkspaces.size() > 0) {
    qCDebug(NS_LOG_WAYLAND_WORKSPACES) << m_stagingWorkspaces;
    for (auto workspace : m_stagingWorkspaces) {
      m_readyWorkspaces.insert(workspace->bindableId().value(), workspace);
    }
    emit workspacesAdded(m_stagingWorkspaces);
    m_stagingWorkspaces.clear();
  }
}

void WorkspaceManager::ext_workspace_manager_v1_finished() {
  for (auto [key, value] : m_readyWorkspaces.asKeyValueRange()) {
    value->deleteLater();
  }
  m_readyWorkspaces.clear();

  for (auto workspace : m_stagingWorkspaces) {
    workspace->deleteLater();
  }
  m_stagingWorkspaces.clear();

  emit workspacesCleared();
}

void WorkspaceManager::onWorkspaceDestroyed() {
  auto workspace = static_cast<WorkspaceHandle *>(sender());

  if (workspace) {
    m_stagingWorkspaces.removeOne(workspace);
    m_readyWorkspaces.remove(workspace->bindableId().value());
    emit workspaceRemoved(workspace);
  }
}
} // namespace ns::wayland::workspaces
