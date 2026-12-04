# Provides the imported target nlohmann_json::nlohmann_json.
#
# A system installation of nlohmann_json is preferred. When there is none,
# the copy vendored in dependencies/nlohmann_json is used instead. Either way
# the headers are included as <nlohmann/json.hpp> and <nlohmann/json_fwd.hpp>.
#
# Sets OSMSCOUT_NLOHMANN_JSON_VENDORED when the vendored copy is used.

if(TARGET nlohmann_json::nlohmann_json)
  return()
endif()

find_package(nlohmann_json QUIET)

if(TARGET nlohmann_json::nlohmann_json)
  set(OSMSCOUT_NLOHMANN_JSON_VENDORED OFF)
  message(STATUS "nlohmann_json: using system installation (${nlohmann_json_DIR})")
else()
  set(OSMSCOUT_NLOHMANN_JSON_VENDORED ON)
  set(_osmscout_nlohmann_dir "${CMAKE_CURRENT_LIST_DIR}/../dependencies/nlohmann_json")
  get_filename_component(_osmscout_nlohmann_dir "${_osmscout_nlohmann_dir}" ABSOLUTE)
  add_library(nlohmann_json::nlohmann_json INTERFACE IMPORTED)
  set_target_properties(nlohmann_json::nlohmann_json PROPERTIES
    INTERFACE_INCLUDE_DIRECTORIES "${_osmscout_nlohmann_dir}")
  message(STATUS "nlohmann_json: system installation not found, using vendored copy")
  unset(_osmscout_nlohmann_dir)

  # Public headers of the client library include <nlohmann/json_fwd.hpp>, so
  # an installation that has no system nlohmann_json has to provide it.
  install(DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/../dependencies/nlohmann_json/nlohmann"
          DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
endif()
