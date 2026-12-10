#include "toplevel_instance.h"

#include <QScopedPropertyUpdateGroup>

#include "toplevel_handle.h"

namespace ns {
ToplevelInstance::ToplevelInstance(ToplevelInstance::handle_t *handle,
                                   QObject                    *parent)
    : QObject(parent), m_handle(handle) {
  QObject::connect(handle, &handle_t::atomicUpdate, this,
                   &ToplevelInstance::onAtomicUpdate);

  m_identifier   = m_handle->identifier();
  b_hasInterface = m_handle->hasData(); // NOLINT
  if (!b_hasInterface.value()) {
    QObject::connect(
        handle, &handle_t::dataAttached, this,
        [this] { b_hasInterface = true; }, Qt::SingleShotConnection);
  }
}

ToplevelInstance::handle_t *ToplevelInstance::waylandHandle() {
  return m_handle;
}

QString ToplevelInstance::identifier() const { return m_identifier; }

QBindable<QString> ToplevelInstance::bindableTitle() const { return &b_title; }

QBindable<QString> ToplevelInstance::bindableAppId() const { return &b_appId; }

QBindable<bool> ToplevelInstance::bindableHasInterface() {
  return &b_hasInterface;
}

void ToplevelInstance::activate() { m_handle->activate(); }

void ToplevelInstance::onAtomicUpdate() {
  QScopedPropertyUpdateGroup scope;

  b_title = m_handle->title();
  b_appId = m_handle->appId();
}
} // namespace ns
