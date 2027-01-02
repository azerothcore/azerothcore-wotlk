#
# This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
#
# This file is free software; as a special exception the author gives
# unlimited permission to copy and/or distribute it, with or without
# modifications, as long as this notice is preserved.
#
# This program is distributed in the hope that it will be useful, but
# WITHOUT ANY WARRANTY, to the extent permitted by law; without even the
# implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
#

# Require version Cmake
cmake_minimum_required(VERSION 3.16...3.22)

message(STATUS "CMake version: ${CMAKE_VERSION}")

# CMake policies (can not be handled elsewhere)
cmake_policy(SET CMP0005 NEW)

if (POLICY CMP0153)
  cmake_policy(SET CMP0153 OLD)
endif()

# Set projectname (must be done AFTER setting configurationtypes)
project(AzerothCore VERSION 3.0.0 LANGUAGES CXX C)

# add this options before PROJECT keyword
set(CMAKE_DISABLE_SOURCE_CHANGES ON)
set(CMAKE_DISABLE_IN_SOURCE_BUILD ON)

# Set RPATH-handing (CMake parameters)
set(CMAKE_SKIP_BUILD_RPATH 0)
set(CMAKE_BUILD_WITH_INSTALL_RPATH 0)
set(CMAKE_INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/lib")
set(CMAKE_INSTALL_RPATH_USE_LINK_PATH 1)

# Export compile commands for IDE support
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(AC_PATH_ROOT "${CMAKE_SOURCE_DIR}")

# set macro-directory
list(APPEND CMAKE_MODULE_PATH
        "${CMAKE_SOURCE_DIR}/src/cmake/macros")

include(CheckCXXSourceRuns)
include(CheckIncludeFiles)
include(ConfigureScripts)
include(ConfigureModules)
include(ConfigureApplications)
include(ConfigureTools)

# some utils for cmake
include(deps/acore/cmake-utils/utils.cmake)

include(src/cmake/ac_macros.cmake)

# set default buildoptions and print them
include(conf/dist/config.cmake)

# load custom configurations for cmake if exists
if(EXISTS "${CMAKE_SOURCE_DIR}/conf/config.cmake")
    include(conf/config.cmake)
endif()

#
# Loading dyn modules
#

# add modules and dependencies
CU_SUBDIRLIST(sub_DIRS  "${CMAKE_SOURCE_DIR}/modules" FALSE FALSE)
FOREACH(subdir ${sub_DIRS})

    get_filename_component(MODULENAME ${subdir} NAME)

    if (";${DISABLED_AC_MODULES};" MATCHES ";${MODULENAME};")
        continue()
    endif()

    STRING(REPLACE "${CMAKE_SOURCE_DIR}/" "" subdir_rel ${subdir})
    if(EXISTS "${subdir}/CMakeLists.txt")
        add_subdirectory("${subdir_rel}")
    endif()
ENDFOREACH()

CU_RUN_HOOK("AFTER_LOAD_CONF")

# build in Release-mode by default if not explicitly set
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "RelWithDebInfo")
endif()

# turn off PCH totally if enabled (hidden setting, mainly for devs)
if( NOPCH )
    set(USE_COREPCH 0)
    set(USE_SCRIPTPCH 0)
endif()

include(ConfigureBaseTargets)
include(CheckPlatform)
include(GroupSources)
include(AutoCollect)
include(ConfigInstall)

