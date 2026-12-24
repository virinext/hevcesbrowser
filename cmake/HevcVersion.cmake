# Generate a version_info.h header without relying on external shell scripts
# (previously produced by verinfo/verinfo.sh). Replaces the bash+sed+git+date
# pipeline with pure CMake.
#
# The header is written to the same location the qmake build uses so that both
# build systems can coexist in one working tree without the quoted include
# (`#include "version_info.h"` in MainWindow.cpp) resolving to a stale file.
#
# hevc_generate_version_header(
#   VERSION_FILE <path to the "version" file with major/minor on the first lines>
#   OUTPUT       <path to version_info.h to write>
# )
function(hevc_generate_version_header)
  cmake_parse_arguments(ARG "" "VERSION_FILE;OUTPUT" "" ${ARGN})

  if(NOT ARG_VERSION_FILE OR NOT ARG_OUTPUT)
    message(FATAL_ERROR "hevc_generate_version_header: VERSION_FILE and OUTPUT are required")
  endif()

  # major / minor come from the "version" file (one per line).
  file(STRINGS ${ARG_VERSION_FILE} _version_lines)
  list(GET _version_lines 0 major)
  list(GET _version_lines 1 minor)
  string(STRIP "${major}" major)
  string(STRIP "${minor}" minor)

  # commit count - best effort; falls back to 0 outside a git checkout.
  set(commit "0")
  find_package(Git QUIET)
  if(GIT_FOUND)
    execute_process(
      COMMAND ${GIT_EXECUTABLE} rev-list --count HEAD
      WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
      OUTPUT_VARIABLE commit
      OUTPUT_STRIP_TRAILING_WHITESPACE
      ERROR_QUIET
    )
    if(NOT commit MATCHES "^[0-9]+$")
      set(commit "0")
    endif()
  endif()

  # date as %d%m%y, matching the old verinfo.sh output.
  string(TIMESTAMP date "%d%m%y")

  set(VERSION_STR "${major}.${minor}.${commit}.${date}")

  set(_content
"#ifndef VERSION_INFO_H_
#define VERSION_INFO_H_

#define VERSION_STR \"${VERSION_STR}\"

#endif
")

  # Only rewrite when the content changed to avoid needless rebuilds.
  set(_old_content "")
  if(EXISTS ${ARG_OUTPUT})
    file(READ ${ARG_OUTPUT} _old_content)
  endif()

  if(NOT _old_content STREQUAL _content)
    file(WRITE ${ARG_OUTPUT} "${_content}")
  endif()

  # Expose the parsed components to the caller's scope.
  set(HEVC_VERSION_STR "${VERSION_STR}" PARENT_SCOPE)
  set(HEVC_VERSION_MAJOR "${major}" PARENT_SCOPE)
  set(HEVC_VERSION_MINOR "${minor}" PARENT_SCOPE)
  set(HEVC_VERSION_COMMIT "${commit}" PARENT_SCOPE)
endfunction()
