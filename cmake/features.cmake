# add ccache support
find_program(CCACHE_PROGRAM ccache)
if(CCACHE_PROGRAM)
  set(CCACHE_OPTIONS "" CACHE STRING "options for ccache")
  if(MSVC OR NOT CMAKE_GENERATOR STREQUAL "Xcode")
    # ccache supports MSVC directly since v4.0. For Makefiles/Ninja the
    # compiler is passed as the first argument, so a direct launcher works
    # everywhere (including MSYS2/MinGW on Windows, where a shell script
    # cannot be executed by Ninja via CreateProcess).
    set(CMAKE_C_COMPILER_LAUNCHER   "${CCACHE_PROGRAM}" CACHE INTERNAL "")
    set(CMAKE_CXX_COMPILER_LAUNCHER "${CCACHE_PROGRAM}" CACHE INTERNAL "")
  else()
    # Xcode generator does not pass the compiler as the first argument, so
    # keep the shell wrapper that normalises the command line.
    set(CCCACHE_EXPORTS "")
    foreach(option ${CCACHE_OPTIONS})
      set(CCCACHE_EXPORTS "${CCCACHE_EXPORTS}\nexport ${option}")
    endforeach()
    set(C_LAUNCHER "${CCACHE_PROGRAM}")
    set(CXX_LAUNCHER "${CCACHE_PROGRAM}")
    configure_file("${OSMSCOUT_BASE_DIR_SOURCE}/cmake/launch-c.in" "${CMAKE_BINARY_DIR}/launch-c")
    configure_file("${OSMSCOUT_BASE_DIR_SOURCE}/cmake/launch-cxx.in" "${CMAKE_BINARY_DIR}/launch-cxx")
    execute_process(COMMAND chmod a+rx
      "${CMAKE_BINARY_DIR}/launch-c"
      "${CMAKE_BINARY_DIR}/launch-cxx"
    )
    set(CMAKE_XCODE_ATTRIBUTE_CC         "${CMAKE_BINARY_DIR}/launch-c" CACHE INTERNAL "")
    set(CMAKE_XCODE_ATTRIBUTE_CXX        "${CMAKE_BINARY_DIR}/launch-cxx" CACHE INTERNAL "")
    set(CMAKE_XCODE_ATTRIBUTE_LD         "${CMAKE_BINARY_DIR}/launch-c" CACHE INTERNAL "")
    set(CMAKE_XCODE_ATTRIBUTE_LDPLUSPLUS "${CMAKE_BINARY_DIR}/launch-cxx" CACHE INTERNAL "")
  endif()
endif()

# detect available compiler features and libraries
include(CheckCXXSourceCompiles)
include(CheckPrototypeDefinition)
include(CheckCCompilerFlag)
include(CheckTypeSize)
include(CheckFunctionExists)
include(CheckCXXCompilerFlag)

# detect 32 or 64 bits
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
  set(OSMSCOUT_PLATFORM_X64 ON)
else ()
  set(OSMSCOUT_PLATFORM_X64 OFF)
endif ()

# check for SSE etc.
if(NOT MSVC)
  check_c_compiler_flag(-faltivec HAVE_ALTIVEC)
  check_c_compiler_flag(-mavx HAVE_AVX)
  check_c_compiler_flag(-mmmx HAVE_MMX)
  option(OSMSCOUT_ENABLE_SSE "Enable SSE support (not working on all platforms!)" OFF)
  if(OSMSCOUT_ENABLE_SSE)
    check_c_compiler_flag(-msse HAVE_SSE)
    check_c_compiler_flag(-msse2 HAVE_SSE2)
    check_c_compiler_flag(-msse3 HAVE_SSE3)
    check_c_compiler_flag(-msse4.1 HAVE_SSE4_1)
    check_c_compiler_flag(-msse4.2 HAVE_SSE4_2)
    check_c_compiler_flag(-mssse3 HAVE_SSSE3)
  endif()
  if(HAVE_SSE2)
    try_compile(SSE_OK "${PROJECT_BINARY_DIR}"
        "${PROJECT_SOURCE_DIR}/cmake/TestSSE.c"
        COMPILE_DEFINITIONS "-msse2" )
    if(NOT SSE_OK)
      message(STATUS "SSE test compilation fails")
      set(HAVE_SSE2 FALSE)
    endif()
  endif()
  if(HAVE_SSE2)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -msse2")
  endif()
else()
  set(HAVE_ALTIVEC OFF)
  set(HAVE_AVX ON)
  set(HAVE_MMX ON)
  set(HAVE_SSE ON)
  set(HAVE_SSE2 ON)
  set(HAVE_SSE3 OFF)
  set(HAVE_SSE4_1 OFF)
  set(HAVE_SSE4_2 OFF)
  set(HAVE_SSSE3 OFF)
  if (NOT OSMSCOUT_PLATFORM_X64)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /arch:SSE2")
  endif()
