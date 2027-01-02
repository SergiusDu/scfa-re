include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# A small project that the build benchmark takes for the engine, of today or of an older revision.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#states-and-events
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/parent-build-tools.cmake")

# Makes the texts <_project> and <_presets> those of the engine: with the switches of its caches, and in the case cache-log
# with those of the comparison. In older-revision it knows none of these, and its preset refuses an unknown switch.
function(_scfa_benchmark_engine_stand_in _project _presets case folder)
  scfa_require_compiler_of_the_build() # the text that is changed names it already
  set(text "${${_project}}")
  set(forms "${${_presets}}")
  string(REPLACE "project(fixture" "project(scfa_engine" text "${text}")
  if(case STREQUAL "older-revision")
    string(REPLACE "\"version\": 3" "\"version\": 13" forms "${forms}")
    string(REPLACE "\"generator\":\"Ninja\"" "\"generator\":\"Ninja\",\"errors\":{\"unusedCli\":true}" forms "${forms}")
  else()
    scfa_write("${folder}/cmake/options/option-override.cmake" CONTENT ""
      WHY "the stand-in configures with the project's option recipe")
    string(APPEND text "option(SCFA_COMMIT_LEFT_OUT \"Fixture recipe excludes the commit\")\n")
  endif()
  string(APPEND text [=[
option(SCFA_COMPILER_CACHE "Fixture recipe enables the compiler cache" ON)
option(SCFA_LINKER_CACHE "Fixture recipe enables the linker cache")
if(SCFA_COMPILER_CACHE)
  set(SCFA_CCACHE "${CCACHE}" CACHE FILEPATH "Fixture cache compiler")
  file(MAKE_DIRECTORY "${PROJECT_BINARY_DIR}/record")
  set_target_properties(fixture PROPERTIES CXX_COMPILER_LAUNCHER "${CCACHE};stats_log=${PROJECT_BINARY_DIR}/record/ccache.log")
else()
  set_target_properties(fixture PROPERTIES CXX_COMPILER_LAUNCHER "")
endif()
]=])
  set(${_project} "${text}" PARENT_SCOPE)
  set(${_presets} "${forms}" PARENT_SCOPE)
endfunction()
