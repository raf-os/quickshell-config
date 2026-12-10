#pragma once

#include <QObject>
#include <QProperty>
#include <QtQmlIntegration>

namespace ns::wayland::toplevels {
class ToplevelHandle;
}; // namespace ns::wayland::toplevels

namespace ns {
class ToplevelInstance : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("")

  Q_MOC_INCLUDE("toplevel_handle.h")

  Q_PROPERTY(QString identifier READ identifier CONSTANT)
  Q_PROPERTY(bool hasInterface READ default NOTIFY hasInterfaceChanged BINDABLE
                 bindableHasInterface)
  Q_PROPERTY(
      QString title READ default NOTIFY titleChanged BINDABLE bindableTitle)
  Q_PROPERTY(
      QString appId READ default NOTIFY appIdChanged BINDABLE bindableAppId)

public:
  using handle_t = wayland::toplevels::ToplevelHandle;

  explicit ToplevelInstance(handle_t *handle, QObject *parent = nullptr);

  [[nodiscard]] handle_t *waylandHandle();

  [[nodiscard]] QString            identifier() const;
  [[nodiscard]] QBindable<QString> bindableTitle() const;
  [[nodiscard]] QBindable<QString> bindableAppId() const;
  [[nodiscard]] QBindable<bool>    bindableHasInterface();

  Q_INVOKABLE void activate();

public slots:
  void onAtomicUpdate();

signals:
  void titleChanged();
  void appIdChanged();
  void hasInterfaceChanged();

private:
  handle_t *m_handle;
  QString   m_identifier;

  Q_OBJECT_BINDABLE_PROPERTY(ToplevelInstance, QString, b_title,
                             &ToplevelInstance::titleChanged)
  Q_OBJECT_BINDABLE_PROPERTY(ToplevelInstance, QString, b_appId,
                             &ToplevelInstance::appIdChanged)
  Q_OBJECT_BINDABLE_PROPERTY(ToplevelInstance, bool, b_hasInterface,
                             &ToplevelInstance::hasInterfaceChanged)
};
} // namespace ns