endif()

if(CMAKE_COMPILER_IS_GNUCXX)
  check_cxx_compiler_flag(-fvisibility=hidden HAVE_VISIBILITY)
  if(HAVE_VISIBILITY)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fvisibility=hidden")
  endif()
else()
  set(HAVE_VISIBILITY OFF)
endif()

# check headers exists
include(CheckIncludeFileCXX)
check_include_file(dlfcn.h HAVE_DLFCN_H)
check_include_file(fcntl.h HAVE_FCNTL_H)
check_include_file(inttypes.h HAVE_INTTYPES_H)
check_include_file(memory.h HAVE_MEMORY_H)
check_include_file(stdint.h HAVE_STDINT_H)
check_include_file(stdlib.h HAVE_STDLIB_H)
check_include_file(strings.h HAVE_STRINGS_H)
check_include_file(string.h HAVE_STRING_H)
check_include_file(sys/stat.h HAVE_SYS_STAT_H)
check_include_file(sys/time.h HAVE_SYS_TIME_H)
check_include_file(sys/types.h HAVE_SYS_TYPES_H)
check_include_file(unistd.h HAVE_UNISTD_H)
if(HAVE_STDINT_H AND HAVE_STDLIB_H AND HAVE_INTTYPES_H AND HAVE_STRING_H AND HAVE_MEMORY_H)
  set(STDC_HEADERS ON)
else()
  set(STDC_HEADERS OFF)
endif()

# check data types exists
set(CMAKE_EXTRA_INCLUDE_FILES inttypes.h)
check_type_size(int16_t HAVE_INT16_T)
check_type_size(int32_t HAVE_INT32_T)
check_type_size(int64_t HAVE_INT64_T)
check_type_size(int8_t HAVE_INT8_T)
check_type_size("long long" HAVE_LONG_LONG)
check_type_size(uint16_t HAVE_UINT16_T)
check_type_size(uint32_t HAVE_UINT32_T)
check_type_size(uint64_t HAVE_UINT64_T)
check_type_size(uint8_t HAVE_UINT8_T)
check_type_size("unsigned long long" HAVE_UNSIGNED_LONG_LONG)
set(CMAKE_EXTRA_INCLUDE_FILES wchar.h)
check_type_size(wchar_t SIZEOF_WCHAR_T)
set(CMAKE_EXTRA_INCLUDE_FILES)

# check functions exists
check_function_exists(fseeko HAVE_FSEEKO)
check_function_exists(mmap HAVE_MMAP)
check_function_exists(posix_fadvise HAVE_POSIX_FADVISE)
check_function_exists(posix_madvise HAVE_POSIX_MADVISE)
check_function_exists(mallinfo2 HAVE_MALLINFO2)

# prefer static libraries if shared are disabled
if(NOT BUILD_SHARED_LIBS AND (CMAKE_COMPILER_IS_GNUCXX OR CMAKE_COMPILER_IS_CLANGXX OR CMAKE_COMPILER_IS_GNUCC))
  set(CMAKE_FIND_LIBRARY_SUFFIXES .a ${CMAKE_FIND_LIBRARY_SUFFIXES})
endif()

# check libraries and tools
macro(target_exists target var)
  if(TARGET ${target})
    set(${var} 1)
  else()
    set(${var} 0)
  endif()
endmacro()

find_package(Catch2 3)

if(NOT IOS)
  find_package(Marisa)
endif()
set(HAVE_LIB_MARISA ${MARISA_FOUND})
set(OSMSCOUT_HAVE_LIB_MARISA ${HAVE_LIB_MARISA})
set(OSMSCOUT_IMPORT_HAVE_LIB_MARISA ${MARISA_FOUND})

find_package(LibXml2)
if (TARGET LibXml2::LibXml2 AND NOT BUILD_SHARED_LIBS)
  # seems that FindLibXml2.cmake don't handle static libraries properly
  # as a workaround we append PC_LIBXML_STATIC_LIBRARIES to LIBXML2_LIBRARIES
  set(LIBXML2_LIBRARIES ${LIBXML2_LIBRARIES} ${PC_LIBXML_STATIC_LIBRARIES})

  if (CMAKE_COMPILER_IS_GNUCXX OR CMAKE_COMPILER_IS_CLANGXX OR CMAKE_COMPILER_IS_GNUCC)
    # Libxml contains tiny http client that is using libc gethostbyname and getaddrinfo.
    # These functions are using dlopen in glibc, so it requires libdl dependency
    # and glibc libraries at runtime! Resulted binary is not fully static.
    list(APPEND LIBXML2_LIBRARIES "dl")
  endif()
endif()
target_exists(LibXml2::LibXml2 HAVE_LIB_XML)
target_exists(LibXml2::LibXml2 OSMSCOUT_GPX_HAVE_LIB_XML)

