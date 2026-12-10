#pragma once

#include <QObject>
#include <QProperty>
#include <QtQmlIntegration>

#include "screen_info.h"

namespace ns {
namespace wayland::workspaces {
class WorkspaceHandle;
}

class WorkspaceInstance : public QObject {
  Q_OBJECT
  QML_NAMED_ELEMENT(Workspace)
  QML_UNCREATABLE("")

  Q_MOC_INCLUDE("workspace_handle.h")

  Q_PROPERTY(QString id READ id NOTIFY idChanged)
  Q_PROPERTY(QString name READ name NOTIFY nameChanged)
  Q_PROPERTY(bool isActive READ isActive NOTIFY isActiveChanged)
  Q_PROPERTY(bool isUrgent READ isUrgent NOTIFY isUrgentChanged)
  Q_PROPERTY(bool hidden READ hidden NOTIFY hiddenChanged)
  Q_PROPERTY(bool canActivate READ canActivate NOTIFY canActivateChanged)

public:
  using handle_t = ns::wayland::workspaces::WorkspaceHandle;

  explicit WorkspaceInstance(handle_t *handle, QObject *parent = nullptr);

  Q_INVOKABLE void activate();

  [[nodiscard]] QString id() const;
  [[nodiscard]] QString name() const;
  [[nodiscard]] bool    isActive() const;
  [[nodiscard]] bool    isUrgent() const;
  [[nodiscard]] bool    hidden() const;
  [[nodiscard]] bool    canActivate() const;

  [[nodiscard]] handle_t *workspaceHandle();

  QList<ScreenInfo *> screens() const;
  void                appendScreen(ScreenInfo *screen);
  void                clearScreens();

public slots:
  void atomicUpdate();

signals:
  void idChanged();
  void nameChanged();
  void isActiveChanged();
  void isUrgentChanged();
  void hiddenChanged();
  void canActivateChanged();
  void screensChanged();

private:
  handle_t           *m_handle = nullptr;
  QList<ScreenInfo *> m_screens;

  Q_OBJECT_BINDABLE_PROPERTY(WorkspaceInstance, QString, b_id,
                             &WorkspaceInstance::idChanged)
  Q_OBJECT_BINDABLE_PROPERTY(WorkspaceInstance, QString, b_name,
                             &WorkspaceInstance::nameChanged)
  Q_OBJECT_BINDABLE_PROPERTY(WorkspaceInstance, bool, b_isActive,
                             &WorkspaceInstance::isActiveChanged)
  Q_OBJECT_BINDABLE_PROPERTY(WorkspaceInstance, bool, b_isUrgent,
                             &WorkspaceInstance::isUrgentChanged)
  Q_OBJECT_BINDABLE_PROPERTY(WorkspaceInstance, bool, b_hidden,
                             &WorkspaceInstance::hiddenChanged)
  Q_OBJECT_BINDABLE_PROPERTY(WorkspaceInstance, bool, b_canActivate,
                             &WorkspaceInstance::canActivateChanged)
};
} // namespace ns
