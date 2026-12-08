#pragma once

#include "gamemode.h"
#include "hypr_toplevel_manager.h"
#include "shell_global.h"
#include "toplevel_manager.h"
#include "workspace_manager.h"

namespace ns::wayland::hyprland {
class HyprlandPrivate {
public:
  workspaces::WorkspaceManager *workspaceManager    = nullptr;
  toplevels::ToplevelManager   *toplevelManager     = nullptr;
  ns::ShellGlobal              *shellGlobal         = nullptr;
  ns::services::Gamemode       *gamemodeService     = nullptr;
  HyprToplevelMappingManager   *hyprToplevelManager = nullptr;
};
} // namespace ns::wayland::hyprland
