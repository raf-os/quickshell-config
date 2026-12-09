#pragma once

#include <QAbstractListModel>
#include <QList>
#include <QObject>
#include <QtQmlIntegration>

#include "toplevel_instance.h"

namespace ns::wayland::toplevels {
class ToplevelManager;
class ToplevelHandle;
}; // namespace ns::wayland::toplevels

namespace ns {
class AbstractToplevelModel : public QAbstractListModel {
  Q_OBJECT
  QML_NAMED_ELEMENT(ToplevelModel)
  QML_UNCREATABLE("")

public:
  using handle_t = ns::wayland::toplevels::ToplevelHandle;

  explicit AbstractToplevelModel(QObject *parent = nullptr)
      : QAbstractListModel(parent) {}

  [[nodiscard]] int rowCount(const QModelIndex &idx) const override;

public slots:
  void insertToplevel(handle_t *handle);
  void removeToplevel(handle_t *handle);

private slots:
  void onToplevelDestroyed();

private:
  QList<ToplevelInstance *> m_toplevels;
};

class ToplevelModel : public AbstractToplevelModel {
  Q_OBJECT
  QML_NAMED_ELEMENT(GlobalToplevelModel)
  QML_UNCREATABLE("Provided by ShellGlobal")

public:
  explicit ToplevelModel(wayland::toplevels::ToplevelManager *manager,
                         QObject                             *parent = nullptr);

private:
  wayland::toplevels::ToplevelManager *m_manager = nullptr;
};
} // namespace ns
