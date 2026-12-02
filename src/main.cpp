#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QUrl>
#include <QtGlobal>

#include "compositor_support.h"
#include "hyprland.h"
#include "keyboard_layout_serializer.h"
#include "shell_global.h"
#include "workspace_manager.h"

int main(int argc, char *argv[]) {
  QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);

  QGuiApplication       app(argc, argv);
  QQmlApplicationEngine engine;

  QObject::connect(
      &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
      [] { QCoreApplication::exit(-1); }, Qt::QueuedConnection);

  ns::wayland::CompositorData compositorData{
      ns::wayland::CompositorSupport::Hyprland};

  ns::wayland::workspaces::WorkspaceManager workspaceManager{
      &compositorData, &app};

  ns::ShellGlobal shellGlobalSingleton{
      &compositorData, &app, &workspaceManager, &app};

  ns::utils::KeyboardLayoutXMLSerializer keyboardLayoutXMLSerializer{
      nullptr, &app};

  ns::wayland::hyprland::Hyprland hyprland{
      {.shellGlobal                 = &shellGlobalSingleton,
       .workspaceManager            = &workspaceManager,
       .keyboardLayoutXMLSerializer = &keyboardLayoutXMLSerializer},
      &app
  };

  engine.setExternalSingletonInstance("org.nightshell", "ShellGlobal",
                                      &shellGlobalSingleton);

  // engine.setExternalSingletonInstance("org.nightshell.Hyprland", "Hyprland",
  //                                     &hyprland);

  engine.loadFromModule("ns", "Main");

  return app.exec();
}
