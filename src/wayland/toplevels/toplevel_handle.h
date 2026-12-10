#pragma once

#include <memory>

#include <QObject>
#include <QtWaylandClient>

#include "itoplevel_interface.h"
#include "qwayland-ext-foreign-toplevel-list-v1.h"

namespace ns::wayland::toplevels {
class ToplevelHandle : public QObject,
                       public QtWayland::ext_foreign_toplevel_handle_v1 {
  Q_OBJECT

public:
  explicit ToplevelHandle(QObject *parent = nullptr);
  explicit ToplevelHandle(::ext_foreign_toplevel_handle_v1 *handle,
                          QObject                          *parent = nullptr);
  ~ToplevelHandle() override;

  [[nodiscard]] bool ready() const;
  void               setReady(bool value);

  [[nodiscard]] QString title() const;
  [[nodiscard]] QString appId() const;
  [[nodiscard]] QString identifier() const;

  [[nodiscard]] bool hasData() const;

  void ext_foreign_toplevel_handle_v1_closed() override;
  void ext_foreign_toplevel_handle_v1_done() override;
  void ext_foreign_toplevel_handle_v1_title(const QString &title) override;
  void ext_foreign_toplevel_handle_v1_app_id(const QString &appId) override;
  void
  ext_foreign_toplevel_handle_v1_identifier(const QString &identifier) override;

  Q_INVOKABLE void activate();

  template <typename T>
    requires std::is_base_of_v<IToplevelInterface, T>
  T *getData() {
    if (!m_interface) {
      m_interface = std::make_unique<T>();
      emit dataAttached();
    }
    T *cast = qobject_cast<T *>(m_interface->toQObject());
    if (!cast) return nullptr;
    return cast;
  }

signals:
  void atomicUpdate();
  void dataAttached();

private:
  std::unique_ptr<IToplevelInterface> m_interface = nullptr;
  bool                                m_ready     = false;

  QString m_title;
  QString m_appId;
  QString m_identifier;
};
} // namespace ns::wayland::toplevels
