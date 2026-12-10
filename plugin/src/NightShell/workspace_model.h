#pragma once

#include <QAbstractListModel>
#include <QByteArray>
#include <QHash>
#include <QModelIndex>
#include <QObject>
#include <QPointer>
#include <QQmlParserStatus>
#include <QtQmlIntegration>

#include "screen_info.h"
#include "workspace_enums.h"
#include "workspace_instance.h"

namespace ns {
namespace wayland::workspaces {
class WorkspaceHandle;
class WorkspaceManager;
} // namespace wayland::workspaces

namespace QmlWorkspaceCapabilities {
Q_NAMESPACE
QML_NAMED_ELEMENT(WorkspaceCapabilities)
QML_FOREIGN_NAMESPACE(ns::WorkspaceCapabilities)
}; // namespace QmlWorkspaceCapabilities

namespace QmlWorkspaceState {
Q_NAMESPACE
QML_NAMED_ELEMENT(WorkspaceState)
QML_FOREIGN_NAMESPACE(ns::WorkspaceState)
}; // namespace QmlWorkspaceState

// struct QmlWorkspaceHandle {
//   Q_GADGET
//   QML_FOREIGN(ns::wayland::workspaces::WorkspaceHandle)
//   QML_NAMED_ELEMENT(WorkspaceInstance)
//   QML_UNCREATABLE("")
// };

namespace WorkspacePropChange {
enum Flag { None = 0, Screens = 1 << 0 };

Q_DECLARE_FLAGS(Flags, Flag)
Q_DECLARE_OPERATORS_FOR_FLAGS(Flags)
}; // namespace WorkspacePropChange

class AbstractToplevelModel;
class WorkspaceModelPrivate;

class WorkspaceSortererBase : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Use derived classes")

  Q_PROPERTY(SortOrder order READ order WRITE setOrder NOTIFY methodChanged)

public:
  enum SortOrder { Ascending, Descending };
  Q_ENUM(SortOrder)

  virtual bool compare(WorkspaceInstance *lhs, WorkspaceInstance *rhs) const {
    return false;
  }

  [[nodiscard]] SortOrder order() const { return m_order; }

  void setOrder(SortOrder value) {
    if (m_order == value) return;
    m_order = value;
    emit methodChanged();
  }

signals:
  void methodChanged();

private:
  SortOrder m_order = SortOrder::Ascending;
};

class WorkspaceSortererAlphabetical : public WorkspaceSortererBase {
  Q_OBJECT
  QML_ELEMENT

  Q_PROPERTY(SortRole role READ role WRITE setRole NOTIFY roleChanged)

public:
  enum SortRole { Id, Name };
  Q_ENUM(SortRole)

  [[nodiscard]] SortRole role() const { return m_role; }

  void setRole(SortRole value) {
    if (m_role == value) return;
    m_role = value;
    emit methodChanged();
  }

  bool compare(WorkspaceInstance *lhs, WorkspaceInstance *rhs) const override {
    bool cmp = false;
    switch (m_role) {
    case Id:   cmp = lhs->id().localeAwareCompare(rhs->id()) < 0; break;
    case Name: cmp = lhs->name().localeAwareCompare(rhs->name()) < 0; break;
    }
    return (order() == WorkspaceSortererBase::Ascending) ? cmp : !cmp;
  }

signals:
  void roleChanged(); // dummy signal

private:
  SortRole m_role = SortRole::Id;
};

class WorkspaceFiltererBase : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Use derived classes")

public:
  virtual bool shouldFilter(WorkspaceInstance *instance) const { return false; }

  [[nodiscard]] virtual WorkspacePropChange::Flags listeners() const {
    return WorkspacePropChange::None;
  }

signals:
  void filterChanged();
};

class WorkspaceFilterScreen : public WorkspaceFiltererBase {
  Q_OBJECT
  QML_ELEMENT

  Q_PROPERTY(
      ns::ScreenInfo *screen READ screen WRITE setScreen NOTIFY screenChanged)

public:
  bool shouldFilter(WorkspaceInstance *instance) const override {
    return !instance->screens().contains(m_screen);
  }

  [[nodiscard]] WorkspacePropChange::Flags listeners() const override {
    return WorkspacePropChange::Screens;
  }

  [[nodiscard]] ns::ScreenInfo *screen() const { return m_screen; }

  void setScreen(ns::ScreenInfo *screen) {
    if (m_screen == screen) return;
    m_screen = screen;
    emit filterChanged();
  }

signals:
  void screenChanged(); // dummy signal

private:
  ScreenInfo *m_screen = nullptr;
};

// Main model
class WorkspaceModel : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("")

public:
  using handle_t = ns::wayland::workspaces::WorkspaceHandle;

  explicit WorkspaceModel(QObject *parent = nullptr);

  [[nodiscard]] QList<WorkspaceInstance *> values() const;

public slots:
  void addWorkspace(handle_t *workspace);
  void removeWorkspace(handle_t *workspace);

signals:
  void modelReset();
  void workspaceAdded(WorkspaceInstance *instance);
  void workspaceRemoved(WorkspaceInstance *instance);
  void workspaceUpdated(WorkspaceInstance        *instance,
                        WorkspacePropChange::Flag flags);

