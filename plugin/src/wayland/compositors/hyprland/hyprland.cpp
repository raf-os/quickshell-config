#include "hyprland.h"

#include <algorithm>
#include <chrono>
#include <utility>

#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QList>
#include <QLoggingCategory>
#include <QScopeGuard>
#include <QtEnvironmentVariables>

#include "gamemode.h"
#include "hypr_monitor.h"
#include "hypr_toplevel.h"
#include "hypr_toplevel_manager.h"
#include "hypr_workspace.h"
#include "hyprland_p.h"
#include "ns_hyprland_debug.h"
#include "screen_info.h"
#include "toplevel_handle.h"
#include "workspace_handle.h"
#include "workspace_manager.h"

namespace ns::wayland::hyprland {
namespace {
static constexpr std::chrono::milliseconds KEYBOARD_SWITCH_COOLDOWN{250};
}

Hyprland::Hyprland(const HyprlandDependencies &dependencies, QObject *parent)
    : QObject(parent), d(std::make_unique<HyprlandPrivate>()) {
  d->workspaceManager    = dependencies.workspaceManager;
  d->shellGlobal         = dependencies.shellGlobal;
  d->gamemodeService     = dependencies.gamemodeService;
  d->toplevelManager     = dependencies.toplevelManager;
  d->hyprToplevelManager = new HyprToplevelMappingManager(this);

  m_kbdCooldownTimer.setInterval(KEYBOARD_SWITCH_COOLDOWN);
  m_kbdCooldownTimer.setSingleShot(true);

  QObject::connect(&m_kbdCooldownTimer, &QTimer::timeout, this,
                   &Hyprland::keyboardSwitchOnCooldownChanged);

  auto his = qEnvironmentVariable("HYPRLAND_INSTANCE_SIGNATURE");
  if (his.isEmpty()) {
    qCWarning(NS_LOG_HYPRLAND) << "Unable to connect to hyprland's sockets as "
                                  "HYPRLAND_INSTANCE_SIGNATURE is unset.";
    return;
  }

  auto runDir  = qEnvironmentVariable("XDG_RUNTIME_DIR");
  auto hyprDir = runDir + "/hypr/" + his;

  if (!QFileInfo(hyprDir).isDir()) {
    hyprDir = "/tmp/hypr/" + his;
  }
  if (!QFileInfo(hyprDir).isDir()) {
    qCWarning(NS_LOG_HYPRLAND) << "Unable to locate hyprland's sockets. "
                                  "Hyprland integration will not work.";
    return;
  }

  m_socketPath = std::move(hyprDir);

  m_hyprctl = new Hyprctl(m_socketPath + "/.socket.sock", this);

  m_events = new HyprEvents(m_socketPath + "/.socket2.sock", this);
  m_events->connect();

  m_hyprConfigs = new HyprConfigs(
      m_hyprctl, dependencies.keyboardLayoutXMLSerializer, this);
  m_hyprConfigs->queryConfigs();

  queryMonitors();

  QObject::connect(m_events, &HyprEvents::configReloaded, m_hyprConfigs,
                   &HyprConfigs::queryConfigs);

  QObject::connect(m_events, &HyprEvents::keyboardLayoutChanged, m_hyprConfigs,
                   &HyprConfigs::onActiveLayoutChanged);

  if (d->shellGlobal) {
    QObject::connect(d->shellGlobal, &ShellGlobal::screensChanged, this,
                     &Hyprland::queryMonitors);
  }

  if (d->gamemodeService) {
    QObject::connect(d->gamemodeService, &services::Gamemode::activeChanged,
                     this, &Hyprland::onGamemodeStateChanged);
    QObject::connect(m_events, &HyprEvents::configReloaded, this,
                     &Hyprland::onGamemodeStateChanged);
  }

  if (d->workspaceManager) {
    QObject::connect(d->workspaceManager,
                     &workspaces::WorkspaceManager::workspacesAdded, this,
                     &Hyprland::onWorkspacesAdded);
    QObject::connect(d->workspaceManager,
                     &workspaces::WorkspaceManager::workspaceRemoved, this,
                     &Hyprland::onWorkspaceRemoved);
    QObject::connect(d->workspaceManager,
                     &workspaces::WorkspaceManager::workspacesCleared, this,
                     &Hyprland::onWorkspacesCleared);

    for (auto &workspace : d->workspaceManager->workspaces()) {
      auto attached = workspace->getData<HyprWorkspaceData>();
      if (!attached) {
        qCFatal(NS_LOG_HYPRLAND)
            << "Unable to attach hyprland-specific workspace data. Either "
               "hyprland libraries were not installed correctly or a "
               "non-hyprland compositor is running.";
      }
    }
  }

  if (d->hyprToplevelManager && d->toplevelManager) {
    for (auto [id, toplevel] :
         d->toplevelManager->toplevels().asKeyValueRange())
    {
      onToplevelAdded(toplevel);
    }
  }
}

Hyprland::~Hyprland() = default;

bool Hyprland::keyboardSwitchOnCooldown() const {
  return m_kbdCooldownTimer.isActive();
}

void Hyprland::applyOptions(const QVariantMap &options) {
  if (!m_hyprctl || options.isEmpty()) return;

  QString req;
  req.reserve(1024);

  std::function<void(const QVariantMap &)> parseNested =
      [&](const QVariantMap &map) {
        req += "{";
        for (auto it = map.cbegin(); it != map.cend(); ++it) {
          QString thisOption;
          thisOption.reserve(128);

          auto parts = it.key().split(':');
          req += parts.join(" = {") + " = ";

          if (it.value().canConvert<QVariantMap>()) {
            parseNested(it.value().toMap());
          } else {
            req += it.value().toString();
          }

          req += QString("}").repeated(parts.size() - 1);

          if (std::distance(it, map.cend()) > 1) {
            req += ", ";
          }
        }
        req += "}";
      };

  parseNested(options);

  QString request = QString("eval hl.config(%1)").arg(req);

  m_hyprctl->call(
      this, request.toUtf8(), [](bool success, const QByteArray &res) {
        if (!success) {
          qCWarning(NS_LOG_HYPRLAND) << "Error applying hyprland options:\n"
                                     << res;
        } else {
          qCDebug(NS_LOG_HYPRLAND) << res;
        }
      });
}

void Hyprland::activateToplevel(quint64 address) {
  if (!m_hyprctl) return;

  m_hyprctl->dispatch(QString("hl.dsp.focus({ window = \"0x%1\"})")
                          .arg(QString::number(address, 16)));
}

void Hyprland::switchKeyboardLayout(const QString &cmd, const QString &device) {
  if (!m_hyprctl || m_kbdCooldownTimer.isActive() ||
      isPending(PendingCall::SwitchKeyboardLayout))
    return;

  setPending(PendingCall::SwitchKeyboardLayout);
  m_kbdCooldownTimer.start();

  const auto command = QString("switchxkblayout %1 %2").arg(device).arg(cmd);

  m_hyprctl->call(this, command.toUtf8(), [this](auto, const auto &) {
    this->setPending(PendingCall::SwitchKeyboardLayout, false);
  });
}

void Hyprland::onWorkspacesAdded(
    const QList<ns::wayland::workspaces::WorkspaceHandle *> &workspaces) {
  for (auto &workspace : workspaces) {
    if (!workspace->hasData()) {
      auto data = workspace->getData<HyprWorkspaceData>();
      if (!data) {
        qCFatal(NS_LOG_HYPRLAND)
            << "Attempted attaching hyprland data to workspace, but hyprland "
               "is not set up as the active compositor!";
      }
    }
  }
  queryWorkspaces();
}

void Hyprland::onWorkspaceRemoved(
    ns::wayland::workspaces::WorkspaceHandle *workspace) {}

void Hyprland::onWorkspacesCleared() {}

void Hyprland::onToplevelAdded(
    ns::wayland::toplevels::ToplevelHandle *toplevel) {
  if (!toplevel->hasData()) {
    auto attached = toplevel->getData<HyprToplevel>();
    if (!attached) {
      qCFatal(NS_LOG_HYPRLAND)
          << "Attempted attaching hyprland data to toplevel, but hyprland "
             "is not set up as the active compositor!";
    }
    attached->setInitialProperties(this, d->hyprToplevelManager, toplevel,
                                   toplevel->object());
    if (attached->isValid()) {
      m_addressMap.insert(attached->address(), attached->parentHandle());

      auto it =
          std::ranges::find(m_pendingWindowAssignments, attached->address(),
                            &OpenWindowAssignment::windowAddress);
      if (it != m_pendingWindowAssignments.end()) {
        // TODO: assign to workspace

        m_pendingWindowAssignments.erase(it);
      }
    } else {
      QObject::connect(attached, &HyprToplevel::toplevelAddressed, this,
                       &Hyprland::onToplevelAddressed,
                       Qt::SingleShotConnection);
    }
  }
}

void Hyprland::onToplevelRemoved(
    ns::wayland::toplevels::ToplevelHandle *toplevel) {
  auto tl = static_cast<ns::wayland::toplevels::ToplevelHandle *>(sender());

  for (auto it = m_addressMap.begin(); it != m_addressMap.end(); it++) {
    if (it.value() == tl) {
      m_addressMap.erase(it);
      break;
    }
  }
}

void Hyprland::onToplevelAddressed(quint64 address) {
  auto tl = static_cast<HyprToplevel *>(sender());

  auto handle = tl->parentHandle();
  m_addressMap.insert(tl->address(), handle);
}

void Hyprland::onGamemodeStateChanged() {
  auto state = d->gamemodeService->bindableActive().value();

  if (state) {
    applyOptions({
        {"animations:enabled", false                                       },
        {"general",
         QVariantMap({{"gaps_in", 0}, {"gaps_out", 0}, {"border_size", 1}})},
        {"decoration",         QVariantMap(
                           {{"shadow:enabled", false},
                            {"blur:enabled", false},
                            {"glow:enabled", false}})}
    });
  } else {
    if (m_hyprctl) {
      m_hyprctl->call(this, "reload", nullptr);
    }
  }
}

void Hyprland::queryClients() {
  if (!m_hyprctl || !d->shellGlobal) return;

  if (isPending(PendingCall::RequestClients)) {
    setQueued(PendingCall::RequestClients, true);
    return;
  }

  setPending(PendingCall::RequestClients, true);

  auto cb = [this](bool success, const QByteArray &data) {
    this->setPending(PendingCall::RequestClients, false);

    auto guard = qScopeGuard([this] {
      if (isQueued(PendingCall::RequestClients)) {
        setQueued(PendingCall::RequestClients, false);
        queryClients();
      }
    });

    if (!success) return;

    QJsonParseError error;
    auto            doc = QJsonDocument::fromJson(data, &error);

    if (error.error != QJsonParseError::NoError) {
      qCWarning(NS_LOG_HYPRLAND)
          << "Error parsing j/clients:" << error.errorString();
      return;
    }

    if (!doc.isArray()) {
      qCWarning(NS_LOG_HYPRLAND)
          << "Invalid json data received from j/clients.";
      return;
    }

    auto rootArray = doc.array();

    for (auto item : rootArray) {
      if (!item.isObject()) continue;

      auto toplevel = item.toObject();

      auto identifier = toplevel.value("stableId").toString();
      if (identifier.isEmpty()) {
        qCDebug(NS_LOG_HYPRLAND)
            << "Hyprland client is missing stableId field, unable to map.";
        continue;
      }

      const auto tmap = d->toplevelManager->toplevels();
      auto       it   = tmap.find(identifier);

      if (it == tmap.end()) continue;
      auto hyprToplevel = it.value()->getData<HyprToplevel>();
      if (!hyprToplevel) continue;

      auto wpobj = toplevel.value("workspace");
      if (wpobj.isObject()) {
        auto workspace = wpobj.toObject();
        auto wpaddr    = workspace.value("address").toString();
        hyprToplevel->setWorkspaceAddress(wpaddr);
      }

      auto isFullscreen = toplevel.value("fullscreen").toBool();
      hyprToplevel->setFullscreen(isFullscreen);
    }
  };
}

void Hyprland::queryMonitors() {
  if (!m_hyprctl || !d->shellGlobal) return;

  if (isPending(PendingCall::RequestMonitors)) {
    m_queuedCalls.set(static_cast<size_t>(PendingCall::RequestMonitors), true);
    return;
  }

  setPending(PendingCall::RequestMonitors, true);

  auto cb = [this](bool success, const QByteArray &data) {
    this->setPending(PendingCall::RequestMonitors, false);

    if (!success) {
      return;
    }

    QJsonParseError error;
    auto            doc = QJsonDocument::fromJson(data, &error);

    if (error.error != QJsonParseError::NoError) {
      qCWarning(NS_LOG_HYPRLAND)
          << "Error parsing j/devices:" << error.errorString();
      return;
    }

    if (!doc.isArray()) {
      qCWarning(NS_LOG_HYPRLAND)
          << "Invalid json data received from j/devices.";
      return;
    }

    auto rootArray = doc.array();
    auto screens   = d->shellGlobal->screens();

    for (auto mon : rootArray) {
      if (!mon.isObject()) continue;

      auto monitor = mon.toObject();
      auto serial  = monitor.value("serial").toString();

      if (serial.isEmpty()) continue;

      auto it = std::ranges::find_if(screens.begin(), screens.end(),
                                     [&serial](ScreenInfo *screenInfo) {
                                       return screenInfo->serial() == serial;
                                     });

      if (it == screens.end()) {
        qCDebug(NS_LOG_HYPRLAND)
            << "Unable to match screen with serial" << serial;
        continue;
      }

      auto sData = (*it)->getData<HyprScreenData>();
      if (!sData) {
        qCFatal(NS_LOG_HYPRLAND)
            << "Unable to cast screen data to HyprScreenData!";
      }

      auto mId = monitor.value("id").toInteger();
      sData->bindableId().setValue(static_cast<int>(mId));
    }

    if (m_queuedCalls.test(static_cast<size_t>(PendingCall::RequestDevices))) {
      m_queuedCalls.set(static_cast<size_t>(PendingCall::RequestDevices),
                        false);
      this->queryMonitors();
    }
  };
}

void Hyprland::queryWorkspaces() {
  if (!m_hyprctl || !d->workspaceManager) return;

  if (isPending(PendingCall::RequestWorkspaces)) {
    setQueued(PendingCall::RequestWorkspaces);
    return;
  }

  setPending(PendingCall::RequestWorkspaces);

  auto cb = [this](bool success, const QByteArray &result) {
    this->setPending(PendingCall::RequestWorkspaces, false);
    auto guard = qScopeGuard([this] {
      if (isQueued(PendingCall::RequestWorkspaces)) {
        setQueued(PendingCall::RequestWorkspaces, false);
        queryWorkspaces();
      }
    });

    if (!success) return;

    QJsonParseError error;
    auto            doc = QJsonDocument::fromJson(result, &error);

    if (error.error != QJsonParseError::NoError) {
      qCWarning(NS_LOG_HYPRLAND)
          << "Error parsing j/workspaces:" << error.errorString();
      return;
    }

    if (!doc.isArray()) {
      qCWarning(NS_LOG_HYPRLAND)
          << "Invalid json data received from j/workspaces.";
      return;
    }

    auto rootArray  = doc.array();
    auto workspaces = d->workspaceManager->workspaces();

    for (auto w : rootArray) {
      if (!w.isObject()) continue;

      auto workspace = w.toObject();

      if (!workspace.contains("id")) continue;

      auto id = workspace.value("id").toInteger(-1);

      if (id == -1) continue;

      auto it = std::ranges::find_if(
          workspaces, [&id](workspaces::WorkspaceHandle *handle) {
            if (handle->coordinates().size() == 0) return false;
            return std::cmp_equal(handle->coordinates().at(0), id);
          });

      if (it == workspaces.end()) continue;

      auto address = workspace.value("address").toString();

      auto wData = (*it)->getData<HyprWorkspaceData>();
      if (!wData) {
        qCFatal(NS_LOG_HYPRLAND)
            << "Unable to cast workspace data to HyprWorkspaceData!";
      }

      wData->bindableId().setValue(static_cast<int>(id));

      auto hasFullscreen = workspace.value("hasFullscreen").toBool();
      wData->bindableHasFullscreen().setValue(hasFullscreen);

      bool ok = false;
      auto lastWindowAddress =
          workspace.value("lastWindow").toString().toLongLong(&ok, 16);
      if (ok) {
        wData->bindableLastWindowAddress().setValue(lastWindowAddress);
      }
    }
  };
}

bool Hyprland::isPending(PendingCall value) {
  return m_pendingCalls.test(static_cast<size_t>(value));
}

void Hyprland::setPending(PendingCall value, bool on) {
  m_pendingCalls.set(static_cast<size_t>(value), on);
}

bool Hyprland::isQueued(PendingCall value) {
  return m_queuedCalls.test(static_cast<size_t>(value));
}

void Hyprland::setQueued(PendingCall value, bool on) {
  m_pendingCalls.set(static_cast<size_t>(value), on);
}
} // namespace ns::wayland::hyprland
