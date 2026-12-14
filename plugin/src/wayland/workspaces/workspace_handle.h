#pragma once

#include <cstdint>

#include <QList>
#include <QObject>
#include <QProperty>
#include <QtQmlIntegration>

#include "compositor_support.h"
#include "ns_wayland_workspaces_export.h"
#include "qwayland-ext-workspace-v1.h"
#include "workspace_enums.h"

namespace ns::wayland::toplevels {
class ToplevelHandle;
}

namespace ns::wayland::workspaces {

class NS_WAYLAND_WORKSPACES_EXPORT WorkspaceHandle
    : public QObject,
      public QtWayland::ext_workspace_handle_v1 {
  Q_OBJECT

public:
  explicit WorkspaceHandle(CompositorData *compositorData);
  ~WorkspaceHandle() override;

  [[nodiscard]] CompositorSupport compositorId() const;
  void                            requestActive();

  [[nodiscard]] QString                      id() const;
  [[nodiscard]] QString                      name() const;
  [[nodiscard]] WorkspaceState::Flags        state() const;
  [[nodiscard]] WorkspaceCapabilities::Flags capabilities() const;
  [[nodiscard]] QList<uint32_t>              coordinates() const;

  void ext_workspace_handle_v1_id(const QString &id) override;
  void ext_workspace_handle_v1_name(const QString &name) override;
  void ext_workspace_handle_v1_coordinates(wl_array *coordinates) override;
  void ext_workspace_handle_v1_state(uint32_t state) override;
  void ext_workspace_handle_v1_capabilities(uint32_t capabilities) override;
  void ext_workspace_handle_v1_removed() override;

  [[nodiscard]] ICompositorSpecs *compositorSpecs() const;

  [[nodiscard]] QList<::wl_output *> outputs() const;
  void                               clearOutputs();
  void                               appendOutput(::wl_output *output);

signals:
  void outputsChanged(); // manually emitted
  void activateRequested();
  void destroying();

private:
  CompositorData *m_compositorData;

  QList<::wl_output *> m_outputs;

  QString                      m_id;
  QString                      m_name;
  WorkspaceState::Flags        m_state        = WorkspaceState::None;
  WorkspaceCapabilities::Flags m_capabilities = WorkspaceCapabilities::None;
  QList<uint32_t>              m_coordinates;
};
} // namespace ns::wayland::workspaces
