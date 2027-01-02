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

# User has manually chosen to ignore the git-tests, so throw them a warning.
# This is done EACH compile so they can be alerted about the consequences.

if(NOT BUILDDIR)
  # Workaround for funny MSVC behaviour - this segment is only used when using cmake gui
  set(BUILDDIR ${CMAKE_BINARY_DIR})
endif()

if(WITHOUT_GIT)
  set(rev_date "1970-01-01 00:00:00 +0000")
  set(rev_hash "unknown")
  set(rev_branch "Archived")
  # No valid git commit date, use today
  string(TIMESTAMP rev_date_fallback "%Y-%m-%d %H:%M:%S" UTC)
else()
  # Workaround for not correctly detecting git
  if (NOT GIT_EXECUTABLE)
    set(GIT_EXECUTABLE "git")
  endif()

  if(GIT_EXECUTABLE)
    # Create a revision-string that we can use
    execute_process(
      COMMAND "${GIT_EXECUTABLE}" describe --long --match 0.1 --dirty=+ --abbrev=12 --always
      WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
      OUTPUT_VARIABLE rev_info
      OUTPUT_STRIP_TRAILING_WHITESPACE

    )

    # And grab the commits timestamp
    execute_process(
      COMMAND "${GIT_EXECUTABLE}" show -s --format=%ci
      WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
      OUTPUT_VARIABLE rev_date
      OUTPUT_STRIP_TRAILING_WHITESPACE
      ERROR_QUIET
    )

    # Also retrieve branch name
    execute_process(
      COMMAND "${GIT_EXECUTABLE}" rev-parse --abbrev-ref HEAD
      WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
      OUTPUT_VARIABLE rev_branch
      OUTPUT_STRIP_TRAILING_WHITESPACE
      ERROR_QUIET
    )
  endif()

  # Last minute check - ensure that we have a proper revision
  # If everything above fails (means the user has erased the git revision control directory or removed the origin/HEAD tag)
  if(NOT rev_info)
    # No valid ways available to find/set the revision/hash, so let's force some defaults
    message(STATUS "
    Could not find a proper repository signature (hash) - you may need to pull tags with git fetch -t
    Continuing anyway - note that the versionstring will be set to \"unknown 1970-01-01 00:00:00 (Archived)\"")
    set(rev_date "1970-01-01 00:00:00 +0000")
    set(rev_hash "unknown")
    set(rev_branch "Archived")
    # No valid git commit date, use today
    string(TIMESTAMP rev_date_fallback "%Y-%m-%d %H:%M:%S" UTC)
  else()
    # We have valid date from git commit, use that
    set(rev_date_fallback ${rev_date})
    # Extract information required to build a proper versionstring
    string(REGEX REPLACE 0.1-|[0-9]+-g "" rev_hash ${rev_info})
  endif()
endif()

# For package/copyright information we always need a proper date - keep "Archived/1970" for displaying git info but a valid year elsewhere
string(REGEX MATCH "([0-9]+)-([0-9]+)-([0-9]+)" rev_date_fallback_match ${rev_date_fallback})
set(rev_year ${CMAKE_MATCH_1})
set(rev_month ${CMAKE_MATCH_2})
set(rev_day ${CMAKE_MATCH_3})

# Readable name of the OS the core is compiled on, e.g. "Windows 11 Home (10.0.26200)"
set(rev_host_os "${CMAKE_HOST_SYSTEM_NAME} ${CMAKE_HOST_SYSTEM_VERSION}")
if(CMAKE_HOST_WIN32 AND CMAKE_VERSION VERSION_GREATER_EQUAL 3.24)
  set(win_key "HKLM/SOFTWARE/Microsoft/Windows NT/CurrentVersion")
  cmake_host_system_information(RESULT win_product_name QUERY WINDOWS_REGISTRY "${win_key}" VALUE ProductName)
  cmake_host_system_information(RESULT win_major QUERY WINDOWS_REGISTRY "${win_key}" VALUE CurrentMajorVersionNumber)
  cmake_host_system_information(RESULT win_minor QUERY WINDOWS_REGISTRY "${win_key}" VALUE CurrentMinorVersionNumber)
  cmake_host_system_information(RESULT win_build QUERY WINDOWS_REGISTRY "${win_key}" VALUE CurrentBuild)
  # Build the version from the registry: CMAKE_HOST_SYSTEM_VERSION is empty in script mode (revision.h target)
  # and QUERY OS_RELEASE returns the edition instead of the version on CMake 3.x
  if(NOT "${win_major}" STREQUAL "" AND NOT "${win_minor}" STREQUAL "" AND win_build)
    set(win_version "${win_major}.${win_minor}.${win_build}")
  else()
    set(win_version "${CMAKE_HOST_SYSTEM_VERSION}")
  endif()
  if(win_product_name AND win_version)
    # Windows 11 still reports "Windows 10" in ProductName, it starts at build 22000
    if(win_build GREATER_EQUAL 22000)
      string(REPLACE "Windows 10" "Windows 11" win_product_name "${win_product_name}")
    endif()
    set(rev_host_os "${win_product_name} (${win_version})")
  endif()
elseif(CMAKE_HOST_UNIX AND NOT CMAKE_HOST_APPLE AND CMAKE_VERSION VERSION_GREATER_EQUAL 3.22)
  cmake_host_system_information(RESULT distro_name QUERY DISTRIB_PRETTY_NAME)
  cmake_host_system_information(RESULT kernel_release QUERY OS_RELEASE)
  if(distro_name)
    set(rev_host_os "${distro_name} (Linux ${kernel_release})")
  endif()
endif()
string(STRIP "${rev_host_os}" rev_host_os)

# Create the actual revision.h file from the above params
if(NOT "${rev_hash_cached}" STREQUAL "${rev_hash}" OR NOT "${rev_branch_cached}" STREQUAL "${rev_branch}" OR NOT EXISTS "${BUILDDIR}/revision.h")
  configure_file(
    "${CMAKE_SOURCE_DIR}/src/cmake/revision.h.in.cmake"
    "${BUILDDIR}/revision.h"
    @ONLY
  )
  set(rev_hash_cached "${rev_hash}" CACHE INTERNAL "Cached commit-hash")
  set(rev_branch_cached "${rev_branch}" CACHE INTERNAL "Cached branch name")
endif()