protected:
  WorkspaceInstance *addWorkspaceDirect(handle_t *workspace);
  WorkspaceInstance *removeWorkspaceDirect(handle_t *workspace);

private:
  QList<WorkspaceInstance *> m_instances;
};

// Singleton version, provided by ShellGlobal
class GlobalWorkspaceModel : public WorkspaceModel {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Provided by ShellGlobal")

public:
  using manager_t = ns::wayland::workspaces::WorkspaceManager;

  explicit GlobalWorkspaceModel(manager_t *manager, QObject *parent = nullptr);

public slots:
  void screensChanged(const QList<ScreenInfo *> &screens);

private slots:
  void onAtomicUpdate();
  void onWorkspacesAdded(const QList<handle_t *> &workspaces);
  void onWorkspaceScreensChanged();

private:
  manager_t          *m_manager = nullptr;
  QList<ScreenInfo *> m_screens;

  void assignScreensToWorkspace(WorkspaceInstance *instance);
};

// "Viewer" class
class WorkspaceModelProxy : public QAbstractListModel {
  Q_OBJECT
  QML_NAMED_ELEMENT(WorkspaceModelProxy)

  Q_PROPERTY(ns::WorkspaceModel *parentModel READ parentModel WRITE
                 setParentModel NOTIFY parentModelChanged)
  Q_PROPERTY(ns::WorkspaceFiltererBase *filterer READ filterer WRITE setFilterer
                 NOTIFY filtererChanged)
  Q_PROPERTY(ns::WorkspaceSortererBase *sorterer READ sorterer WRITE setSorterer
                 NOTIFY sortererChanged)

public:
  explicit WorkspaceModelProxy(QObject *parent = nullptr);
  ~WorkspaceModelProxy() override = default;

  enum Roles { ModelDataRole = Qt::UserRole };

  [[nodiscard]] int rowCount(const QModelIndex &index) const override;
  [[nodiscard]] QHash<int, QByteArray> roleNames() const override;
  [[nodiscard]] QVariant               data(const QModelIndex &index,
                                            int                role) const override;

  [[nodiscard]] WorkspaceModel *parentModel();
  void                          setParentModel(WorkspaceModel *value);

  [[nodiscard]] WorkspaceFiltererBase *filterer();
  void setFilterer(WorkspaceFiltererBase *value);

  [[nodiscard]] WorkspaceSortererBase *sorterer();
  void setSorterer(WorkspaceSortererBase *value);

  void apply();

signals:
  void filtererChanged();
  void sortererChanged();
  void parentModelChanged();

private slots:
  void evalWorkspaceUpdate(WorkspaceInstance        *instance,
                           WorkspacePropChange::Flag flags);
  void onWorkspaceAdded(WorkspaceInstance *instance);
  void onWorkspaceRemoved(WorkspaceInstance *instance);
  void onModelReset();

private:
  QPointer<WorkspaceModel>   m_parent = nullptr;
  QList<WorkspaceInstance *> m_instances;

  QPointer<WorkspaceFiltererBase> m_filter = nullptr;
  QPointer<WorkspaceSortererBase> m_sorter = nullptr;
};

// class WorkspaceModel : public QAbstractListModel {
//   Q_OBJECT
//   QML_ELEMENT
//
//   Q_PROPERTY(ns::ShellGlobal *shellGlobal READ shellGlobal WRITE
//   setShellGlobal
//                  NOTIFY shellGlobalChanged REQUIRED)
//   Q_PROPERTY(ns::ScreenInfo *screenFilter READ screenFilter WRITE
//                  setScreenFilter NOTIFY screenFilterChanged)
//
// public:
//   explicit WorkspaceModel(QObject *parent = nullptr);
//   ~WorkspaceModel() override;
//
//   using compare_function_t = bool(wayland::workspaces::WorkspaceHandle *,
//                                   wayland::workspaces::WorkspaceHandle *);
//
//   enum Roles { ModelData = Qt::UserRole, Index };
//
//   [[nodiscard]] ShellGlobal *shellGlobal();
//   void                       setShellGlobal(ShellGlobal *value);
//
//   [[nodiscard]] ScreenInfo *screenFilter() const;
//   void                      setScreenFilter(ScreenInfo *value);
//
//   [[nodiscard]] int rowCount(const QModelIndex &index) const override;
//   [[nodiscard]] int columnCount(const QModelIndex &index) const override;
//
//   [[nodiscard]] QHash<int, QByteArray> roleNames() const override;
//   [[nodiscard]] QVariant               data(const QModelIndex &index,
//                                             int                role) const
//                                             override;
//
// signals:
//   void shellGlobalChanged();
//   void screenFilterChanged();
//
// private slots:
//   // void onWorkspacesAdded(
//   //     const QList<ns::wayland::workspaces::WorkspaceHandle *>
//   &workspaces); void
//   onWorkspaceDestroyed(ns::wayland::workspaces::WorkspaceHandle *workspace);
//   void onWorkspacesCleared();
//   void workspacesAtomicUpdate();
//
// private:
//   std::unique_ptr<WorkspaceModelPrivate> d;
//
//   ShellGlobal         *m_shellGlobal  = nullptr;
//   QPointer<ScreenInfo> m_screenFilter = nullptr;
// };
} // namespace ns
