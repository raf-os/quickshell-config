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

QMap<QString, WorkspaceHandle *> WorkspaceManager::workspaces() const {
  return m_readyWorkspaces;
}

WorkspaceManager::output_workspace_map_t
WorkspaceManager::workspaceOutputMap() const {
  return m_workspaceMap;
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
      m_readyWorkspaces.insert(wp->bindableId().value(), wp);
    }
    emit workspacesAdded(m_stagingWorkspaces);
    m_stagingWorkspaces.clear();
  }

  output_workspace_map_t temp;

  for (auto group : m_groups) {
    for (const auto &output : group->outputs()) {
      auto it = temp.find(output);
      if (it == temp.end()) {
        temp.insert(output, {});
        it = temp.find(output);
      }

      for (const auto &wp : group->workspaces()) {
        auto matchIt = std::ranges::find_if(
            m_stagingWorkspaces,
            [&wp](WorkspaceHandle *h) { return h->object() == wp; });
        if (matchIt == m_stagingWorkspaces.end() || it->contains(*matchIt))
          continue;
        it->append(*matchIt);
      }
    }
  }

  if (temp == m_workspaceMap) return;

  m_workspaceMap = std::move(temp);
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

  for (auto it = m_readyWorkspaces.begin(); it != m_readyWorkspaces.end(); it++)
  {
    it.value()->deleteLater();
  }
  m_readyWorkspaces.clear();

  m_workspaceMap.clear();

  emit workspacesCleared();
}

void WorkspaceManager::onWorkspaceActivateRequested() {
  ext_workspace_manager_v1::commit();
}

void WorkspaceManager::onWorkspaceDestroyed() {
  auto workspace = static_cast<WorkspaceHandle *>(sender());

  if (workspace) {
    m_stagingWorkspaces.removeOne(workspace);
    m_readyWorkspaces.remove(workspace->bindableId().value());
    for (auto [o, list] : m_workspaceMap.asKeyValueRange()) {
      list.removeOne(workspace);
    }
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
