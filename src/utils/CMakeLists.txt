qt6_add_library(ns_utils STATIC)

target_sources(ns_utils PRIVATE systeminfo.cpp objectmodel.cpp)

target_include_directories(
  ns_utils
  PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
  PRIVATE ${CMAKE_CURRENT_BINARY_DIR}
)

qt_declare_logging_category(
  ns_utils
  IDENTIFIER "ns::utils::NS_LOG_UTILS"
  HEADER "ns_utils_debug.h"
  CATEGORY_NAME "ns.utils"
  DEFAULT_SEVERITY Debug
)

qt6_add_qml_module(ns_utils URI "ns.plugins.Utils" VERSION 0.2)

target_link_libraries(ns_utils PRIVATE Qt6::Core Qt6::Qml)
