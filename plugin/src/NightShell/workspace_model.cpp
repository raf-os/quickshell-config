#include "workspace_model.h"

#include <utility>

#include <QList>
#include <QMap>
#include <QMetaObject>
#include <QMetaProperty>
#include <QScopedPropertyUpdateGroup>
#include <QtLogging>
#include <QtWaylandClient>

#include "compositor_support.h"
#include "iworkspace_data.h"
#include "workspace_handle.h"
#include "workspace_manager.h"

namespace ns {
// namespace {
// using WorkspaceHandle = wayland::workspaces::WorkspaceHandle;
//
// static qsizetype
// workspace_sorted_list_idx(const QList<WorkspaceHandle *>    &workspaces,
//                           WorkspaceHandle                   *newWorkspace,
//                           WorkspaceModel::compare_function_t compare) {
//   qsizetype i = 0;
//   for (const auto &workspace : workspaces) {
//     if (compare(workspace, newWorkspace)) break;
//     i++;
//   }
//   return i;
// }
//
// static bool compare_noop(WorkspaceHandle *, WorkspaceHandle *) { return
// false; }
//
// static bool compare_sort_id_ascending(WorkspaceHandle *old,
//                                       WorkspaceHandle *cmp) {
//   return cmp->bindableId().value().localeAwareCompare(
//       old->bindableId().value());
// }
// }; // namespace

// class WorkspaceModelPrivate {
// public:
//   wayland::workspaces::WorkspaceManager *manager    = nullptr;
//   wayland::CompositorData               *compositor = nullptr;
//
//   QList<wayland::workspaces::WorkspaceHandle *> workspaces;
// };
//
// WorkspaceModel::WorkspaceModel(QObject *parent)
//     : QAbstractListModel(parent),
//     d(std::make_unique<WorkspaceModelPrivate>()) {
// }
//
// WorkspaceModel::~WorkspaceModel() = default;
//
// ShellGlobal *WorkspaceModel::shellGlobal() { return m_shellGlobal; }
//
// void WorkspaceModel::setShellGlobal(ShellGlobal *value) {
//   using manager_t = ns::wayland::workspaces::WorkspaceManager;
//
//   if (m_shellGlobal == value) return;
//
//   beginResetModel();
//   m_shellGlobal = value;
//
//   if (value) {
//     const auto oldManager = d->manager;
//     d->manager            = value->workspaceManager();
//     d->compositor         = value->compositor();
//
//     if (d->manager && d->manager != oldManager) {
//       // QObject::connect(d->manager, &manager_t::workspacesAdded, this,
//       //                  &WorkspaceModel::onWorkspacesAdded);
//       QObject::connect(d->manager, &manager_t::workspaceRemoved, this,
//                        &WorkspaceModel::onWorkspaceDestroyed);
//       QObject::connect(d->manager, &manager_t::workspacesCleared, this,
//                        &WorkspaceModel::onWorkspacesCleared);
//       QObject::connect(d->manager, &manager_t::atomicUpdate, this,
//                        &WorkspaceModel::workspacesAtomicUpdate);
//     }
//
//     workspacesAtomicUpdate();
//
//     // const auto workspaceMap = d->manager->workspaces();
//     // for (auto [id, workspace] : workspaceMap.asKeyValueRange()) {
//     //   Q_UNUSED(id)
//     //
//     //   if (d->workspaces.contains(workspace)) continue;
//     //
//     //   const auto idx = workspace_sorted_list_idx(d->workspaces, workspace,
//     // compare_sort_id_ascending);
//     //   beginInsertRows({}, static_cast<int>(idx), static_cast<int>(idx));
//     //   d->workspaces.insert(idx, workspace);
//     //   endInsertRows();
//     // }
//   } else {
//     d->workspaces.clear();
//   }
//
//   endResetModel();
// }
//
//  ScreenInfo *WorkspaceModel::screenFilter() const {
//   return m_screenFilter.get();
// }
//
// void WorkspaceModel::setScreenFilter(ScreenInfo *value) {
//   if (value == m_screenFilter.get()) return;
//
//   m_screenFilter = value;
//   workspacesAtomicUpdate();
// }
//
// int WorkspaceModel::rowCount(const QModelIndex &index) const {
//   return static_cast<int>(d->workspaces.size());
// }
//
// int WorkspaceModel::columnCount(const QModelIndex &index) const { return 1; }
//
// QHash<int, QByteArray> WorkspaceModel::roleNames() const {
//   return {
//       {Roles::ModelData, "modelData"},
//       {Roles::Index,     "idx"      }
//   };
// }
//
// QVariant WorkspaceModel::data(const QModelIndex &index, int role) const {
//   if (!index.isValid()) return {};
//
//   auto workspace = d->workspaces.at(index.row());
//
//   if (role == Roles::ModelData) return QVariant::fromValue(workspace);
//   else if (role == Roles::Index)
//     return QVariant::fromValue(workspace->bindableId().value());
//
//   return {};
// }
//
// // void WorkspaceModel::onWorkspacesAdded(
// //     const QList<ns::wayland::workspaces::WorkspaceHandle *> &workspaces) {
// //   for (const auto &workspace : workspaces) {
// //     if (d->workspaces.contains(workspace)) continue;
// //
// //     auto idx = workspace_sorted_list_idx(d->workspaces, workspace,
// //                                          compare_sort_id_ascending);
// //     beginInsertRows({}, static_cast<int>(idx), static_cast<int>(idx));
// //     d->workspaces.insert(idx, workspace);
// //     endInsertRows();
// //   }
// // }
//
// void WorkspaceModel::onWorkspaceDestroyed(
//     ns::wayland::workspaces::WorkspaceHandle *workspace) {
//   if (workspace) {
//     auto idx = d->workspaces.indexOf(workspace);
//     if (idx == -1) {
//       return; // Shouldn't happen but if it does, undefined behavior is bound
//       to
//               // happen
//     }
//
//     beginRemoveRows({}, static_cast<int>(idx), static_cast<int>(idx));
//     d->workspaces.removeAt(idx);
//     endRemoveRows();
//   }
// }
//
// void WorkspaceModel::onWorkspacesCleared() {
//   beginResetModel();
//   d->workspaces.clear();
//   endResetModel();
// }
//
// void WorkspaceModel::workspacesAtomicUpdate() {
//   auto wpMap = d->manager->workspaceOutputMap();
//
//   ::wl_output *filter = nullptr;
//   if (m_screenFilter) {
//     filter = static_cast<::wl_output *>(m_screenFilter->handle());
//   }
//
//   QList<WorkspaceHandle *> pending;
//   pending.reserve(d->manager->workspaceCount());
//
//   for (auto [output, list] : wpMap.asKeyValueRange()) {
//     if (filter && filter != output) continue;
//
//     for (const auto &handle : list) {
//       auto idx =
//           workspace_sorted_list_idx(pending, handle,
//           compare_sort_id_ascending);
//       pending.insert(idx, handle);
//     }
//   }
//
//   // Early return in case there are no changes
//   if (pending == d->workspaces) return;
//
//   // List mismatch: perform diff update
//
//   // First, iterate through the old list and remove invalid entries
//   for (auto i = 0; i < d->workspaces.size();) {
//     if (pending.contains(d->workspaces.at(i))) {
//       i++;
//     } else {
//       beginRemoveRows({}, i, i);
//       d->workspaces.removeAt(i);
//       endRemoveRows();
//     }
//   }
//
//   if (d->workspaces.capacity() < pending.size()) {
//     d->workspaces.reserve(pending.size());
//   }
//
//   // Reorganize as necessary
//   qsizetype ii = 0;
//   for (auto *handle : pending) {
//     // The statement below only evaluates to true if there's something
//     different
//     // at the current spot
//     if (d->workspaces.size() == ii || d->workspaces.at(ii) != handle) {
//       // Does it exist further down?
//       auto old = d->workspaces.indexOf(handle, ii);
//       if (old != -1) {
//         // If yes, simply move the old item, that's further ahead, to the
//         // current location
//         beginMoveRows({}, static_cast<int>(old), static_cast<int>(old), {},
//                       static_cast<int>(ii));
//         d->workspaces.move(old, ii);
//         endMoveRows();
//       } else {
//         // Otherwise, insert it at the current location
//         beginInsertRows({}, static_cast<int>(ii), static_cast<int>(ii));
//         d->workspaces.insert(ii, handle);
//         endInsertRows();
//       }
//     }
//
//     ii++;
//   }
// }

WorkspaceModel::WorkspaceModel(QObject *parent) : QObject(parent) {}

QList<WorkspaceInstance *> WorkspaceModel::values() const {
  return m_instances;
}

void WorkspaceModel::addWorkspace(handle_t *workspace) {
  auto instance = addWorkspaceDirect(workspace);
  emit workspaceAdded(instance);
}

void WorkspaceModel::removeWorkspace(handle_t *workspace) {
  auto instance = removeWorkspaceDirect(workspace);
  emit workspaceRemoved(instance);
}

WorkspaceInstance *WorkspaceModel::addWorkspaceDirect(handle_t *workspace) {
  auto instance = new WorkspaceInstance(workspace, this);
  instance->atomicUpdate();
  m_instances.append(instance);
  return instance;
}

WorkspaceInstance *WorkspaceModel::removeWorkspaceDirect(handle_t *workspace) {
  auto it = std::ranges::find(m_instances, workspace,
                              &WorkspaceInstance::workspaceHandle);
  if (it == m_instances.end()) return nullptr;

  m_instances.erase(it);
  if (*it) {
    (*it)->deleteLater();
  }
  return *it;
}

// GlobalWorkspaceModel
GlobalWorkspaceModel::GlobalWorkspaceModel(manager_t *manager, QObject *parent)
    : WorkspaceModel(parent), m_manager(manager) {
  QObject::connect(manager, &manager_t::workspacesAdded, this,
                   &GlobalWorkspaceModel::onWorkspacesAdded);
  QObject::connect(manager, &manager_t::workspaceRemoved, this,
                   &WorkspaceModel::removeWorkspace);
  QObject::connect(manager, &manager_t::atomicUpdate, this,
                   &GlobalWorkspaceModel::onAtomicUpdate);

  for (auto &workspace : m_manager->workspaces()) {
    addWorkspaceDirect(workspace);
    emit WorkspaceModel::modelReset();
  }
}

void GlobalWorkspaceModel::screensChanged(const QList<ScreenInfo *> &screens) {
  m_screens = screens;

  QScopedPropertyUpdateGroup scope;
  for (auto &instance : values()) {
    assignScreensToWorkspace(instance);
  }
}

void GlobalWorkspaceModel::onAtomicUpdate() {
  for (auto &instance : values()) {
    instance->atomicUpdate();
  }
}

void GlobalWorkspaceModel::onWorkspacesAdded(
    const QList<handle_t *> &workspaces) {
  for (const auto &workspace : workspaces) {
    auto inst = WorkspaceModel::addWorkspaceDirect(workspace);

    QObject::connect(inst, &WorkspaceInstance::screensChanged, this,
                     &GlobalWorkspaceModel::onWorkspaceScreensChanged);

    emit WorkspaceModel::workspaceAdded(inst);
  }
}

void GlobalWorkspaceModel::onWorkspaceScreensChanged() {
  auto inst = static_cast<WorkspaceInstance *>(sender());
  assignScreensToWorkspace(inst);
}

void GlobalWorkspaceModel::assignScreensToWorkspace(
    WorkspaceInstance *instance) {
  instance->clearScreens();
  auto handle = instance->workspaceHandle();

  for (auto &output : handle->outputs()) {
    auto it = std::ranges::find_if(m_screens, [&output](ScreenInfo *info) {
      return static_cast<::wl_output *>(info->handle()) == output;
    });

    if (it != m_screens.end()) {
      instance->appendScreen(*it);
    }
  }

  emit WorkspaceModel::workspaceUpdated(instance, WorkspacePropChange::Screens);
}

// WorkspaceModelProxy
WorkspaceModelProxy::WorkspaceModelProxy(QObject *parent)
    : QAbstractListModel(parent) {}

int WorkspaceModelProxy::rowCount(const QModelIndex &index) const {
  return index.isValid() ? 0 : static_cast<int>(m_instances.size());
}

QHash<int, QByteArray> WorkspaceModelProxy::roleNames() const {
  return {
      {Roles::ModelDataRole, "modelData"}
  };
}

QVariant WorkspaceModelProxy::data(const QModelIndex &index, int role) const {
  if (!index.isValid()) return {};

  if (role == Roles::ModelDataRole) {
    return QVariant::fromValue(m_instances.at(index.row()));
  }

  return {};
}

WorkspaceModel *WorkspaceModelProxy::parentModel() { return m_parent; }

void WorkspaceModelProxy::setParentModel(WorkspaceModel *value) {
  if (m_parent == value) return;

  m_parent = value;

  if (value) {
    QObject::connect(value, &WorkspaceModel::workspaceAdded, this,
                     &WorkspaceModelProxy::onWorkspaceAdded);
    QObject::connect(value, &WorkspaceModel::workspaceRemoved, this,
                     &WorkspaceModelProxy::onWorkspaceRemoved);
    QObject::connect(value, &WorkspaceModel::modelReset, this,
                     &WorkspaceModelProxy::onModelReset);
    QObject::connect(value, &WorkspaceModel::workspaceUpdated, this,
                     &WorkspaceModelProxy::evalWorkspaceUpdate);
  }

  apply();
  emit parentModelChanged();
}

WorkspaceFiltererBase *WorkspaceModelProxy::filterer() {
  return m_filter.get();
}

void WorkspaceModelProxy::setFilterer(WorkspaceFiltererBase *value) {
  if (m_filter == value) return;
  m_filter = value;
  apply();
  emit filtererChanged();
}

WorkspaceSortererBase *WorkspaceModelProxy::sorterer() {
  return m_sorter.get();
}

void WorkspaceModelProxy::setSorterer(WorkspaceSortererBase *value) {
  if (m_sorter == value) return;
  m_sorter = value;
  apply();
  emit filtererChanged();
}

void WorkspaceModelProxy::apply() {
  beginResetModel();
  if (m_parent) {
    const auto                 plist = m_parent->values();
    QList<WorkspaceInstance *> staging;
    staging.reserve(plist.size());

    for (const auto &instance : plist) {
      const bool shouldFilter =
          m_filter ? m_filter->shouldFilter(instance) : false;

      if (shouldFilter) continue;

      if (!m_sorter) {
        m_instances.append(instance);
      } else {
        auto idx = 0;
        while (idx < m_instances.size()) {
          if (m_sorter->compare(instance, m_instances.at(idx))) break;
          idx++;
        }
        m_instances.insert(idx, instance);
      }
    }

    if (m_instances != staging) {
      m_instances = std::move(staging);
    }
  } else {
    m_instances.clear();
  }
  endResetModel();

  emit valuesChanged();
}

QQmlListProperty<WorkspaceInstance> WorkspaceModelProxy::values() {
  return QQmlListProperty<WorkspaceInstance>(
      this, &m_instances, &WorkspaceModelProxy::qmllist_count,
      &WorkspaceModelProxy::qmllist_at);
}

WorkspaceInstance *
WorkspaceModelProxy::qmllist_at(QQmlListProperty<WorkspaceInstance> *prop,
                                qsizetype                            index) {
  return static_cast<QList<WorkspaceInstance *> *>(prop->data)->at(index);
}

qsizetype
WorkspaceModelProxy::qmllist_count(QQmlListProperty<WorkspaceInstance> *prop) {
  return static_cast<QList<WorkspaceInstance *> *>(prop->data)->size();
}

void WorkspaceModelProxy::evalWorkspaceUpdate(WorkspaceInstance *instance,
                                              WorkspacePropChange::Flag flags) {
  if (!m_filter) return;
  if (!m_filter->listeners().testFlag(flags)) return;

  const bool shouldFilter = m_filter->shouldFilter(instance);
  auto       idx          = static_cast<int>(m_instances.indexOf(instance));

  if (shouldFilter && idx != -1) {
    beginRemoveRows({}, idx, idx);
    m_instances.removeAt(idx);
    endRemoveRows();

    emit valuesChanged();
  } else if (!shouldFilter && idx == -1) {
    int ii = m_sorter ? 0 : static_cast<int>(m_instances.size());
    if (m_sorter) {
      while (ii < m_instances.size()) {
        if (m_sorter->compare(instance, m_instances.at(ii))) break;
        ii++;
      }
    }
    beginInsertRows({}, ii, ii);
    m_instances.insert(ii, instance);
    endInsertRows();

    emit valuesChanged();
  }
}

void WorkspaceModelProxy::onWorkspaceAdded(WorkspaceInstance *instance) {
  const auto plist        = m_parent->values();
  const bool shouldFilter = m_filter ? m_filter->shouldFilter(instance) : false;

  if (shouldFilter) return;

  int idx = m_sorter ? 0 : static_cast<int>(m_instances.size());
  if (m_sorter) {
    while (idx < m_instances.size()) {
      if (m_sorter->compare(instance, m_instances.at(idx))) break;
      idx++;
    }
  }
  beginInsertRows({}, idx, idx);
  m_instances.insert(idx, instance);
  endInsertRows();

  emit valuesChanged();
}

void WorkspaceModelProxy::onWorkspaceRemoved(WorkspaceInstance *instance) {
  const auto plist = m_parent->values();
  auto       idx   = static_cast<int>(m_instances.indexOf(instance));

  if (idx != -1) {
    beginRemoveRows({}, idx, idx);
    m_instances.removeAt(idx);
    endRemoveRows();

    emit valuesChanged();
  }
}

void WorkspaceModelProxy::onModelReset() { apply(); }

} // namespace ns
