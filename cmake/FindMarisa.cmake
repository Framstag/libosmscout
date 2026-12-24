# - Try to find Marisa
# Once done, this will define
#
#  MARISA_FOUND - system has MARISA
#  MARISA_INCLUDE_DIRS - the MARISA include directories
#  MARISA_LIBRARIES - link these to use MARISA
#
# Set MARISA_ROOT (or MARISA_HOME), as a CMake or an environment variable, if
# marisa is not installed in one of the standard locations.
#
# On iOS the installed marisa is the one of the build host, so it is never
# searched for. Marisa is only used if MARISA_INCLUDE_DIRS or MARISA_ROOT names
# the directory of its headers. As the libraries are static there, the marisa
# library itself is linked by the application: MARISA_LIBRARIES is optional.
#
INCLUDE(FindPackageHandleStandardArgs)

IF(IOS)
  FIND_PATH(MARISA_INCLUDE_DIRS
      NAMES marisa.h
      HINTS ${MARISA_ROOT}
            ${MARISA_HOME}
            $ENV{MARISA_ROOT}
            $ENV{MARISA_HOME}
      PATH_SUFFIXES include lib
      NO_DEFAULT_PATH
      NO_CMAKE_FIND_ROOT_PATH
  )

  # A directory given by the user is not checked by FIND_PATH
  SET(MARISA_HEADER_FOUND FALSE)
  IF(MARISA_INCLUDE_DIRS)
    GET_FILENAME_COMPONENT(_marisa_include_dir "${MARISA_INCLUDE_DIRS}" ABSOLUTE)
    IF(EXISTS "${_marisa_include_dir}/marisa.h")
      SET(MARISA_HEADER_FOUND TRUE)
    ELSE()
      MESSAGE(WARNING "No marisa.h in MARISA_INCLUDE_DIRS (${_marisa_include_dir}), marisa is not used")
    ENDIF()
    UNSET(_marisa_include_dir)
  ENDIF()

  FIND_PACKAGE_HANDLE_STANDARD_ARGS(Marisa DEFAULT_MSG MARISA_INCLUDE_DIRS MARISA_HEADER_FOUND)
  RETURN()
ENDIF()

FIND_PACKAGE(PkgConfig)
PKG_CHECK_MODULES(PC_MARISA QUIET marisa)

FIND_PATH(MARISA_INCLUDE_DIRS
    NAMES marisa.h
    HINTS ${PC_MARISA_INCLUDEDIR}
          ${PC_MARISA_INCLUDE_DIRS}
		  $ENV{MARISA_HOME}/include
		  $ENV{MARISA_ROOT}/include
		  ${MARISA_HOME}/include
		  ${MARISA_ROOT}/include
		  /usr/local/include
		  /usr/include
		  /marisa/include
    PATH_SUFFIXES marisa
)

FIND_LIBRARY(MARISA_LIBRARIES
    NAMES marisa libmarisa
    HINTS ${PC_MARISA_LIBDIR}
          ${PC_MARISA_LIBRARY_DIRS}
		  $ENV{MARISA_HOME}/lib
		  $ENV{MARISA_ROOT}/lib
		  ${MARISA_HOME}/lib
		  ${MARISA_ROOT}/lib
		  /usr/local/lib
		  /usr/lib
		  /lib
		  /marisa/lib
)

FIND_PACKAGE_HANDLE_STANDARD_ARGS(Marisa DEFAULT_MSG MARISA_INCLUDE_DIRS MARISA_LIBRARIES)
