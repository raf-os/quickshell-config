#include "active_toplevel_viewer.h"

#include "compositor_support.h"

namespace ns {
ActiveToplevelViewer::ActiveToplevelViewer(QObject *parent) : QObject(parent) {}

void ActiveToplevelViewer::componentComplete() {
  if (!m_shellGlobal) return;

  if (!m_workspace && m_toplevelPerWorkspace) {
    if (m_model) {
      QObject::disconnect(m_model, nullptr, this, nullptr);
    }
    m_model = m_shellGlobal->globalToplevels();
    connectToModel(m_model);
  }
}

ShellGlobal *ActiveToplevelViewer::shellGlobal() { return m_shellGlobal; }

void ActiveToplevelViewer::setShellGlobal(ShellGlobal *value) {
  if (m_shellGlobal == value) return;

  if (value) {
    auto cData            = m_shellGlobal->compositor();
    m_toplevelFocusNotify = cData->hasSupportFor(
        wayland::CompositorFeatureSupport::ToplevelFocusNotify);

    m_toplevelPerWorkspace =
        cData->hasSupportFor(
            wayland::CompositorFeatureSupport::MapToplevelToWorkspace) &&
        m_toplevelFocusNotify;

    if (!m_toplevelFocusNotify) {
      // absolutely nothing can be done
    } else if (!m_toplevelPerWorkspace) {
      if (m_model) {
        QObject::disconnect(m_model, nullptr, this, nullptr);
      }
      m_model = value->globalToplevels();
    } else if (m_toplevelPerWorkspace && m_workspace) {
      if (m_model) {
        QObject::disconnect(m_model, nullptr, this, nullptr);
      }
      m_model = m_workspace->toplevels();
    }

    if (m_model) {
      connectToModel(m_model);
    }
  }

  m_shellGlobal = value;
  emit shellGlobalChanged();
}

WorkspaceInstance *ActiveToplevelViewer::workspace() { return m_workspace; }

void ActiveToplevelViewer::setWorkspace(WorkspaceInstance *value) {
  if (m_workspace == value) return;

  if (value && m_toplevelPerWorkspace && m_shellGlobal) {
    m_model = value->toplevels();

    if (m_model) {
      connectToModel(m_model);
    }
  } else if (!value && m_shellGlobal && m_toplevelFocusNotify) {
    m_model = m_shellGlobal->globalToplevels();
    connectToModel(m_model);
  }

  m_workspace = value;
  emit workspaceChanged();
}

ToplevelInstance *ActiveToplevelViewer::toplevel() { return m_toplevel.get(); }

void ActiveToplevelViewer::onToplevelDestroyed() {
  if (!m_model || m_model->size() == 0) {
    m_toplevel = nullptr;
    emit toplevelChanged();
    return;
  }

  setToplevel(m_model->valueAt(0));
}

void ActiveToplevelViewer::onModelToplevelCreated(qsizetype idx) {
  setToplevel(m_model->valueAt(idx));
}

void ActiveToplevelViewer::onModelToplevelRemoved(ToplevelInstance *instance) {

  if (instance == m_toplevel.get()) {
    if (m_model->size() == 0) setToplevel(nullptr);
    else setToplevel(m_model->valueAt(0));
  }
}

void ActiveToplevelViewer::onModelToplevelMoved(qsizetype from, qsizetype to) {
  Q_UNUSED(from)

  if (to > 0) return;

  setToplevel(m_model->valueAt(0));
}

void ActiveToplevelViewer::connectToModel(AbstractToplevelModel *model) {
  if (!model) return;

  QObject::connect(model, &AbstractToplevelModel::toplevelAdded, this,
                   &ActiveToplevelViewer::onModelToplevelCreated);
  QObject::connect(model, &AbstractToplevelModel::toplevelRemoved, this,
                   &ActiveToplevelViewer::onModelToplevelRemoved);
  QObject::connect(model, &AbstractToplevelModel::toplevelMoved, this,
                   &ActiveToplevelViewer::onModelToplevelMoved);

  if (model->size() > 0) {
    setToplevel(model->valueAt(0));
  }
}

void ActiveToplevelViewer::setToplevel(ToplevelInstance *toplevel) {
  if (m_toplevel == toplevel) return;

  if (m_toplevel) {
    QObject::disconnect(m_toplevel, nullptr, this, nullptr);
  }

  m_toplevel = toplevel;

  if (toplevel) {
    QObject::connect(toplevel, &QObject::destroyed, this,
                     &ActiveToplevelViewer::onToplevelDestroyed);
  }

  emit toplevelChanged();
}

} // namespace ns
