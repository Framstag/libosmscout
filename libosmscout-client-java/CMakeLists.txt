# libosmscout-client-java — JNI bridge library for Java
#
# Builds:
#   libosmscout_client_java.so  — C++ JNI shared library
#   libosmscoutclientjava.jar   — Java classes with native method declarations

# --- JNI detection ---
find_package(JNI REQUIRED)
find_package(Java COMPONENTS Development REQUIRED)

# --- Java source files (absolute paths for out-of-source builds) ---
set(JAVA_SOURCES_DIR ${CMAKE_CURRENT_SOURCE_DIR}/java)
set(JAVA_SOURCES
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/AvailableMapEntry.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/BasemapManager.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/CurrentRoadInfo.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/DescriptionEntry.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/FavoriteLocation.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/FavoriteLocationGroup.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/LaneTurn.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/LocationEntry.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/MapDownloadListener.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/MapDownloadManager.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/MapProvider.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/NavigationController.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/NavigationListener.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/NavigationPosition.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/NavigationState.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/ObjectDescription.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/OSMScoutClient.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/OSMScoutClientBuilder.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/PoiCategories.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/PoiEntry.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/RoadInfo.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/RouteCallback.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/RouteEntry.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/RouteStep.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/RoutingProfile.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/StarredFavoriteLocation.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/TrackPoint.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/TurnType.java
  ${JAVA_SOURCES_DIR}/com/framstag/libosmscout/client/Vehicle.java
)

# --- Java compilation + JNI header generation ---
set(JAVA_CLASSES_DIR ${CMAKE_CURRENT_BINARY_DIR}/java/classes)
set(JNI_HEADERS_DIR ${CMAKE_CURRENT_BINARY_DIR}/java/headers)
set(JNI_HEADER_FILE ${JNI_HEADERS_DIR}/com_framstag_libosmscout_client_OSMScoutClient.h)

# The class files are a side effect of the javac run; this stamp records that the run
# happened, so the jar rule below has a file-level edge to hang off.
set(JAVA_CLASSES_STAMP ${JAVA_CLASSES_DIR}/.javac-stamp)

add_custom_command(
  OUTPUT ${JNI_HEADER_FILE}
         ${JAVA_CLASSES_STAMP}
  # javac only adds class files, so a class whose source was removed would stay in the
  # jar forever; start from an empty directory so the jar mirrors the sources.
  COMMAND ${CMAKE_COMMAND} -E rm -rf ${JAVA_CLASSES_DIR}
  COMMAND ${CMAKE_COMMAND} -E make_directory ${JAVA_CLASSES_DIR}
  # javac -h only adds headers, so a removed or renamed class would leave its
  # header behind in the directory the C++ library includes; start from an empty one.
  COMMAND ${CMAKE_COMMAND} -E rm -rf ${JNI_HEADERS_DIR}
  COMMAND ${CMAKE_COMMAND} -E make_directory ${JNI_HEADERS_DIR}
  COMMAND ${Java_JAVAC_EXECUTABLE} -h ${JNI_HEADERS_DIR} -d ${JAVA_CLASSES_DIR} ${JAVA_SOURCES}
  COMMAND ${CMAKE_COMMAND} -E touch ${JAVA_CLASSES_STAMP}
  DEPENDS ${JAVA_SOURCES}
  COMMENT "Compiling Java sources and generating JNI headers"
)

add_custom_target(java_compile
  DEPENDS ${JNI_HEADER_FILE}
)

# --- Jar packaging ---
set(JAR_FILE ${CMAKE_CURRENT_BINARY_DIR}/libosmscoutclientjava.jar)

# Depends on the files it packages, not on a phony target: a phony dependency carries no
# timestamp, so the jar would keep its old contents after a Java source changed.
add_custom_command(
  OUTPUT ${JAR_FILE}
  COMMAND ${Java_JAR_EXECUTABLE} cf ${JAR_FILE} -C ${JAVA_CLASSES_DIR} .
  DEPENDS ${JAVA_CLASSES_STAMP}
          ${JNI_HEADER_FILE}
          ${JAVA_SOURCES}
  COMMENT "Packaging Java classes into jar"
)

add_custom_target(java_jar ALL
  DEPENDS ${JAR_FILE}
)

# The javac rule is an output of both java_compile and java_jar; without an ordering
# between the targets a parallel build runs the rule twice at once and the two runs
# delete each other's directories.
add_dependencies(java_jar java_compile)

# --- C++ shared library ---
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

set(CLIENT_JAVA_SOURCES
  src/OSMScoutClient.cpp
  # The search scope's extent derivation (issue #20): no JNI, compiled by
  # Tests/SearchScopeExtentTest as well.
  src/search_scope_extent.cpp
)

add_library(osmscout_client_java SHARED
  ${CLIENT_JAVA_SOURCES}
)

target_compile_definitions(osmscout_client_java
  PRIVATE OSMScoutClientJava_EXPORTS
)

target_include_directories(osmscout_client_java
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${JNI_HEADERS_DIR}
    ${CMAKE_CURRENT_BINARY_DIR}/java/headers
    ${JNI_INCLUDE_DIRS}
)

target_link_libraries(osmscout_client_java
  PRIVATE
    OSMScout::OSMScout
    OSMScout::Map
    OSMScout::Client
    ${JNI_LIBRARIES}
)

if(TARGET OSMScout::GPX)
  target_link_libraries(osmscout_client_java
    PRIVATE
      OSMScout::GPX
  )
endif()

if(TARGET OSMScout::MapCairo)
  target_link_libraries(osmscout_client_java
    PRIVATE
      OSMScout::MapCairo
  )
  target_compile_definitions(osmscout_client_java
    PRIVATE
      HAVE_MAP_CAIRO=1
  )
endif()

# Depend on Java compilation so JNI headers exist before C++ compile
add_dependencies(osmscout_client_java java_compile)

# --- Install rules ---
install(TARGETS osmscout_client_java
  RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
  LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
  ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
)

install(FILES ${JAR_FILE}
  DESTINATION "${CMAKE_INSTALL_LIBDIR}"
)
