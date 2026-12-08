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

  Q_PROPERTY(QString identifier READ identifier CONSTANT)
  Q_PROPERTY(
      QString title READ default NOTIFY titleChanged BINDABLE bindableTitle)
  Q_PROPERTY(
      QString appId READ default NOTIFY appIdChanged BINDABLE bindableAppId)

public:
  using handle_t = wayland::toplevels::ToplevelHandle;

  explicit ToplevelInstance(handle_t *handle, QObject *parent = nullptr);

  [[nodiscard]] QBindable<QString> bindableTitle() const;
  [[nodiscard]] QBindable<QString> bindableAppId() const;

public slots:
  void onAtomicUpdate();

signals:
  void titleChanged();
  void appIdChanged();

private:
  handle_t *m_handle;

  Q_OBJECT_BINDABLE_PROPERTY(ToplevelInstance, QString, b_title,
                             &ToplevelInstance::titleChanged)
  Q_OBJECT_BINDABLE_PROPERTY(ToplevelInstance, QString, b_appId,
                             &ToplevelInstance::appIdChanged)
};
} // namespace ns
