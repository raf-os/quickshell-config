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
#include "workspace_instance.h"
#include "workspace_manager.h"

namespace ns {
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

struct QmlWorkspaceHandle {
  Q_GADGET
  QML_FOREIGN(ns::wayland::workspaces::WorkspaceHandle)
  QML_NAMED_ELEMENT(WorkspaceInstance)
  QML_UNCREATABLE("")
};

class AbstractToplevelModel;
class WorkspaceModelPrivate;

class WorkspaceFiltererBase : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_UNCREATABLE("Use derived classes")

public:
  virtual bool shouldFilter(WorkspaceInstance *instance) const { return false; }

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
class NWorkspaceModel : public QAbstractListModel {
  Q_OBJECT
  QML_NAMED_ELEMENT(GlobalWorkspaceModel)
  QML_UNCREATABLE("Provided by ShellGlobal")

public:
  using manager_t = ns::wayland::workspaces::WorkspaceManager;
  using handle_t  = ns::wayland::workspaces::WorkspaceHandle;

  explicit NWorkspaceModel(manager_t *manager, QObject *parent = nullptr)
      : QAbstractListModel(parent), m_manager(manager) {
    QObject::connect(manager, &manager_t::workspacesAdded, this,
                     &NWorkspaceModel::onWorkspacesAdded);
    QObject::connect(manager, &manager_t::workspaceRemoved, this,
                     &NWorkspaceModel::onWorkspaceRemoved);
    QObject::connect(manager, &manager_t::atomicUpdate, this,
                     &NWorkspaceModel::onAtomicUpdate);
  }

  enum Roles { ModelDataRole = Qt::UserRole };

  QHash<int, QByteArray> roleNames() const override {
    return {
        {ModelDataRole, "modelData"}
    };
  }

  QList<WorkspaceInstance *> values() const { return m_instances; }

  int rowCount(const QModelIndex &index = {}) const override {
    return index.isValid() ? 0 : static_cast<int>(m_instances.size());
  }

  QVariant data(const QModelIndex &index, int role) const override {
    if (!index.isValid()) return {};

    if (role == Roles::ModelDataRole) {
      return QVariant::fromValue(m_instances.at(index.row()));
    }

    return {};
  }

private slots:

  void onAtomicUpdate() {
    for (auto &instance : m_instances) {
      instance->atomicUpdate();
    }
  }

  void onWorkspacesAdded(const QList<handle_t *> &workspaces) {
    for (const auto &workspace : workspaces) {
      const auto idx = static_cast<int>(m_instances.size());
      beginInsertRows({}, idx, idx);
      auto handle = new WorkspaceInstance(workspace, this);
      m_instances.append(handle);
      endInsertRows();
    }
  }

  void onWorkspaceRemoved(handle_t *workspace) {
    auto it = std::ranges::find(m_instances, workspace,
                                &WorkspaceInstance::workspaceHandle);
    if (it == m_instances.end()) return;

    auto idx = static_cast<int>(std::distance(m_instances.begin(), it));

    beginRemoveRows({}, idx, idx);
    m_instances.erase(it);
    (*it)->deleteLater();
    endRemoveRows();
  }

private:
  manager_t                 *m_manager = nullptr;
  QList<WorkspaceInstance *> m_instances;
};

class WorkspaceModelProxy : public QAbstractListModel {
  Q_OBJECT
  QML_ELEMENT

  Q_PROPERTY(ns::NWorkspaceModel parentModel READ parentModel WRITE
                 setParentModel NOTIFY parentModelChanged)
  Q_PROPERTY(ns::WorkspaceFiltererBase filterer READ filterer WRITE setFilterer
                 NOTIFY filtererChanged)

public:
  explicit WorkspaceModelProxy(QObject *parent = nullptr)
      : QAbstractListModel(parent) {}

  int rowCount(const QModelIndex &index) {
    return index.isValid() ? 0 : static_cast<int>(m_instances.size());
  }

