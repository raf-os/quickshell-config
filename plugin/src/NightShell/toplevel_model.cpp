#include "toplevel_model.h"

#include <algorithm>
#include <iterator>

#include "toplevel_handle.h"
#include "toplevel_manager.h"

namespace ns {
ToplevelModel::ToplevelModel(wayland::toplevels::ToplevelManager *manager,
                             QObject                             *parent)
    : AbstractToplevelModel(parent), m_manager(manager) {
  // Create initial toplevels
  for (auto [id, toplevel] : m_manager->toplevels().asKeyValueRange()) {
    insertToplevel(toplevel);
  }

  // Connect signals to manager
  QObject::connect(m_manager,
                   &wayland::toplevels::ToplevelManager::toplevelCreated, this,
                   &ToplevelModel::insertToplevel);
}

int AbstractToplevelModel::rowCount(const QModelIndex &idx) const {
  return static_cast<int>(m_toplevels.size());
}

void AbstractToplevelModel::insertToplevel(handle_t *handle) {
  int listSize = static_cast<int>(m_toplevels.size());
  beginInsertRows({}, listSize, listSize);
  auto _handle = new ToplevelInstance(handle, this);
  QObject::connect(_handle, &QObject::destroyed, this,
                   &AbstractToplevelModel::onToplevelDestroyed);
  m_toplevels.append(_handle);
  endInsertRows();
}

void AbstractToplevelModel::removeToplevel(handle_t *handle) {
  auto it =
      std::ranges::find(m_toplevels, handle, &ToplevelInstance::waylandHandle);
  if (it == m_toplevels.end()) return;

  auto idx = static_cast<int>(std::distance(m_toplevels.begin(), it));
  beginRemoveRows({}, idx, idx);
  m_toplevels.erase(it);
  endRemoveRows();
  (*it)->deleteLater();
}

void AbstractToplevelModel::onToplevelDestroyed() {
  auto tl = static_cast<handle_t *>(sender());
  removeToplevel(tl);
}

} // namespace ns
