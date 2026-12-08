#include "toplevel_instance.h"

#include <QScopedPropertyUpdateGroup>

#include "toplevel_handle.h"

namespace ns {
ToplevelInstance::ToplevelInstance(ToplevelInstance::handle_t *handle,
                                   QObject                    *parent)
    : QObject(parent), m_handle(handle) {
  QObject::connect(handle, &handle_t::atomicUpdate, this,
                   &ToplevelInstance::onAtomicUpdate);
}

QBindable<QString> ToplevelInstance::bindableTitle() const { return &b_title; }

QBindable<QString> ToplevelInstance::bindableAppId() const { return &b_appId; }

void ToplevelInstance::onAtomicUpdate() {
  QScopedPropertyUpdateGroup scope;

  b_title = m_handle->title();
  b_appId = m_handle->appId();
}
} // namespace ns
