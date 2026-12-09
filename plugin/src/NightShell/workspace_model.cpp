#include "workspace_model.h"

#include <QList>
#include <QMap>
#include <QMetaObject>
#include <QMetaProperty>
#include <QtLogging>
#include <QtWaylandClient>

#include "compositor_support.h"
#include "iworkspace_data.h"
#include "workspace_handle.h"
#include "workspace_manager.h"

namespace ns {
namespace {
using WorkspaceHandle = wayland::workspaces::WorkspaceHandle;

static qsizetype
workspace_sorted_list_idx(const QList<WorkspaceHandle *>    &workspaces,
                          WorkspaceHandle                   *newWorkspace,
                          WorkspaceModel::compare_function_t compare) {
  qsizetype i = 0;
  for (const auto &workspace : workspaces) {
    if (compare(workspace, newWorkspace)) break;
    i++;
  }
  return i;
}

static bool compare_noop(WorkspaceHandle *, WorkspaceHandle *) { return false; }

static bool compare_sort_id_ascending(WorkspaceHandle *old,
                                      WorkspaceHandle *cmp) {
  return cmp->bindableId().value().localeAwareCompare(
      old->bindableId().value());
}
}; // namespace

class WorkspaceModelPrivate {
public:
  wayland::workspaces::WorkspaceManager *manager    = nullptr;
  wayland::CompositorData               *compositor = nullptr;