if(WITH_LTO)
  if(WITH_COVERAGE)
    message(FATAL_ERROR "WITH_LTO and WITH_COVERAGE cannot be enabled at the same time.")
  endif()

  if(NOT CMAKE_C_COMPILER_ID STREQUAL CMAKE_CXX_COMPILER_ID)
    message(FATAL_ERROR "WITH_LTO requires matching C and C++ compilers (got C='${CMAKE_C_COMPILER_ID}', CXX='${CMAKE_CXX_COMPILER_ID}').")
  endif()

  set(_ac_lto_probe_ld_flag "")
  if(UNIX AND NOT APPLE AND CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND NOT CMAKE_LINKER_TYPE)
    set(_ac_has_custom_linker FALSE)
    foreach(_linker_flags_var
        CMAKE_EXE_LINKER_FLAGS
        CMAKE_EXE_LINKER_FLAGS_RELEASE
        CMAKE_EXE_LINKER_FLAGS_RELWITHDEBINFO
        CMAKE_EXE_LINKER_FLAGS_MINSIZEREL
        CMAKE_SHARED_LINKER_FLAGS
        CMAKE_SHARED_LINKER_FLAGS_RELEASE
        CMAKE_SHARED_LINKER_FLAGS_RELWITHDEBINFO
        CMAKE_SHARED_LINKER_FLAGS_MINSIZEREL
        CMAKE_MODULE_LINKER_FLAGS
        CMAKE_MODULE_LINKER_FLAGS_RELEASE
        CMAKE_MODULE_LINKER_FLAGS_RELWITHDEBINFO
        CMAKE_MODULE_LINKER_FLAGS_MINSIZEREL)
      if("${${_linker_flags_var}}" MATCHES "-fuse-ld=|--ld-path=")
        set(_ac_has_custom_linker TRUE)
      endif()
    endforeach()
    if(DEFINED ENV{LDFLAGS} AND "$ENV{LDFLAGS}" MATCHES "-fuse-ld=|--ld-path=")
      set(_ac_has_custom_linker TRUE)
    endif()
    unset(_linker_flags_var)

    if(NOT _ac_has_custom_linker)
      string(REGEX MATCH "^[0-9]+" _ac_clang_major "${CMAKE_CXX_COMPILER_VERSION}")
      find_program(AC_LLD_EXECUTABLE NAMES "ld.lld-${_ac_clang_major}" ld.lld)
      unset(_ac_clang_major)
      if(AC_LLD_EXECUTABLE)
        if(CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 12.0)
          set(_ac_lto_probe_ld_flag "--ld-path=${AC_LLD_EXECUTABLE}")
        else()
          set(_ac_lto_probe_ld_flag "-fuse-ld=${AC_LLD_EXECUTABLE}")
        endif()
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} ${_ac_lto_probe_ld_flag}")
        set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} ${_ac_lto_probe_ld_flag}")
        set(CMAKE_MODULE_LINKER_FLAGS "${CMAKE_MODULE_LINKER_FLAGS} ${_ac_lto_probe_ld_flag}")
        message(STATUS "Clang: Using ${AC_LLD_EXECUTABLE} linker for ThinLTO")
      endif()
    endif()
    unset(_ac_has_custom_linker)
  endif()

  # Derive the effective linker selection from executable linker flags (and
  # active config overrides) so check_ipo_supported() tests the same linker.
  if(UNIX AND NOT APPLE AND NOT _ac_lto_probe_ld_flag)
    set(_ac_exe_ld_sources "${CMAKE_EXE_LINKER_FLAGS}")
    if(CMAKE_BUILD_TYPE)
      string(TOUPPER "${CMAKE_BUILD_TYPE}" _ac_bt_upper)
      set(_ac_exe_ld_sources "${_ac_exe_ld_sources} ${CMAKE_EXE_LINKER_FLAGS_${_ac_bt_upper}}")
      unset(_ac_bt_upper)
    endif()
    string(REGEX MATCHALL "(-fuse-ld=[^ \t;]+|--ld-path=[^ \t;]+)" _ac_ld_matches "${_ac_exe_ld_sources}")
    set(_ac_last_fuse_ld "")
    set(_ac_last_ld_path "")
    foreach(_ac_ld_tok IN LISTS _ac_ld_matches)
      if(_ac_ld_tok MATCHES "^--ld-path=")
        set(_ac_last_ld_path "${_ac_ld_tok}")
      else()
        set(_ac_last_fuse_ld "${_ac_ld_tok}")
      endif()
    endforeach()
    if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND _ac_last_ld_path)
      set(_ac_lto_probe_ld_flag "${_ac_last_ld_path}")
    elseif(_ac_last_fuse_ld)
      set(_ac_lto_probe_ld_flag "${_ac_last_fuse_ld}")
    endif()
    unset(_ac_ld_tok)
    unset(_ac_last_ld_path)
    unset(_ac_last_fuse_ld)
    unset(_ac_ld_matches)
    unset(_ac_exe_ld_sources)
  endif()

  # Forward linker-selection flag into check_ipo_supported()'s sub-project via LDFLAGS
  set(_ac_saved_ldflags_set FALSE)
  if(_ac_lto_probe_ld_flag)
    if(DEFINED ENV{LDFLAGS})
      set(_ac_saved_ldflags_set TRUE)
      set(_ac_saved_ldflags "$ENV{LDFLAGS}")
      string(REGEX REPLACE "(^|[ \t])(-fuse-ld=[^ \t;]+|--ld-path=[^ \t;]+)" "\\1" _ac_clean_ldflags "$ENV{LDFLAGS}")
      string(STRIP "${_ac_clean_ldflags}" _ac_clean_ldflags)
      if(_ac_clean_ldflags)
        set(ENV{LDFLAGS} "${_ac_clean_ldflags} ${_ac_lto_probe_ld_flag}")
      else()
        set(ENV{LDFLAGS} "${_ac_lto_probe_ld_flag}")
      endif()
      unset(_ac_clean_ldflags)
    else()
      set(ENV{LDFLAGS} "${_ac_lto_probe_ld_flag}")
    endif()
  endif()

  include(CheckIPOSupported)
  check_ipo_supported(RESULT AC_IPO_SUPPORTED OUTPUT AC_IPO_ERROR LANGUAGES CXX C)

  if(_ac_lto_probe_ld_flag)
    if(_ac_saved_ldflags_set)
      set(ENV{LDFLAGS} "${_ac_saved_ldflags}")
      unset(_ac_saved_ldflags)
    else()
      unset(ENV{LDFLAGS})
    endif()
  endif()
  unset(_ac_saved_ldflags_set)
  unset(_ac_lto_probe_ld_flag)

  if(NOT AC_IPO_SUPPORTED)
    message(FATAL_ERROR "WITH_LTO was requested, but Link-Time Optimization is not supported by the current toolchain:\n${AC_IPO_ERROR}")
  endif()

  set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
  set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELWITHDEBINFO ON)
  set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_MINSIZEREL ON)

  if(NOT CMAKE_CONFIGURATION_TYPES)
    string(TOUPPER "${CMAKE_BUILD_TYPE}" _ac_build_type_upper)
    if(NOT _ac_build_type_upper MATCHES "^(RELEASE|RELWITHDEBINFO|MINSIZEREL)$")
      message(WARNING "WITH_LTO is enabled with CMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}; LTO is only applied to Release, RelWithDebInfo, and MinSizeRel builds.")
    endif()
    unset(_ac_build_type_upper)
  endif()
