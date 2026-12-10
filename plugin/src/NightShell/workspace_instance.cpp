#include "workspace_instance.h"

#include <QScopedPropertyUpdateGroup>

#include "workspace_handle.h"

namespace ns {
WorkspaceInstance::WorkspaceInstance(handle_t *handle, QObject *parent)
    : QObject(parent), m_handle(handle) {
  QObject::connect(handle, &QObject::destroyed, this,
                   &WorkspaceInstance::deleteLater);
  QObject::connect(handle, &handle_t::outputsChanged, this,
                   &WorkspaceInstance::screensChanged);
}

void WorkspaceInstance::activate() { m_handle->requestActive(); }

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

QList<ScreenInfo *> WorkspaceInstance::screens() const { return m_screens; }

void WorkspaceInstance::appendScreen(ScreenInfo *screen) {
  if (!m_screens.contains(screen)) {
    m_screens.append(screen);
  }
}

void WorkspaceInstance::clearScreens() { m_screens.clear(); }

void WorkspaceInstance::atomicUpdate() {
  QScopedPropertyUpdateGroup scope;

  b_id       = m_handle->id();
  b_name     = m_handle->name();
  b_isActive = m_handle->state().testFlag(ns::WorkspaceState::Active);
  b_isUrgent = m_handle->state().testFlag(ns::WorkspaceState::Urgent);
  b_hidden   = m_handle->state().testFlag(ns::WorkspaceState::Hidden);
  b_canActivate =
      m_handle->capabilities().testFlag(ns::WorkspaceCapabilities::Activate);
}
} // namespace ns
