#pragma once

#include <QObject>
#include <QProperty>
#include <QtTypes>

#include "iworkspace_data.h"

namespace ns::wayland::hyprland {
class HyprWorkspaceData : public QObject, public IWorkspaceData {
  Q_OBJECT
  Q_INTERFACES(ns::IWorkspaceData)

  Q_PROPERTY(bool hasFullscreen READ default NOTIFY hasFullscreenChanged
                 BINDABLE bindableHasFullscreen)
  Q_PROPERTY(int hypr_id READ default NOTIFY idChanged BINDABLE bindableId)
  Q_PROPERTY(int monitorId READ default NOTIFY monitorIdChanged BINDABLE
                 bindableMonitorId)
  Q_PROPERTY(quint64 lastWindowAddress READ default NOTIFY
                 lastWindowAddressChanged BINDABLE bindableLastWindowAddress)

public:
  ~HyprWorkspaceData() override = default;

  enum class ExportedProps : uint8_t {
    Id,
    MonitorId,
    HasFullscreen,
    LastWindowAddress,
    PROPS_MAX
  };

  [[nodiscard]] constexpr CompositorSupport compositorId() const override {
    return CompositorSupport::Hyprland;
  }

  [[nodiscard]] QObject *qobject() override;
  [[nodiscard]] int      propCount() const override;
  [[nodiscard]] QVariant varAt(qsizetype idx) const override;

  [[nodiscard]] QBindable<int>     bindableId() const;
  [[nodiscard]] QBindable<int>     bindableMonitorId() const;
  [[nodiscard]] QBindable<quint64> bindableLastWindowAddress() const;
  [[nodiscard]] QBindable<bool>    bindableHasFullscreen() const;

signals:
  void idChanged();
  void monitorIdChanged();
  void lastWindowAddressChanged();
  void hasFullscreenChanged();

private:
#define BPROP(Type, Name)                                                      \
  Q_OBJECT_BINDABLE_PROPERTY(HyprWorkspaceData, Type, b_##Name,                \
                             &HyprWorkspaceData::Name##Changed)

  BPROP(bool, hasFullscreen)
  BPROP(int, id)
  BPROP(int, monitorId)
  BPROP(quint64, lastWindowAddress)
#undef BPROP
};
} // namespace ns::wayland::hyprland