find_package(Protobuf)
if (TARGET protobuf::libprotobuf AND NOT EXISTS ${PROTOBUF_PROTOC_EXECUTABLE})
  message(STATUS "Protobuf library found, but protoc compiler is missing")
  set(HAVE_LIB_PROTOBUF FALSE)
else()
  target_exists(protobuf::libprotobuf HAVE_LIB_PROTOBUF)
endif()

find_package(ZLIB)
target_exists(ZLIB::ZLIB HAVE_LIB_ZLIB)

find_package(LibLZMA)

find_package(PNG)
target_exists(PNG::PNG HAVE_LIB_PNG)

# A library that includes png.h has to compile against the header of the libpng it links. The
# include directories of an imported target are system include directories of its consumers, and
# the compiler searches those only after the consumer's own ones, so a directory that another
# dependency contributes and that happens to hold a png.h silently shadows the header of the
# linked library. The macOS CI runner is such a host: the Headers directory of its Mono framework
# holds a png.h of 1.4.12 next to the fontconfig and FreeType headers, and the Cairo backend
# includes png.h (LoaderPNG, for a pattern image) while linking both for its font support. The
# backend then decoded against a header older than its library, png_create_read_struct returned
# NULL and MapPainterCairoPatternTest reported a pattern it could serve as unloadable
# (the OS X cmake job failed with "libpng warning: Application built with libpng-1.4.12 but
# running with 1.6.58"). Asking for no system treatment keeps the png.h of the linked libpng in
# front, whatever else a host puts on the include path (the property needs CMake 3.23; an older
# configure ignores it, and a host with such a directory in front would keep the old behaviour).
if(TARGET PNG::PNG)
  set_property(TARGET PNG::PNG PROPERTY IMPORTED_NO_SYSTEM TRUE)
endif()

find_package(Cairo)
if(CAIRO_FOUND)
  option(CAIRO_STATIC "Switch on if the found cairo library is static" OFF)
  if(CAIRO_STATIC)
    add_definitions(-DCAIRO_WIN32_STATIC_BUILD)
  endif()
  mark_as_advanced(CAIRO_STATIC)
endif()
set(HAVE_LIB_CAIRO ${CAIRO_FOUND})

find_package(LibAgg)
set(HAVE_LIB_AGG ${LIBAGG_FOUND})

find_package(Freetype)
target_exists(Freetype::Freetype HAVE_LIB_FREETYPE)

# The pango-less cairo path can draw the face of a configured font file directly, when the
# cairo build offers the FreeType font backend. The header and the symbol are both checked,
# because the FreeType backend of cairo is a build option of cairo itself.
if(FREETYPE_FOUND AND CAIRO_FOUND)
  include(CheckCXXSourceCompiles)

  set(CMAKE_REQUIRED_INCLUDES ${CAIRO_INCLUDE_DIRS} ${FREETYPE_INCLUDE_DIRS})
  set(CMAKE_REQUIRED_LIBRARIES ${CAIRO_LIBRARIES} ${FREETYPE_LIBRARIES})

  check_cxx_source_compiles(
    "#include <cairo-ft.h>
     #include <ft2build.h>
     #include FT_FREETYPE_H
     int main() {
       FT_Library library;
       if (FT_Init_FreeType(&library) != 0) { return 1; }
       FT_Face face;
       cairo_font_face_t *fontFace = cairo_ft_font_face_create_for_ft_face(face, 0);
       return fontFace != nullptr ? 0 : 1;
     }"
    OSMSCOUT_MAP_CAIRO_HAVE_LIB_CAIRO_FT
  )

  unset(CMAKE_REQUIRED_INCLUDES)
  unset(CMAKE_REQUIRED_LIBRARIES)
endif()

find_package(Pango)
set(HAVE_LIB_PANGO ${PANGO_FOUND})
set(OSMSCOUT_MAP_CAIRO_HAVE_LIB_PANGO ${PANGOCAIRO_FOUND})
set(OSMSCOUT_MAP_SVG_HAVE_LIB_PANGO ${PANGOFT2_FOUND})

# The font configuration is what the Cairo backend falls back to where its text stack cannot be
# handed a configured font file (Pango before 1.56); it is not a build requirement
find_package(Fontconfig QUIET)

# A configured font name may be a font family or a font file. The map library
# reads the family out of a file where FreeType is available; the Cairo backend
# additionally makes the file itself resolvable to its text stack, with the
# font configuration where the stack cannot be handed a file directly.
set(OSMSCOUT_MAP_HAVE_LIB_FREETYPE ${HAVE_LIB_FREETYPE})
set(OSMSCOUT_MAP_CAIRO_HAVE_LIB_FREETYPE ${HAVE_LIB_FREETYPE})
set(OSMSCOUT_MAP_CAIRO_HAVE_LIB_FONTCONFIG ${Fontconfig_FOUND})

find_package(harfbuzz)
target_exists(harfbuzz::harfbuzz HAVE_LIB_HARFBUZZ)

