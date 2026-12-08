find_package(
  Qt6
  REQUIRED
  COMPONENTS
    Core
    Gui
    Qml
    Quick
    Network
    DBus
    WaylandClient
    WaylandClientPrivate
    ShaderTools
)

set(QT_QML_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml")

qt6_add_executable(nightshell main.cpp)

# target_sources(nightshell PRIVATE)

add_subdirectory(build-info)
add_subdirectory(common)
add_subdirectory(crash)
add_subdirectory(services)
add_subdirectory(wayland)
add_subdirectory(qml)
add_subdirectory(crash-gui)

target_link_libraries(
  nightshell
  PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    ns_common
    ns_crash
    ns_core
    ns_services
    nightshell_configs
    nightshell_components
    ns_shell_root
    ns_shell_rootplugin
    nightshell_utils
    nightshell_wayland
    nightshell_wayland_common
    nightshell_wayland_workspaces
    ns_wl_toplevels
    ns_wl_hyprland
    ns_wl_hyprlandplugin
    ns_build_info
)

if(DEVMODE)
  target_compile_definitions(nightshell PRIVATE QT_QML_DEBUG)

  qt6_add_qml_preview(nightshell)
endif()
