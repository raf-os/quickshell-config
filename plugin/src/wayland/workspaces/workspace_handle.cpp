#include "workspace_handle.h"

#include "ns_wayland_workspaces_debug.h"

namespace ns::wayland::workspaces {
WorkspaceHandle::WorkspaceHandle(CompositorData *compositorData)
    : m_compositorData(compositorData) {}

WorkspaceHandle::~WorkspaceHandle() = default;

QBindable<QString> WorkspaceHandle::bindableId() const { return &b_id; }

QBindable<QString> WorkspaceHandle::bindableName() const { return &b_name; }

QBindable<WorkspaceState::Flags> WorkspaceHandle::bindableState() const {
  return &b_state;
}

QBindable<WorkspaceCapabilities::Flags>
WorkspaceHandle::bindableCapabilities() const {
  return &b_capabilities;
}

CompositorSupport WorkspaceHandle::compositorId() const {
  return m_compositorData->current();
}

void WorkspaceHandle::requestActive() {
  if ((b_capabilities.value() & WorkspaceCapabilities::Activate) !=
      WorkspaceCapabilities::Activate)
  {
    qCWarning(NS_LOG_WAYLAND_WORKSPACES)
        << "Unable to activate workspace: no activate capability.";
    return;
  }
  ext_workspace_handle_v1::activate();
  emit activateRequested();
}

void WorkspaceHandle::ext_workspace_handle_v1_id(const QString &id) {
  b_id = id;
}

void WorkspaceHandle::ext_workspace_handle_v1_name(const QString &name) {
  b_name = name;
}

void WorkspaceHandle::ext_workspace_handle_v1_coordinates(
    wl_array *coordinates) {}

void WorkspaceHandle::ext_workspace_handle_v1_state(uint32_t state) {
  b_state = static_cast<WorkspaceState::Flag>(state);
}

void WorkspaceHandle::ext_workspace_handle_v1_capabilities(
    uint32_t capabilities) {
  b_capabilities = static_cast<WorkspaceCapabilities::Flag>(capabilities);
}

void WorkspaceHandle::ext_workspace_handle_v1_removed() {
  emit destroying();

  deleteLater();
}

bool WorkspaceHandle::hasData() const { return m_data.get() != nullptr; }

QObject *WorkspaceHandle::data() { return m_data.get(); }

ICompositorSpecs *WorkspaceHandle::compositorSpecs() const {
  return m_compositorData->specs();
}

} // namespace ns::wayland::workspaces
