#pragma once

#include <memory>

#include <QAbstractListModel>
#include <QByteArray>
#include <QHash>
#include <QModelIndex>
#include <QObject>
#include <QPointer>
#include <QQmlParserStatus>
#include <QtQmlIntegration>

#include "screen_info.h"
#include "shell_global.h"
#include "workspace_handle.h"

namespace ns {
// namespace wayland::workspaces {
// class WorkspaceHandle;
// };

namespace QmlWorkspaceCapabilities {
Q_NAMESPACE
QML_NAMED_ELEMENT(WorkspaceCapabilities)
QML_FOREIGN_NAMESPACE(ns::wayland::workspaces::WorkspaceCapabilities)
}; // namespace QmlWorkspaceCapabilities

namespace QmlWorkspaceState {
Q_NAMESPACE
QML_NAMED_ELEMENT(WorkspaceState)
QML_FOREIGN_NAMESPACE(ns::wayland::workspaces::WorkspaceState)
}; // namespace QmlWorkspaceState

struct QmlWorkspaceHandle {
  Q_GADGET
  QML_FOREIGN(ns::wayland::workspaces::WorkspaceHandle)
  QML_NAMED_ELEMENT(Workspace)
  QML_UNCREATABLE("")
};

class WorkspaceModelPrivate;

class WorkspaceModel : public QAbstractListModel {
  Q_OBJECT
  QML_ELEMENT

  Q_PROPERTY(ns::ShellGlobal *shellGlobal READ shellGlobal WRITE setShellGlobal
                 NOTIFY shellGlobalChanged REQUIRED)
  Q_PROPERTY(ns::ScreenInfo *screenFilter READ screenFilter WRITE
                 setScreenFilter NOTIFY screenFilterChanged)

public:
  explicit WorkspaceModel(QObject *parent = nullptr);
  ~WorkspaceModel() override;

  using compare_function_t = bool(wayland::workspaces::WorkspaceHandle *,
                                  wayland::workspaces::WorkspaceHandle *);

  enum Roles { ModelData = Qt::UserRole, Index };

  [[nodiscard]] ShellGlobal *shellGlobal();
  void                       setShellGlobal(ShellGlobal *value);

  [[nodiscard]] ScreenInfo *screenFilter() const;
  void                      setScreenFilter(ScreenInfo *value);

  [[nodiscard]] int rowCount(const QModelIndex &index) const override;
  [[nodiscard]] int columnCount(const QModelIndex &index) const override;

  [[nodiscard]] QHash<int, QByteArray> roleNames() const override;
  [[nodiscard]] QVariant               data(const QModelIndex &index,
                                            int                role) const override;

signals:
  void shellGlobalChanged();
  void screenFilterChanged();

private slots:
  // void onWorkspacesAdded(
  //     const QList<ns::wayland::workspaces::WorkspaceHandle *> &workspaces);
  void
  onWorkspaceDestroyed(ns::wayland::workspaces::WorkspaceHandle *workspace);
  void onWorkspacesCleared();
  void workspacesAtomicUpdate();

private:
  std::unique_ptr<WorkspaceModelPrivate> d;

  ShellGlobal         *m_shellGlobal  = nullptr;
  QPointer<ScreenInfo> m_screenFilter = nullptr;
};

class QmlWorkspaceDynamicAttached : public QObject, public QQmlParserStatus {
  Q_OBJECT
  Q_INTERFACES(QQmlParserStatus)
  QML_ELEMENT

  Q_PROPERTY(ns::wayland::workspaces::WorkspaceHandle *handle READ handle WRITE
                 setHandle NOTIFY handleChanged REQUIRED)

public:
  explicit QmlWorkspaceDynamicAttached(QObject *parent = nullptr);

  void classBegin() override {}

  void componentComplete() override;

  [[nodiscard]] wayland::workspaces::WorkspaceHandle *handle();
  void setHandle(wayland::workspaces::WorkspaceHandle *handle);

signals:
  void handleChanged();

private slots:
  void onDataAttached();

private:
  QPointer<wayland::workspaces::WorkspaceHandle> m_handle        = nullptr;
  bool                                           m_bindingsSetup = false;

  void setupBindings();
};
} // namespace ns
