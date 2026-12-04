#include <array>
#include <csignal>
#include <type_traits>
#include <utility>

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QString>
#include <QStringView>
#include <QUrl>
#include <QtGlobal>
#include <unistd.h>

#include "compositor_support.h"
#include "crash_handler.h"
#include "hyprland.h"
#include "instance_info.h"
#include "keyboard_layout_serializer.h"
#include "shell_global.h"
#include "workspace_manager.h"

namespace {
constexpr std::array<char, 63> digits63{
    "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"};

template <typename T>
  requires std::is_integral_v<T>
QString toBase62(T number) {
  // 62 + null terminator
  QString result;

  while (number > 0) {
    result.append(digits63.at(number % 62));
    number /= 62;
  }

  return result;
}
} // namespace

int main(int argc, char *argv[]) {
  if (ns::crash::check_is_crash()) {
    return 0;
  }

  ns::crash::init_crash_handler();

  QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);
  QGuiApplication::setApplicationName("nightshell");

  QGuiApplication       app(argc, argv);
  QQmlApplicationEngine engine;

  auto        now = QDateTime::currentDateTime();
  const pid_t pid = getpid();

  auto inst       = InstanceInfo::current();
  inst.instanceId = toBase62(pid) + toBase62(now.currentSecsSinceEpoch());
  inst.pid        = pid;
  inst.launchTime = std::move(now);

  store_instance_info(inst);

  // raise(SIGSEGV);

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
