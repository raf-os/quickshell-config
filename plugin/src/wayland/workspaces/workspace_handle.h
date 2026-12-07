#pragma once

#include <cstdint>
#include <memory>
#include <type_traits>

#include <QList>
#include <QObject>
#include <QProperty>
#include <QtQmlIntegration>

#include "compositor_support.h"
#include "iworkspace_data.h"
#include "ns_wayland_workspaces_export.h"
#include "qwayland-ext-workspace-v1.h"
#include "workspace_enums.h"

namespace ns::wayland::workspaces {
// namespace WorkspaceState {
// Q_NAMESPACE_EXPORT(NS_WAYLAND_WORKSPACES_EXPORT)
//
// enum Enum : uint32_t {
//   Error  = 0,
//   Active = 1 << 0,
//   Urgent = 1 << 1,
//   Hidden = 1 << 2
// };
//
// Q_ENUM_NS(Enum)
// }; // namespace WorkspaceState
//
// namespace WorkspaceCapabilities {
// Q_NAMESPACE_EXPORT(NS_WAYLAND_WORKSPACES_EXPORT)
//
// enum Enum : uint32_t {
//   None       = 0,
//   Activate   = 1 << 0,
//   Deactivate = 1 << 1,
//   Remove     = 1 << 2,
//   Assign     = 1 << 3
// };
//
// Q_ENUM_NS(Enum)
// }; // namespace WorkspaceCapabilities

class NS_WAYLAND_WORKSPACES_EXPORT WorkspaceHandle
    : public QObject,
      public QtWayland::ext_workspace_handle_v1 {
  Q_OBJECT

  Q_PROPERTY(QString id READ default NOTIFY idChanged BINDABLE bindableId)
  Q_PROPERTY(QString name READ default NOTIFY nameChanged BINDABLE bindableName)
  Q_PROPERTY(ns::WorkspaceState::Flags state READ default NOTIFY stateChanged
                 BINDABLE bindableState)
  Q_PROPERTY(ns::WorkspaceCapabilities::Flags capabilities READ default NOTIFY
                 capabilitiesChanged BINDABLE bindableCapabilities)

public:
  explicit WorkspaceHandle(CompositorData *compositorData);
  ~WorkspaceHandle() override;

  [[nodiscard]] QBindable<QString>               bindableId() const;
  [[nodiscard]] QBindable<QString>               bindableName() const;
  [[nodiscard]] QBindable<WorkspaceState::Flags> bindableState() const;
  [[nodiscard]] QBindable<WorkspaceCapabilities::Flags>
  bindableCapabilities() const;

  Q_INVOKABLE CompositorSupport compositorId() const;
  Q_INVOKABLE void              requestActive();

  void ext_workspace_handle_v1_id(const QString &id) override;
  void ext_workspace_handle_v1_name(const QString &name) override;
  void ext_workspace_handle_v1_coordinates(wl_array *coordinates) override;
  void ext_workspace_handle_v1_state(uint32_t state) override;
  void ext_workspace_handle_v1_capabilities(uint32_t capabilities) override;
  void ext_workspace_handle_v1_removed() override;

  [[nodiscard]] bool              hasData() const;
  [[nodiscard]] QObject          *data();
  [[nodiscard]] ICompositorSpecs *compositorSpecs() const;

  template <typename T>
    requires std::is_base_of_v<IWorkspaceData, T>
  T *getData() {
    if (!m_data) {
      m_data = std::make_unique<T>();
      emit attachedData();
    }
    T *cast = qobject_cast<T *>(m_data.get());
    if (!cast) return nullptr;
    return cast;
  }

signals:
  void activateRequested();
  void attachedData();
  void destroying();
  void idChanged();
  void nameChanged();
  void stateChanged();
  void capabilitiesChanged();

private:
  CompositorData *m_compositorData;

  std::unique_ptr<QObject> m_data = nullptr;
  QList<::wl_output *>     m_outputs;

  Q_OBJECT_BINDABLE_PROPERTY(WorkspaceHandle, QString, b_id,
                             &WorkspaceHandle::idChanged)
  Q_OBJECT_BINDABLE_PROPERTY(WorkspaceHandle, QString, b_name,
                             &WorkspaceHandle::nameChanged)
  Q_OBJECT_BINDABLE_PROPERTY(WorkspaceHandle, WorkspaceState::Flags, b_state,
                             &WorkspaceHandle::stateChanged)
  Q_OBJECT_BINDABLE_PROPERTY(WorkspaceHandle, WorkspaceCapabilities::Flags,
                             b_capabilities,
                             &WorkspaceHandle::capabilitiesChanged)
};
} // namespace ns::wayland::workspaces