set(OpenGL_GL_PREFERENCE "GLVND") # Prever non-legacy OpenGL libraries
find_package(OpenGL)
set(HAVE_LIB_OPENGL ${OPENGL_FOUND})

find_package(GLEW)

find_package(glm)
if(NOT TARGET glm::glm)
  message(STATUS "glm NOT found")
  find_package(Git QUIET)
  if(Git_FOUND)
    option(OSMSCOUT_DOWNLOAD_GLM_IF_NOT_FOUND "Load GLM via Git automatically if the library was not found offline" OFF)
	if(OSMSCOUT_DOWNLOAD_GLM_IF_NOT_FOUND)
      set(GLM_ROOT_DIR ${CMAKE_BINARY_DIR}/glm)
      execute_process(
        COMMAND ${GIT_EXECUTABLE} clone https://github.com/g-truc/glm.git --recursive ${GLM_ROOT_DIR}
        WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
        RESULT_VARIABLE git_result
        OUTPUT_VARIABLE git_output)
      find_package(GLM)
	endif()
	mark_as_advanced(OSMSCOUT_DOWNLOAD_GLM_IF_NOT_FOUND)
  endif()
endif()

find_package(glfw3)

set(QT5_REQUIRED_COMPONENTS Core Gui Widgets Qml Quick Svg Location Positioning Multimedia LinguistTools)
set(QT6_REQUIRED_COMPONENTS Core Core5Compat Gui Widgets Qml Quick Svg Positioning Multimedia LinguistTools)

# Qt5 and Qt6 both create identical unversioned convenience alias targets
# (Qt::Core, Qt::Gui, Qt::Multimedia, ...), guarded by "if (NOT TARGET Qt::X)"
# in their respective Config.cmake files. Since we may speculatively try both
# Qt5 and Qt6 when QT_VERSION_PREFERRED is not set, calling find_package() for
# both versions in the *same* process would let whichever succeeds first
# permanently "claim" those aliases - even if it is later rejected because some
# other required component (e.g. Multimedia) is missing - leaving downstream
# targets linked against a mix of Qt5 and Qt6 libraries (CMake errors like
# "The INTERFACE_QT_MAJOR_VERSION property of ... does not agree with the
# value of QT_MAJOR_VERSION already determined for ...").
# Simply disabling versionless-alias creation while probing is *not* safe
# either: some Qt6 modules (e.g. Qml, Quick, Multimedia) reference the
# unversioned Qt::Network / Qt::OpenGL aliases directly in their own exported
# target properties, so suppressing alias creation makes find_package(Qt6...)
# fail outright with a hard configure error, even when Qt6 is fully installed.
# To detect which Qt version is available without any of these side effects,
# probe each candidate version in an isolated child CMake process (which can't
# pollute the main configure's target namespace), and only perform a single,
# real, in-process find_package() call for the version that is finally chosen.
function(osmscout_probe_qt major_version components out_var)
  set(_probe_dir "${CMAKE_BINARY_DIR}/CMakeFiles/qt_probe_${major_version}")
  file(MAKE_DIRECTORY "${_probe_dir}")
  string(REPLACE ";" " " _components_str "${components}")
  set(_min_version "")
  if (major_version EQUAL 5)
    set(_min_version " 5.15")
  endif ()
  file(WRITE "${_probe_dir}/CMakeLists.txt"
    "cmake_minimum_required(VERSION 3.16)\n"
    # Use LANGUAGES CXX (not NONE): Qt's Config search relies on
    # CMAKE_LIBRARY_ARCHITECTURE (the multiarch triplet, e.g. x86_64-linux-gnu),
    # which is only populated once a compiler has been detected.
    "project(qt_probe LANGUAGES CXX)\n"
    "find_package(Qt${major_version}${_min_version} COMPONENTS ${_components_str} QUIET)\n"
    "if (NOT Qt${major_version}_FOUND)\n"
    "  message(FATAL_ERROR \"Qt${major_version} not fully available\")\n"
    "endif ()\n")
  # Forward the relevant path/toolchain hints so the probe looks in the same
  # places the main configure would (vcpkg toolchain, custom Qt/prefix paths, ...).
  set(_forward_args)
  foreach (_var CMAKE_PREFIX_PATH CMAKE_TOOLCHAIN_FILE CMAKE_FIND_ROOT_PATH
                Qt5_DIR Qt6_DIR QT_ADDITIONAL_PACKAGES_PREFIX_PATH
                QT_ADDITIONAL_HOST_PACKAGES_PREFIX_PATH)
    if (DEFINED ${_var} AND NOT "${${_var}}" STREQUAL "")
      list(APPEND _forward_args "-D${_var}=${${_var}}")
    endif ()
  endforeach ()
  execute_process(
    COMMAND "${CMAKE_COMMAND}" ${_forward_args} -S "${_probe_dir}" -B "${_probe_dir}/build"
    RESULT_VARIABLE _probe_result
    OUTPUT_QUIET
    ERROR_QUIET
  )
  if (_probe_result EQUAL 0)
    set(${out_var} TRUE PARENT_SCOPE)
  else ()
    set(${out_var} FALSE PARENT_SCOPE)
  endif ()