  QList<wayland::workspaces::WorkspaceHandle *> workspaces;
};

WorkspaceModel::WorkspaceModel(QObject *parent)
    : QAbstractListModel(parent), d(std::make_unique<WorkspaceModelPrivate>()) {
}

WorkspaceModel::~WorkspaceModel() = default;

ShellGlobal *WorkspaceModel::shellGlobal() { return m_shellGlobal; }

void WorkspaceModel::setShellGlobal(ShellGlobal *value) {
  using manager_t = ns::wayland::workspaces::WorkspaceManager;

  if (m_shellGlobal == value) return;

  beginResetModel();
  m_shellGlobal = value;

  if (value) {
    const auto oldManager = d->manager;
    d->manager            = value->workspaceManager();
    d->compositor         = value->compositor();

    if (d->manager && d->manager != oldManager) {
      // QObject::connect(d->manager, &manager_t::workspacesAdded, this,
      //                  &WorkspaceModel::onWorkspacesAdded);
      QObject::connect(d->manager, &manager_t::workspaceRemoved, this,
                       &WorkspaceModel::onWorkspaceDestroyed);
      QObject::connect(d->manager, &manager_t::workspacesCleared, this,
                       &WorkspaceModel::onWorkspacesCleared);
      QObject::connect(d->manager, &manager_t::atomicUpdate, this,
                       &WorkspaceModel::workspacesAtomicUpdate);
    }

    workspacesAtomicUpdate();

    // const auto workspaceMap = d->manager->workspaces();
    // for (auto [id, workspace] : workspaceMap.asKeyValueRange()) {
    //   Q_UNUSED(id)
    //
    //   if (d->workspaces.contains(workspace)) continue;
    //
    //   const auto idx = workspace_sorted_list_idx(d->workspaces, workspace,
    //                                              compare_sort_id_ascending);
    //   beginInsertRows({}, static_cast<int>(idx), static_cast<int>(idx));
    //   d->workspaces.insert(idx, workspace);
    //   endInsertRows();
    // }
  } else {
    d->workspaces.clear();
  }

  endResetModel();
}

[[nodiscard]] ScreenInfo *WorkspaceModel::screenFilter() const {
  return m_screenFilter.get();
}

void WorkspaceModel::setScreenFilter(ScreenInfo *value) {
  if (value == m_screenFilter.get()) return;

  m_screenFilter = value;
  workspacesAtomicUpdate();
}

int WorkspaceModel::rowCount(const QModelIndex &index) const {
  return static_cast<int>(d->workspaces.size());
}

int WorkspaceModel::columnCount(const QModelIndex &index) const { return 1; }

QHash<int, QByteArray> WorkspaceModel::roleNames() const {
  return {
      {Roles::ModelData, "modelData"},
      {Roles::Index,     "idx"      }
  };
}

QVariant WorkspaceModel::data(const QModelIndex &index, int role) const {
  if (!index.isValid()) return {};

  auto workspace = d->workspaces.at(index.row());

  if (role == Roles::ModelData) return QVariant::fromValue(workspace);
  else if (role == Roles::Index)
    return QVariant::fromValue(workspace->bindableId().value());

  return {};
}

// void WorkspaceModel::onWorkspacesAdded(
//     const QList<ns::wayland::workspaces::WorkspaceHandle *> &workspaces) {
//   for (const auto &workspace : workspaces) {
//     if (d->workspaces.contains(workspace)) continue;
//
//     auto idx = workspace_sorted_list_idx(d->workspaces, workspace,
//                                          compare_sort_id_ascending);
//     beginInsertRows({}, static_cast<int>(idx), static_cast<int>(idx));
//     d->workspaces.insert(idx, workspace);
//     endInsertRows();
//   }
// }

void WorkspaceModel::onWorkspaceDestroyed(
    ns::wayland::workspaces::WorkspaceHandle *workspace) {
  if (workspace) {
    auto idx = d->workspaces.indexOf(workspace);
    if (idx == -1) {
      return; // Shouldn't happen but if it does, undefined behavior is bound to
              // happen
    }

    beginRemoveRows({}, static_cast<int>(idx), static_cast<int>(idx));
    d->workspaces.removeAt(idx);
    endRemoveRows();
  }
}

void WorkspaceModel::onWorkspacesCleared() {
  beginResetModel();
  d->workspaces.clear();
  endResetModel();
}

void WorkspaceModel::workspacesAtomicUpdate() {
  auto wpMap = d->manager->workspaceOutputMap();

  ::wl_output *filter = nullptr;
  if (m_screenFilter) {
    filter = static_cast<::wl_output *>(m_screenFilter->handle());
  }

  QList<WorkspaceHandle *> pending;
  pending.reserve(d->manager->workspaceCount());

  for (auto [output, list] : wpMap.asKeyValueRange()) {
    if (filter && filter != output) continue;

    for (const auto &handle : list) {
      auto idx =
          workspace_sorted_list_idx(pending, handle, compare_sort_id_ascending);
      pending.insert(idx, handle);
    }
  }

  // Early return in case there are no changes
  if (pending == d->workspaces) return;

  // List mismatch: perform diff update

  // First, iterate through the old list and remove invalid entries
  for (auto i = 0; i < d->workspaces.size();) {
    if (pending.contains(d->workspaces.at(i))) {
      i++;
    } else {
      beginRemoveRows({}, i, i);
      d->workspaces.removeAt(i);
      endRemoveRows();
    }
  }

  if (d->workspaces.capacity() < pending.size()) {
    d->workspaces.reserve(pending.size());
  }

  // Reorganize as necessary
  qsizetype ii = 0;
  for (auto *handle : pending) {
    // The statement below only evaluates to true if there's something different
    // at the current spot
    if (d->workspaces.size() == ii || d->workspaces.at(ii) != handle) {
      // Does it exist further down?
      auto old = d->workspaces.indexOf(handle, ii);
      if (old != -1) {
        // If yes, simply move the old item, that's further ahead, to the
        // current location
        beginMoveRows({}, static_cast<int>(old), static_cast<int>(old), {},
                      static_cast<int>(ii));
        d->workspaces.move(old, ii);
        endMoveRows();
      } else {
        // Otherwise, insert it at the current location
        beginInsertRows({}, static_cast<int>(ii), static_cast<int>(ii));
        d->workspaces.insert(ii, handle);
        endInsertRows();
      }
    }

    ii++;
  }
}

// QmlWorkspaceDynamicAttached
// QmlWorkspaceDynamicAttached::QmlWorkspaceDynamicAttached(QObject *parent)
//     : QObject(parent) {}
//
// void QmlWorkspaceDynamicAttached::componentComplete() { setupBindings(); }
//
// [[nodiscard]] wayland::workspaces::WorkspaceHandle *
// QmlWorkspaceDynamicAttached::handle() {
//   return m_handle;
// }
//
// void QmlWorkspaceDynamicAttached::setHandle(
//     wayland::workspaces::WorkspaceHandle *handle) {
//   if (m_handle == handle) return;
//
//   m_bindingsSetup = false;
//
//   if (m_handle) {
//     QObject::disconnect(m_handle, nullptr, this, nullptr);
//   }
//
//   m_handle = handle;
//
//   setupBindings();
// }
//
// void QmlWorkspaceDynamicAttached::onDataAttached() { setupBindings(); }
//
// void QmlWorkspaceDynamicAttached::setupBindings() {
//   if (m_bindingsSetup || !m_handle) return;
//
//   if (!m_handle->hasData()) {
//     QObject::connect(m_handle, &WorkspaceHandle::attachedData, this,
//                      &QmlWorkspaceDynamicAttached::onDataAttached,
//                      Qt::SingleShotConnection);
//     return;
//   }
//
//   const auto specs    = m_handle->compositorSpecs();
//   const auto props    = specs->workspaceProps();
//   auto       hData    = qobject_cast<IWorkspaceData *>(m_handle->data());
//   auto       hDataObj = hData->qobject();
//   auto       hMeta    = hDataObj->metaObject();
//
//   auto refMeta = this->metaObject();
//   for (auto i = refMeta->propertyOffset(); i < refMeta->propertyCount(); i++)
//   {
//     QMetaProperty refProp = refMeta->property(i);
//     if (!refProp.isWritable() || !refProp.hasNotifySignal()) return;
//
//     auto pName = refProp.name();
//
//     if (!props.contains(QByteArray(pName))) continue;
//
//     auto targetIdx = hMeta->indexOfProperty(pName);
//     if (targetIdx == -1) continue;
//
//     auto hProp = hMeta->property(targetIdx);
//     if (!hProp.isReadable() || !hProp.hasNotifySignal()) continue;
//
//     auto referenceIdx = i;
//
//     refProp.write(this, hProp.read(m_handle));
//     hMeta->connect(m_handle, hProp.notifySignal(), this,
//                    [targetIdx, referenceIdx, this] {
//                      auto rMeta = this->metaObject();
//                      auto tMeta = m_handle->metaObject();
//
//                      auto rProp = rMeta->property(referenceIdx);
//                      auto tProp = tMeta->property(targetIdx);
//
//                      rProp.write(this, tProp.read(m_handle));
//                    });
//   }
//
//   m_bindingsSetup = true;
// }

} // namespace ns
