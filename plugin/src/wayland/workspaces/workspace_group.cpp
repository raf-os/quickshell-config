#include "workspace_group.h"

#include <QMap>

namespace ns::wayland::workspaces {
WorkspaceGroup::WorkspaceGroup(CompositorData *compositorData)
    : m_compositorData(compositorData) {}

WorkspaceGroup::~WorkspaceGroup() = default;

[[nodiscard]] QList<::wl_output *> WorkspaceGroup::outputs() const {
  return m_outputs;
}

QList<::ext_workspace_handle_v1 *> WorkspaceGroup::workspaces() const {
  return m_workspaces;
}

void WorkspaceGroup::ext_workspace_group_handle_v1_capabilities(
    uint32_t capabilities) {}

void WorkspaceGroup::ext_workspace_group_handle_v1_output_enter(
    struct ::wl_output *output) {
  if (!m_outputs.contains(output)) {
    m_outputs.append(output);
  }
  emit outputEnter(output);
}

void WorkspaceGroup::ext_workspace_group_handle_v1_output_leave(
    struct ::wl_output *output) {
  m_outputs.removeOne(output);
  emit outputLeave(output);
}

void WorkspaceGroup::ext_workspace_group_handle_v1_workspace_enter(
    struct ::ext_workspace_handle_v1 *workspace) {
  if (m_workspaces.contains(workspace)) return;

  m_workspaces.append(workspace);
  emit workspaceEnter(workspace);
}

void WorkspaceGroup::ext_workspace_group_handle_v1_workspace_leave(
    struct ::ext_workspace_handle_v1 *workspace) {
  auto removed = m_workspaces.removeOne(workspace);

  if (removed) {
    emit workspaceExit(workspace);
  }
}

void WorkspaceGroup::ext_workspace_group_handle_v1_removed() {
  emit destroying();
  this->deleteLater();
}

} // namespace ns::wayland::workspaces