endfunction()

if (QT_VERSION_PREFERRED AND QT_VERSION_PREFERRED EQUAL 5)
  message(STATUS "Checking Qt5 availability (explicitly preferred)...")
  set(QT5_TRIED 1)
  osmscout_probe_qt(5 "${QT5_REQUIRED_COMPONENTS}" QT5_AVAILABLE)
  if (QT5_AVAILABLE)
    message(STATUS "Choosing Qt5, since explicitly preferred")
    set(QT_VERSION_MAJOR 5)
  else ()
    message(STATUS "Qt5 NOT found")
  endif ()
endif ()

if (QT_VERSION_PREFERRED AND QT_VERSION_PREFERRED EQUAL 6)
  message(STATUS "Checking Qt6 availability (explicitly preferred)...")
  set(QT6_TRIED 1)
  osmscout_probe_qt(6 "${QT6_REQUIRED_COMPONENTS}" QT6_AVAILABLE)
  if (QT6_AVAILABLE)
    message(STATUS "Choosing Qt6, since explicitly preferred")
    set(QT_VERSION_MAJOR 6)
  else ()
    message(STATUS "Qt6 NOT found")
  endif ()
endif ()

if (NOT QT_VERSION_MAJOR AND NOT QT6_TRIED)
  message(STATUS "Checking Qt6 availability (implicitly preferred version)...")
  osmscout_probe_qt(6 "${QT6_REQUIRED_COMPONENTS}" QT6_AVAILABLE)
  if (QT6_AVAILABLE)
    message(STATUS "Choosing Qt6, since implicitly preferred")
    set(QT_VERSION_MAJOR 6)
  else ()
    message(STATUS "Qt6 NOT found")
  endif ()
endif ()

if (NOT QT_VERSION_MAJOR AND NOT QT5_TRIED)
  message(STATUS "Checking Qt5 availability (implicitly preferred version)...")
  osmscout_probe_qt(5 "${QT5_REQUIRED_COMPONENTS}" QT5_AVAILABLE)
  if (QT5_AVAILABLE)
    message(STATUS "Choosing Qt5, since implicitly preferred")
    set(QT_VERSION_MAJOR 5)
  else ()
    message(STATUS "Qt5 NOT found")
  endif ()
endif ()

# Now that a single Qt version has been chosen (if any), perform the one real,
# in-process find_package() call for it. Since this is the only find_package()
# call for Qt in the whole configure run, its default (non-suppressed)
# versionless-alias creation works correctly and consistently.
if (QT_VERSION_MAJOR)
  set(QT_FOUND 1)
  set(QT_DEFAULT_MAJOR_VERSION ${QT_VERSION_MAJOR})
  if (QT_VERSION_MAJOR EQUAL 5)
    find_package(Qt5 5.15 COMPONENTS ${QT5_REQUIRED_COMPONENTS} QUIET)
  else ()
    find_package(Qt6 COMPONENTS ${QT6_REQUIRED_COMPONENTS} QUIET)
  endif ()
endif ()

if(QT_FOUND)
  message(STATUS "Qt version used: ${QT_VERSION_MAJOR}")
  option(QT_QML_DEBUG "Build with QML debugger support" OFF)
  mark_as_advanced(QT_QML_DEBUG)

  if (Qt5_FOUND)
    if (TARGET Qt5::Core AND TARGET Qt5::Gui AND TARGET Qt5::Widgets AND TARGET Qt5::Svg)
      message(STATUS "Qt5 map dependencies found")
      set(QT_MAP_DEPENDENCIES_FOUND 1)
    else()
      message(STATUS "Qt5 map dependencies NOT found")
      set(QT_MAP_DEPENDENCIES_FOUND 0)
    endif()
    if (TARGET Qt5::Core AND TARGET Qt5::Gui AND TARGET Qt5::Widgets AND TARGET Qt5::Svg AND TARGET Qt5::Qml AND TARGET Qt5::Quick AND TARGET Qt5::Network AND TARGET Qt5::Location AND TARGET Qt5::Multimedia)
      message(STATUS "Qt5 client dependencies found")
      set(QT_CLIENT_DEPENDENCIES_FOUND 1)
    else()
      message(STATUS "Qt5 client dependencies NOT found")
      set(QT_CLIENT_DEPENDENCIES_FOUND 0)
    endif()
  endif()

  if (Qt6_FOUND)
    if (TARGET Qt6::Core AND TARGET Qt6::Gui AND TARGET Qt6::Widgets AND TARGET Qt6::Svg)
      message(STATUS "Qt6 map dependencies found")
      set(QT_MAP_DEPENDENCIES_FOUND 1)
    endif()
    if (TARGET Qt6::Core AND TARGET Qt6::Gui AND TARGET Qt6::Widgets AND TARGET Qt6::Svg AND TARGET Qt6::Qml AND TARGET Qt6::Quick AND TARGET Qt6::Network AND TARGET Qt6::Multimedia)
      message(STATUS "Qt6 client dependencies found")
      set(QT_CLIENT_DEPENDENCIES_FOUND 1)
    endif()
  endif()

  if (Qt5_FOUND)
    set(HAVE_LIB_QT5_GUI ${Qt5Gui_FOUND})
    set(HAVE_LIB_QT5_WIDGETS ${Qt5Widgets_FOUND})
  else()
    set(HAVE_LIB_QT5_GUI ${Qt6Gui_FOUND})
    set(HAVE_LIB_QT5_WIDGETS ${Qt6Widgets_FOUND})
  endif()
