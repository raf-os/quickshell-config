ns_qml_module(
  ns_shell_components
  URI "ns.components"
  VERSION 0.1
  FILES StyledText.qml SMouseArea.qml
)

ns_link_modules(ns_shell_components ns_shell_root)
