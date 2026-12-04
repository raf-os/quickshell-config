add_library(ns_build_info INTERFACE)

if(NOT DEFINED GIT_REVISION)
  execute_process(
    COMMAND git rev-parse HEAD
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    OUTPUT_VARIABLE GIT_REVISION
    OUTPUT_STRIP_TRAILING_WHITESPACE
  )
endif()

configure_file(buildinfo.h.in buildinfo.h @ONLY ESCAPE_QUOTES)
target_include_directories(ns_build_info INTERFACE ${CMAKE_CURRENT_BINARY_DIR})
