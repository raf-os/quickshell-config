#include "workspace_manager.h"

#include <utility>

#include <QLoggingCategory>

#include "compositor_support.h"
#include "ns_wayland_workspaces_debug.h"
#include "workspace_group.h"
#include "workspace_handle.h"

namespace ns::wayland::workspaces {
WorkspaceManager::WorkspaceManager(CompositorData *compositorData,
                                   QObject        *parent)
    : QWaylandClientExtensionTemplate(1, parent),
      m_compositorData(compositorData) {}

void WorkspaceManager::startup() {
  if (!isInitialized()) {
    initialize();
  }
}

QList<WorkspaceHandle *> WorkspaceManager::workspaces() const {
  return m_readyWorkspaces;
}

QList<WorkspaceGroup *> WorkspaceManager::groups() const { return m_groups; }

qsizetype WorkspaceManager::workspaceCount() const {
  return m_readyWorkspaces.size();
}

void WorkspaceManager::ext_workspace_manager_v1_workspace(
    ::ext_workspace_handle_v1 *handle) {
  auto _handle = new WorkspaceHandle(m_compositorData);

  QObject::connect(_handle, &QObject::destroyed, this,
                   &WorkspaceManager::onWorkspaceDestroyed);
  QObject::connect(_handle, &WorkspaceHandle::destroying, this,
                   &WorkspaceManager::onWorkspaceDestroyed);
  QObject::connect(_handle, &WorkspaceHandle::activateRequested, this,
                   &WorkspaceManager::onWorkspaceActivateRequested);

  _handle->init(handle);
  m_stagingWorkspaces.append(_handle);
}

void WorkspaceManager::ext_workspace_manager_v1_workspace_group(
    ::ext_workspace_group_handle_v1 *handle) {
  auto _group = new WorkspaceGroup(m_compositorData);

  QObject::connect(_group, &QObject::destroyed, this,
                   &WorkspaceManager::onWorkspaceGroupDestroyed);
  QObject::connect(_group, &WorkspaceGroup::destroying, this,
                   &WorkspaceManager::onWorkspaceGroupDestroyed);

  _group->init(handle);
  m_groups.append(_group);
  emit workspaceGroupsChanged();
}

void WorkspaceManager::ext_workspace_manager_v1_done() {
  if (m_stagingWorkspaces.size() > 0) {
    for (auto wp : m_stagingWorkspaces) {
      m_readyWorkspaces.append(wp);
    }
    emit workspacesAdded(m_stagingWorkspaces);
    m_stagingWorkspaces.clear();
  }

  for (auto &workspace : m_readyWorkspaces) {
    workspace->clearOutputs();

    for (auto &group : m_groups) {
      if (group->workspaces().contains(workspace->object())) {
        for (auto &output : group->outputs()) {
          if (!workspace->outputs().contains(output)) {
            workspace->appendOutput(output);
          }
        }
      }
    }

    // Emitted before the final atomic update to avoid race conditions
    emit workspace->outputsChanged();
  }
  emit atomicUpdate();
}

void WorkspaceManager::ext_workspace_manager_v1_finished() {
  for (auto group : m_groups) {
    group->deleteLater();
  }
  m_groups.clear();

  for (auto workspace : m_stagingWorkspaces) {
    workspace->deleteLater();
  }
  m_stagingWorkspaces.clear();

  for (auto workspace : m_readyWorkspaces) {
    workspace->deleteLater();
  }
  m_readyWorkspaces.clear();

  emit workspacesCleared();
}

void WorkspaceManager::onWorkspaceActivateRequested() {
  ext_workspace_manager_v1::commit();
}

void WorkspaceManager::onWorkspaceDestroyed() {
  auto workspace = static_cast<WorkspaceHandle *>(sender());

  if (workspace) {
    m_stagingWorkspaces.removeOne(workspace);
    m_readyWorkspaces.removeOne(workspace);
    emit workspaceRemoved(workspace);
  }
}

void WorkspaceManager::onWorkspaceGroupDestroyed() {
  auto group = static_cast<WorkspaceGroup *>(sender());

  if (group) {
    m_groups.removeOne(group);
    emit workspaceGroupsChanged();
    this->ext_workspace_manager_v1_done();
  }
}

} // namespace ns::wayland::workspaces
