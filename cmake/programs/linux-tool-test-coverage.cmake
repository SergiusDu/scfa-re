include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Adds tools outside the default build to the Linux test build of each pull request.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
function(_scfa_add_linux_tool_coverage directory)
  if(NOT SCFA_PLATFORM_LINUX OR SCFA_PLATFORM_ANDROID)
    return()
  endif()
  _scfa_programs_below(programs "${directory}")
  list(REMOVE_ITEM programs ${ARGN} scfa_client)
  foreach(program IN LISTS programs)
    get_target_property(excluded ${program} EXCLUDE_FROM_ALL)
    if(NOT excluded)
      continue()
    endif()
    get_target_property(home ${program} SOURCE_DIR)
    get_target_property(sources ${program} SOURCES)
    foreach(source IN LISTS sources)
      cmake_path(ABSOLUTE_PATH source BASE_DIRECTORY "${home}" NORMALIZE)
      cmake_path(RELATIVE_PATH source BASE_DIRECTORY "${PROJECT_SOURCE_DIR}")
      if(source MATCHES "^(src|tools|tests)/")
        add_dependencies(scfa_tests ${program})
        break()
      endif()
    endforeach()
  endforeach()
endfunction()

