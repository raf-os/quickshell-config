#include "workspace_instance.h"

#include <QScopedPropertyUpdateGroup>

#include "workspace_handle.h"

namespace ns {
WorkspaceInstance::WorkspaceInstance(handle_t *handle, QObject *parent)
    : QObject(parent), m_handle(handle) {
  QObject::connect(handle, &QObject::destroyed, this,
                   &WorkspaceInstance::deleteLater);

  atomicUpdate();
}

QString WorkspaceInstance::id() const { return b_id.value(); }

QString WorkspaceInstance::name() const { return b_name.value(); }

bool WorkspaceInstance::isActive() const { return b_isActive.value(); }

bool WorkspaceInstance::isUrgent() const { return b_isUrgent.value(); }

bool WorkspaceInstance::hidden() const { return b_hidden.value(); }

[[nodiscard]] bool WorkspaceInstance::canActivate() const {
  return b_canActivate.value();
}

WorkspaceInstance::handle_t *WorkspaceInstance::workspaceHandle() {
  return m_handle;
}

void WorkspaceInstance::atomicUpdate() {
  QScopedPropertyUpdateGroup scope;

  b_id   = m_handle->bindableId().value();
  b_name = m_handle->bindableName().value();
  b_isActive =
      m_handle->bindableState().value().testFlag(ns::WorkspaceState::Active);
  b_isUrgent =
      m_handle->bindableState().value().testFlag(ns::WorkspaceState::Urgent);
  b_hidden =
      m_handle->bindableState().value().testFlag(ns::WorkspaceState::Hidden);
  b_canActivate = m_handle->bindableCapabilities().value().testFlag(
      ns::WorkspaceCapabilities::Activate);
};
} // namespace ns
