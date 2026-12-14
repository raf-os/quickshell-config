#pragma once

#include <QObject>
#include <QPointer>
#include <QQmlParserStatus>
#include <QtQmlIntegration>
#include <QtTypes>

#include "shell_global.h"
#include "toplevel_instance.h"
#include "toplevel_model.h"
#include "workspace_instance.h"

namespace ns {
class ActiveToplevelViewer : public QObject, public QQmlParserStatus {
  Q_OBJECT
  QML_ELEMENT
  Q_INTERFACES(QQmlParserStatus)

  Q_PROPERTY(ns::ShellGlobal *shellGlobal READ shellGlobal WRITE setShellGlobal
                 NOTIFY shellGlobalChanged REQUIRED)
  Q_PROPERTY(ns::WorkspaceInstance *workspace READ workspace WRITE setWorkspace
                 NOTIFY workspaceChanged REQUIRED)
  Q_PROPERTY(
      ns::ToplevelInstance *toplevel READ toplevel NOTIFY toplevelChanged)

public:
  explicit ActiveToplevelViewer(QObject *parent = nullptr);

  void classBegin() override {}

  void componentComplete() override;

  ShellGlobal       *shellGlobal();
  void               setShellGlobal(ShellGlobal *value);
  WorkspaceInstance *workspace();
  void               setWorkspace(WorkspaceInstance *value);

  [[nodiscard]] ToplevelInstance *toplevel();

signals:
  void shellGlobalChanged();
  void workspaceChanged();
  void toplevelChanged();

private slots:
  void onToplevelDestroyed();
  void onModelToplevelCreated(qsizetype idx);
  void onModelToplevelRemoved(ToplevelInstance *instance);
  void onModelToplevelMoved(qsizetype from, qsizetype to);

private:
  void connectToModel(AbstractToplevelModel *model);
  void setToplevel(ToplevelInstance *toplevel);

  bool         m_toplevelPerWorkspace = false;
  bool         m_toplevelFocusNotify  = false;
  ShellGlobal *m_shellGlobal          = nullptr;

  QPointer<WorkspaceInstance> m_workspace = nullptr;
  QPointer<ToplevelInstance>  m_toplevel  = nullptr;

  QPointer<AbstractToplevelModel> m_model = nullptr;
};
} // namespace ns