  QHash<int, QByteArray> roleNames() const override {
    if (!m_parent) return {};
    return m_parent->roleNames();
  }

  QVariant data(const QModelIndex &index, int role) const override {
    if (!index.isValid()) return {};

    if (role == NWorkspaceModel::Roles::ModelDataRole) {
      return QVariant::fromValue(m_instances.at(index.row()));
    }

    return {};
  }

  [[nodiscard]] NWorkspaceModel *parentModel() { return m_parent; }

  void setParentModel(NWorkspaceModel *value) {
    if (m_parent == value) return;

    m_parent = value;

    if (value) {
      QObject::connect(value, &QAbstractListModel::rowsInserted, this,
                       &WorkspaceModelProxy::onRowsInserted);
      QObject::connect(value, &QAbstractListModel::rowsAboutToBeRemoved, this,
                       &WorkspaceModelProxy::onRowsAboutToBeRemoved);
      QObject::connect(value, &QAbstractListModel::modelAboutToBeReset, this,
                       &WorkspaceModelProxy::onModelAboutToBeReset);
    }

    apply();
    emit parentModelChanged();
  }

  [[nodiscard]] WorkspaceFiltererBase *filterer() { return m_filter.get(); }

  void setFilterer(WorkspaceFiltererBase *value) {
    if (m_filter == value) return;

    m_filter = value;

    apply();
    emit filtererChanged();
  }

  void apply() {
    beginResetModel();
    if (m_parent) {
      QList<WorkspaceInstance *> staging;
      staging.reserve(m_parent->rowCount());

      for (const auto &instance : m_parent->values()) {
        const bool shouldFilter =
            m_filter ? m_filter->shouldFilter(instance) : false;

        if (shouldFilter) continue;

        m_instances.append(instance);
      }
    } else {
      m_instances.clear();
    }
    endResetModel();
  }

signals:
  void filtererChanged();
  void parentModelChanged();

private slots:

  void onRowsInserted(const QModelIndex &index, int first, int last) {
    const auto plist = m_parent->values();
  }

  void onRowsAboutToBeRemoved(const QModelIndex &index, int first, int last) {
    const auto plist = m_parent->values();
    for (auto it = first; it < plist.size(); it++) {
      auto idx = static_cast<int>(m_instances.indexOf(plist.at(it)));

      if (idx != -1) {
        beginRemoveRows({}, idx, idx);
        m_instances.removeAt(idx);
        endRemoveRows();
      }
    }
  }

  void onModelAboutToBeReset() {
    beginResetModel();
    m_instances.clear();
    endResetModel();
  }

private:
  QPointer<NWorkspaceModel>  m_parent = nullptr;
  QList<WorkspaceInstance *> m_instances;

  QPointer<WorkspaceFiltererBase> m_filter = nullptr;
  void                           *m_sorter = nullptr;
};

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

// class QmlWorkspaceDynamicAttached : public QObject, public QQmlParserStatus {
//   Q_OBJECT
//   Q_INTERFACES(QQmlParserStatus)
//   QML_ELEMENT
//
//   Q_PROPERTY(ns::wayland::workspaces::WorkspaceHandle *handle READ handle
//   WRITE
//                  setHandle NOTIFY handleChanged REQUIRED)
//
// public:
//   explicit QmlWorkspaceDynamicAttached(QObject *parent = nullptr);
//
//   void classBegin() override {}
//
//   void componentComplete() override;
//
//   [[nodiscard]] wayland::workspaces::WorkspaceHandle *handle();
//   void setHandle(wayland::workspaces::WorkspaceHandle *handle);
//
// signals:
//   void handleChanged();
//
// private slots:
//   void onDataAttached();
//
// private:
//   QPointer<wayland::workspaces::WorkspaceHandle> m_handle        = nullptr;
//   bool                                           m_bindingsSetup = false;
//
//   void setupBindings();
// };
} // namespace ns
