qt6_add_library(ns_wl_hyprland_toplevel_mapping STATIC)

target_sources(
  ns_wl_hyprland_toplevel_mapping
  PRIVATE hypr_toplevel_manager.cpp hypr_toplevel_handle.cpp
)

target_include_directories(
  ns_wl_hyprland_toplevel_mapping
  PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
)

gen_wayland_protocol(
  wlp-hyprland-toplevel-mapping
  hyprland-toplevel-mapping-v1
  "${CMAKE_CURRENT_SOURCE_DIR}"
)

target_link_libraries(
  ns_wl_hyprland_toplevel_mapping
  PRIVATE
    Qt6::Core
    Qt6::WaylandClient
    Qt6::WaylandClientPrivate
    ns_wl_wlr_toplevel_management
  PUBLIC wlp-hyprland-toplevel-mapping ns_wl_toplevels
)
