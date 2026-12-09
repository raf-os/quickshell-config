#include "hypr_toplevel.h"

#include "hypr_toplevel_manager.h"
#include "hyprland.h"
#include "toplevel_handle.h"

namespace ns::wayland::hyprland {
QObject *HyprToplevel::toQObject() { return qobject_cast<QObject *>(this); }

void HyprToplevel::activate() {
  if (isValid()) {
    m_hyprland->activateToplevel(m_address);
  }
}

toplevels::ToplevelHandle *HyprToplevel::parentHandle() { return m_toplevel; }

quint64 HyprToplevel::address() const { return m_address; }

void HyprToplevel::setInitialProperties(
    Hyprland *hyprSingleton, HyprToplevelMappingManager *toplevelManager,
    toplevels::ToplevelHandle        *toplevel,
    ::ext_foreign_toplevel_handle_v1 *handle) {
  m_hyprland = hyprSingleton;
  m_manager  = toplevelManager;
  m_toplevel = toplevel;
  m_handle   = handle;

  if (toplevelManager) {
    toplevelManager->tryMap(handle, this, &HyprToplevel::on_mapping_success,
                            &HyprToplevel::on_mapping_fail);
  }
}

bool HyprToplevel::isValid() const { return b_isValid.value(); }

bool HyprToplevel::fullscreen() const { return b_fullscreen.value(); }

void HyprToplevel::setFullscreen(bool value) { b_fullscreen = value; }

QString HyprToplevel::workspaceAddress() const {
  return b_workspaceAddress.value();
}

void HyprToplevel::setWorkspaceAddress(const QString &value) {
  b_workspaceAddress = value;
}

void HyprToplevel::on_mapping_fail(void *data) {
  auto self = static_cast<HyprToplevel *>(data);

  self->b_isValid = false;
}

void HyprToplevel::on_mapping_success(void *data, quint64 address) {
  auto self = static_cast<HyprToplevel *>(data);

  self->m_address = address;
  self->b_isValid = true;

  emit self->toplevelAddressed(address);
}

} // namespace ns::wayland::hyprland
