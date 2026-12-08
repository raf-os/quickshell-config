#pragma once

#include <QAbstractListModel>
#include <QList>
#include <QObject>
#include <QtQmlIntegration>

#include "shell_global.h"
#include "toplevel_instance.h"

namespace ns::wayland::toplevels {
class ToplevelManager;
}; // namespace ns::wayland::toplevels

namespace ns {
class ToplevelModel : public QAbstractListModel {
  Q_OBJECT
  QML_ELEMENT

  Q_PROPERTY(ns::ShellGlobal *shellGlobal READ shellGlobal WRITE setShellGlobal
                 NOTIFY shellGlobalChanged)

public:
  explicit ToplevelModel(QObject *parent = nullptr);

private:
  ShellGlobal *m_shellGlobal = nullptr;

  QList<ToplevelInstance *> m_toplevels;
};
} // namespace ns