endif ()

find_package(OpenMP QUIET)
set(OSMSCOUT_HAVE_OPENMP ${OPENMP_FOUND})

find_package(Doxygen QUIET)
#find_package(SWIG QUIET)
#find_package(JNI QUIET)
#find_package(PythonInterp QUIET)
#find_package(PythonLibs QUIET)
set(Matlab_FIND_COMPONENTS MX_LIBRARY)
find_package(MATLAB QUIET)

option(OSMSCOUT_BUILD_WITH_PIPER "Enable Piper TTS (libpiper) support if available" ON)
if(OSMSCOUT_BUILD_WITH_PIPER)
  find_package(Piper QUIET)
endif()
target_exists(Piper::Piper HAVE_LIB_PIPER)
set(OSMSCOUT_HAVE_LIB_PIPER ${HAVE_LIB_PIPER})

find_package(Gperftools QUIET)
set(HAVE_LIB_GPERFTOOLS ${GPERFTOOLS_FOUND})
if(GPERFTOOLS_FOUND)
  set(GPERFTOOLS_USAGE ON)
else()
  set(GPERFTOOLS_USAGE OFF)
endif()

# A sanitizer runtime interposes malloc/free just as gperftools' tcmalloc does, so a binary that links
# both lets each allocator free the other's pointers: the mismatch shows up as
# "Attempt to free invalid pointer" of the tool's own allocator, with the offending free in the first
# library that frees a pointer the other allocator handed out (see
# openspec/changes/fix-sanitizer-allocator-conflict). The heap profiler is therefore off in a
# configuration that enables a sanitizer; -DPERF_TEST_GPERFTOOLS_USAGE=ON overrides that deliberately.
set(OSMSCOUT_SANITIZER_USAGE OFF)
if(LLVM_USE_SANITIZER)
  set(OSMSCOUT_SANITIZER_USAGE ON)
endif()
if("${CMAKE_C_FLAGS} ${CMAKE_CXX_FLAGS} ${CMAKE_EXE_LINKER_FLAGS} ${CMAKE_MODULE_LINKER_FLAGS} ${CMAKE_SHARED_LINKER_FLAGS}"
   MATCHES "fsanitize")
  set(OSMSCOUT_SANITIZER_USAGE ON)
endif()
if(OSMSCOUT_SANITIZER_USAGE AND GPERFTOOLS_USAGE)
  message(STATUS "heap profiler (Gperftools) disabled: this configuration enables a sanitizer runtime, whose allocator has to be the only interposer")
  set(GPERFTOOLS_USAGE OFF)
endif()

find_package(Direct2D)

find_package(Threads)
if(THREADS_HAVE_PTHREAD_ARG)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${THREADS_PTHREAD_ARG}")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${THREADS_PTHREAD_ARG}")
endif()

try_compile(PTHREAD_NAME_OK "${PROJECT_BINARY_DIR}"
  "${PROJECT_SOURCE_DIR}/cmake/TestPThreadName.cpp")
if(PTHREAD_NAME_OK)
  set(OSMSCOUT_PTHREAD_NAME TRUE)
endif()

if(MSVC)
  set(HAVE_STD_EXECUTION 1)
else()
   find_package(TBB QUIET)
   if (TBB_FOUND)
   try_compile(TBB_HAS_SCHEDULER_INIT "${PROJECT_BINARY_DIR}"
         "${PROJECT_SOURCE_DIR}/cmake/TestTBBSchedulerInit.cpp"
         LINK_LIBRARIES TBB::tbb)
   endif()
   set(HAVE_STD_EXECUTION ${TBB_FOUND})
endif()

find_program(HUGO_PATH hugo)

# Find Skia
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
  pkg_check_modules(SKIA skia)
endif()

