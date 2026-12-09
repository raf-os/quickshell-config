#include "hypr_workspace.h"

namespace ns::wayland::hyprland {
[[nodiscard]] QObject *HyprWorkspaceData::qobject() {
  return qobject_cast<QObject *>(this);
}

int HyprWorkspaceData::propCount() const {
  return static_cast<int>(ExportedProps::PROPS_MAX);
}

QVariant HyprWorkspaceData::varAt(qsizetype idx) const {
  using enum ExportedProps;
  switch (static_cast<ExportedProps>(idx)) {
  case Id:            return QVariant::fromValue(b_id.value());
  case HasFullscreen: return QVariant::fromValue(b_hasFullscreen.value());
  case LastWindowAddress:
    return QVariant::fromValue(b_lastWindowAddress.value());
  default: return QVariant();
  }
}

QBindable<int> HyprWorkspaceData::bindableId() const { return &b_id; }

QBindable<quint64> HyprWorkspaceData::bindableLastWindowAddress() const {
  return &b_lastWindowAddress;
}

QBindable<bool> HyprWorkspaceData::bindableHasFullscreen() const {
  return &b_hasFullscreen;
}

void HyprWorkspaceData::attachToplevel(HyprToplevel *toplevel) {}

void HyprWorkspaceData::detachToplevel(HyprToplevel *toplevel) {}

void HyprWorkspaceData::onToplevelDestroyed() {}

} // namespace ns::wayland::hyprland