endif()

CU_RUN_HOOK("AFTER_LOAD_CMAKE_MODULES")

find_package(PCHSupport)
find_package(MySQL REQUIRED)

if(UNIX AND WITH_PERFTOOLS)
    find_package(Gperftools)
endif()

if(NOT WITHOUT_GIT)
    find_package(Git)
endif()

# Find revision ID and hash of the sourcetree
include(src/cmake/genrev.cmake)

# print out the results before continuing
include(src/cmake/showoptions.cmake)

#
# Loading framework
#

add_subdirectory(deps)
add_subdirectory(src/common)

#
# Loading application sources
#

CU_RUN_HOOK("BEFORE_SRC_LOAD")

# add core sources
add_subdirectory(src)

if (BUILD_APPLICATION_WORLDSERVER OR BUILD_APPLICATION_VOICESERVER)
  # add modules sources
  add_subdirectory(modules)
endif()

CU_RUN_HOOK("AFTER_SRC_LOAD")

if (BUILD_TESTING AND BUILD_APPLICATION_WORLDSERVER)
    include(src/cmake/googletest.cmake)
    fetch_googletest(
            ${PROJECT_SOURCE_DIR}/src/cmake
            ${PROJECT_BINARY_DIR}/googletest
    )

    enable_testing()
    add_subdirectory(src/test)

    if (WITH_COVERAGE)
        add_custom_target(coverage DEPENDS coverage_command)

        add_custom_command(OUTPUT coverage_command
            # Run unit tests.
            COMMAND ctest
            # Run the graphical front-end for code coverage.
            COMMAND lcov    --directory src --capture --output-file coverage.info
            COMMAND lcov    --remove coverage.info '/usr/*' '${CMAKE_BINARY_DIR}/googletest/*' '${CMAKE_CURRENT_SOURCE_DIR}/src/test/*' --output-file coverage.info
            COMMAND genhtml -o ${CMAKE_CURRENT_SOURCE_DIR}/coverage-report coverage.info
            DEPENDS unit_tests
            WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
            )
    endif()
endif()