if(NOT SKIA_FOUND)
  # Skia headers use #include "include/core/..." so the include root
  # must be the parent of the directory containing 'include/'.
  # Try standard layout: /usr/include/skia/include/core/SkCanvas.h
  # Try flat layout:    /usr/include/core/SkCanvas.h
  #
  # We check common install locations directly since find_path()
  # may not search all system paths in all CMake versions.
  set(SKIA_HEADER_CANDIDATES
    "/usr/include/skia/include/core/SkCanvas.h"
    "/usr/local/include/skia/include/core/SkCanvas.h"
    "/usr/include/core/SkCanvas.h"
    "/usr/local/include/core/SkCanvas.h"
  )
  foreach(candidate IN LISTS SKIA_HEADER_CANDIDATES)
    if(EXISTS "${candidate}")
      get_filename_component(SKIA_INCLUDE_DIRS "${candidate}" PATH)
      # Go up two levels: from .../core/SkCanvas.h to .../include/core/SkCanvas.h
      # we need the root that makes #include "include/core/..." resolve.
      # For flat layout (/usr/include/core/SkCanvas.h), root = /usr
      # For standard layout (/usr/include/skia/include/core/SkCanvas.h), root = /usr/include/skia
      get_filename_component(SKIA_INCLUDE_DIRS "${SKIA_INCLUDE_DIRS}" PATH)
      get_filename_component(SKIA_INCLUDE_DIRS "${SKIA_INCLUDE_DIRS}" PATH)
      break()
    endif()
  endforeach()
  find_library(SKIA_LIBRARY skia
    PATH_SUFFIXES lib
  )
  if(SKIA_INCLUDE_DIRS AND SKIA_LIBRARY)
    set(SKIA_FOUND TRUE)
  endif()
endif()

if(SKIA_FOUND AND NOT TARGET Skia::skia)
  # Some Skia packages (e.g. MSYS2 mingw) install headers under
  # <prefix>/include/skia/include/core/ (nested include/ dir).
  # The pkg-config file may point to <prefix>/include/skia which
  # misses the inner include/. Detect and fix.
  set(_skia_need_include_subdir FALSE)
  foreach(_dir ${SKIA_INCLUDE_DIRS})
    if(NOT EXISTS "${_dir}/core/SkCanvas.h")
      set(_skia_need_include_subdir TRUE)
    endif()
  endforeach()
  if(_skia_need_include_subdir)
    set(_skia_fixed_dirs "")
    foreach(_dir ${SKIA_INCLUDE_DIRS})
      list(APPEND _skia_fixed_dirs "${_dir}")
      if(EXISTS "${_dir}/include/core/SkCanvas.h")
        list(APPEND _skia_fixed_dirs "${_dir}/include")
      endif()
    endforeach()
    set(SKIA_INCLUDE_DIRS ${_skia_fixed_dirs})
  endif()

  # pkg_check_modules sets SKIA_LIBRARIES (plural, library names only);
  # find_library sets SKIA_LIBRARY (singular, full path).
  # Resolve to a full path via find_library if needed.
  if(NOT SKIA_LIBRARY)
    if(SKIA_LIBRARIES)
      find_library(SKIA_LIBRARY NAMES ${SKIA_LIBRARIES}
        PATHS ${SKIA_LIBRARY_DIRS}
        PATH_SUFFIXES lib lib64
        NO_DEFAULT_PATH)
    endif()
    # Fallback: try without hints
    if(NOT SKIA_LIBRARY)
      find_library(SKIA_LIBRARY skia)
    endif()
  endif()
  if(SKIA_LIBRARY)
    add_library(Skia::skia UNKNOWN IMPORTED)
    set_target_properties(Skia::skia PROPERTIES
      IMPORTED_LOCATION "${SKIA_LIBRARY}"
      INTERFACE_INCLUDE_DIRECTORIES "${SKIA_INCLUDE_DIRS}"
    )
  else()
    set(SKIA_FOUND FALSE)
  endif()
endif()

mark_as_advanced(SKIA_INCLUDE_DIRS SKIA_LIBRARY)

# Detect Skia SVG module (SkSVGDOM) for SVG icon support
# If unavailable, nanosvg fallback is used instead
set(OSMSCOUT_HAVE_SKIA_SVG OFF CACHE INTERNAL "Skia SVG module available")
if(SKIA_FOUND)
  include(CheckIncludeFileCXX)
  include(CheckCXXSourceRuns)
  set(CMAKE_REQUIRED_INCLUDES ${SKIA_INCLUDE_DIRS})
  set(CMAKE_REQUIRED_LIBRARIES ${SKIA_LIBRARY})
  unset(SKIA_RUNTIME_WORKS CACHE)

  # Verify Skia actually works at runtime. Some Skia packages are built with
  # CPU instructions (AVX-512, etc.) not available on every runner, which
  # only shows up once real rendering code is executed.
  check_cxx_source_runs(
    "#include <core/SkBitmap.h>
#include <core/SkCanvas.h>
#include <core/SkColor.h>
#include <core/SkImageInfo.h>
#include <core/SkPaint.h>
#include <core/SkSurface.h>
     int main() {
       auto info = SkImageInfo::Make(8, 8,
                                     kRGBA_8888_SkColorType,
                                     kPremul_SkAlphaType);
       auto surface = SkSurfaces::Raster(info);
       if (!surface) { return 1; }
       SkPaint paint;
       paint.setColor(SK_ColorRED);
       surface->getCanvas()->drawPaint(paint);
       return 0;
     }"
    SKIA_RUNTIME_COMPATIBLE
  )

  if(NOT SKIA_RUNTIME_COMPATIBLE)
    message(STATUS "Skia runtime check failed — disabling Skia backend")
    set(SKIA_FOUND FALSE)
  endif()
