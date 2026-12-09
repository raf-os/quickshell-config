#pragma once

#include <bitset>
#include <cstdint>
#include <memory>

#include <QHash>
#include <QList>
#include <QObject>
#include <QProperty>
#include <QString>
#include <QTimer>
#include <QVariantMap>
#include <QtQmlIntegration>

#include "hypr_configs.h"
#include "hyprctl.h"
#include "hyprevents.h"

// Forward declaring all dependency injections
namespace ns {
namespace utils {
class KeyboardLayoutXMLSerializer;
}

namespace services {
class Gamemode;
};

namespace wayland::toplevels {
class ToplevelManager;
class ToplevelHandle;
} // namespace wayland::toplevels

namespace wayland::workspaces {
class WorkspaceManager;
class WorkspaceHandle;
} // namespace wayland::workspaces

class ShellGlobal;
} // namespace ns

namespace ns::wayland::hyprland {
class HyprToplevelMappingManager;

struct HyprlandDependencies {
  ns::ShellGlobal                           *shellGlobal              = nullptr;
  ns::wayland::workspaces::WorkspaceManager *workspaceManager         = nullptr;
  ns::wayland::toplevels::ToplevelManager   *toplevelManager          = nullptr;
  ns::utils::KeyboardLayoutXMLSerializer *keyboardLayoutXMLSerializer = nullptr;
  ns::services::Gamemode                 *gamemodeService             = nullptr;
};

struct OpenWindowAssignment {
  quint64 windowAddress;
  QString workspaceAddress;
};

class HyprlandPrivate;

class Hyprland : public QObject {
  Q_MOC_INCLUDE("workspace_manager.h")
  Q_OBJECT
  QML_ELEMENT
  QML_SINGLETON
  QML_UNCREATABLE("Singleton must be provided by C++")

  Q_PROPERTY(bool keyboardSwitchOnCooldown READ keyboardSwitchOnCooldown NOTIFY
                 keyboardSwitchOnCooldownChanged)

public:
  explicit Hyprland(const HyprlandDependencies &dependencies,
                    QObject                    *parent = nullptr);
  ~Hyprland() override;

  enum class PendingCall : uint8_t {
    SwitchKeyboardLayout,
    RequestDevices,
    RequestClients,
    RequestWorkspaces,
    RequestMonitors,
    PENDING_CALL_MAX
  };

  [[nodiscard]] bool keyboardSwitchOnCooldown() const;

  Q_INVOKABLE void applyOptions(const QVariantMap &options);

  void activateToplevel(quint64 address);

public slots:
  void switchKeyboardLayout(const QString &cmd,
                            const QString &device = "current");

signals:
  void keyboardSwitchOnCooldownChanged();

private slots:
  void onWorkspacesAdded(
      const QList<ns::wayland::workspaces::WorkspaceHandle *> &workspaces);
  void onWorkspaceRemoved(ns::wayland::workspaces::WorkspaceHandle *workspace);
  void onWorkspacesCleared();

  void onToplevelAdded(ns::wayland::toplevels::ToplevelHandle *toplevel);
  void onToplevelRemoved(ns::wayland::toplevels::ToplevelHandle *toplevel);
  void onToplevelAddressed(quint64 address);

  void onGamemodeStateChanged();

  void queryClients();
  void queryMonitors();
  void queryWorkspaces();

private:
  using pending_bitset_t =
      std::bitset<static_cast<size_t>(PendingCall::PENDING_CALL_MAX)>;

  [[nodiscard]] bool isPending(PendingCall value);
  void               setPending(PendingCall value, bool on = true);

  [[nodiscard]] bool isQueued(PendingCall value);
  void               setQueued(PendingCall value, bool on = true);

  std::unique_ptr<HyprlandPrivate> d;

  QString                                     m_socketPath;
  QTimer                                      m_kbdCooldownTimer;
  QHash<quint64, toplevels::ToplevelHandle *> m_addressMap;
  QList<OpenWindowAssignment>                 m_pendingWindowAssignments;

  Hyprctl     *m_hyprctl     = nullptr;
  HyprEvents  *m_events      = nullptr;
  HyprConfigs *m_hyprConfigs = nullptr;

  pending_bitset_t m_pendingCalls;
  pending_bitset_t m_queuedCalls;
};
} // namespace ns::wayland::hyprland