endif()

if(SKIA_FOUND)
  include(CheckIncludeFileCXX)
  set(CMAKE_REQUIRED_INCLUDES ${SKIA_INCLUDE_DIRS})
  CHECK_INCLUDE_FILE_CXX(svg/include/SkSVGDOM.h HAVE_SKIA_SVG_HEADER)
  if(HAVE_SKIA_SVG_HEADER)
    # Verify SVG symbols are actually in libskia (not just headers)
    include(CheckCXXSourceCompiles)
    set(CMAKE_REQUIRED_INCLUDES ${SKIA_INCLUDE_DIRS})
    set(CMAKE_REQUIRED_LIBRARIES ${SKIA_LIBRARY})
    check_cxx_source_compiles("
      #include <svg/include/SkSVGDOM.h>
      int main() {
        auto stream = SkFILEStream(\"test.svg\");
        auto dom = SkSVGDOM::Make(stream);
        return dom ? 0 : 1;
      }
    " SKIA_SVG_WORKS)
    if(SKIA_SVG_WORKS)
      set(OSMSCOUT_HAVE_SKIA_SVG ON CACHE INTERNAL "Skia SVG module available")
      message(STATUS "Skia SVG module detected — SkSVGDOM will be used for SVG icons")
    else()
      message(STATUS "Skia SVG headers found but module not compiled in libskia — nanosvg fallback")
    endif()
  else()
    message(STATUS "Skia SVG headers not found — nanosvg fallback")
  endif()
endif()

# nlohmann_json (header-only): system installation, else the vendored copy
include(nlohmann_json)

# Find httplib (used by MCPServer).
# Upstream cpp-httplib is normally header-only, but several distributions
# (e.g. Debian/Ubuntu's libcpp-httplib-dev) ship it split into a plain
# declaration header (httplib.h) plus a separately compiled shared library
# (libcpp-httplib.so), exposed via a "cpp-httplib" pkg-config module. In that
# case we must link against the library, not just include the header, or we
# get "undefined reference to httplib::..." linker errors. Prefer pkg-config
# so we pick up the right library (and its required compile definitions,
# e.g. CPPHTTPLIB_OPENSSL_SUPPORT) when available, and fall back to a plain
# header-only detection otherwise.
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
  pkg_check_modules(PC_HTTPLIB QUIET IMPORTED_TARGET cpp-httplib)
endif()

if(PC_HTTPLIB_FOUND)
  add_library(httplib::httplib ALIAS PkgConfig::PC_HTTPLIB)
  set(HAVE_HTTPLIB TRUE)
else()
  include(CheckIncludeFileCXX)
  check_include_file_cxx(httplib.h HAVE_HTTPLIB)
  if(HAVE_HTTPLIB AND NOT TARGET httplib::httplib)
    add_library(httplib::httplib INTERFACE IMPORTED)
  endif()
endif()

# prepare cmake variables for configuration files
set(OSMSCOUT_HAVE_INT16_T ${HAVE_INT16_T})
set(OSMSCOUT_HAVE_INT32_T ${HAVE_INT32_T})
set(OSMSCOUT_HAVE_INT64_T ${HAVE_INT64_T})
set(OSMSCOUT_HAVE_INT8_T ${HAVE_INT8_T})
set(OSMSCOUT_HAVE_LONG_LONG ${HAVE_LONG_LONG})
set(OSMSCOUT_HAVE_SSE2 ${HAVE_SSE2})
set(OSMSCOUT_HAVE_STDINT_H ${HAVE_STDINT_H})
set(OSMSCOUT_HAVE_STD_WSTRING ${HAVE_STD__WSTRING})
set(OSMSCOUT_HAVE_UINT16_T ${HAVE_UINT16_T})
set(OSMSCOUT_HAVE_UINT32_T ${HAVE_UINT32_T})
set(OSMSCOUT_HAVE_UINT64_T ${HAVE_UINT64_T})
set(OSMSCOUT_HAVE_UINT8_T ${HAVE_UINT8_T})
set(OSMSCOUT_HAVE_ULONG_LONG ${HAVE_UNSIGNED_LONG_LONG})
