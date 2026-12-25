include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Reads the rows of cmake/settings/owners.cmake and exceptions.cmake: which layer answers for a file.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

function(scfa_layer name)
  set_property(GLOBAL APPEND PROPERTY SCFA_LAYERS "${name}")
endfunction()

function(scfa_entry path)
  cmake_parse_arguments(PARSE_ARGV 1 row "" "LAYER;KIND;FOR" "")
  set_property(GLOBAL APPEND PROPERTY SCFA_PLACES "${path}")
  set_property(GLOBAL PROPERTY "SCFA_LAYER_OF_${path}" "${row_LAYER}")
endfunction()

# For cmake/base/tools/rules alone, which looks for each source of the project in these folders.
function(scfa_sources)
endfunction()

# The people are for .github/CODEOWNERS, which cmake/base/tools/rules compares with their rows.
function(scfa_owner)
endfunction()

function(scfa_answer_for_build)
  set_property(GLOBAL PROPERTY SCFA_ANSWER_FOR_BUILD "${ARGN}")
endfunction()

# Sets <out> to the logins of those who answer for the build. An issue that the build makes is assigned to them alone.
function(scfa_who_answers_for_build out)
  include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../settings/owners.cmake")
  get_property(logins GLOBAL PROPERTY SCFA_ANSWER_FOR_BUILD)
  set(${out} "${logins}" PARENT_SCOPE)
endfunction()

# Of the exceptions only the files that lie in no layer yet: their rows say which one answers for them.
function(scfa_exception rule)
  cmake_parse_arguments(PARSE_ARGV 1 row "" "LAYER;BECAUSE;ENDS;UNTIL" "FILE;USES")
  if(rule STREQUAL "file-owner")
    foreach(path IN LISTS row_FILE)
      set_property(GLOBAL APPEND PROPERTY SCFA_PLACES "${path}")
      set_property(GLOBAL PROPERTY "SCFA_LAYER_OF_${path}" "${row_LAYER}")
    endforeach()
  endif()
endfunction()

# Sets <out> to the layer of <file>, a path from the root of the checkout; "" for one that has none.
function(scfa_layer_of out file)
  get_property(read GLOBAL PROPERTY SCFA_LAYERS SET)
  if(NOT read)
    include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../settings/owners.cmake")
    include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../settings/exceptions.cmake")
  endif()
  get_property(layers GLOBAL PROPERTY SCFA_LAYERS)
  if(file MATCHES "^cmake/([^/]+)/" AND CMAKE_MATCH_1 IN_LIST layers)
    set(${out} "${CMAKE_MATCH_1}" PARENT_SCOPE)
    return()
  endif()
  get_property(places GLOBAL PROPERTY SCFA_PLACES)
  set(best "")
  foreach(place IN LISTS places)
    string(LENGTH "${place}" length)
    string(LENGTH "${best}" most)
    string(FIND "${file}" "${place}" at)
    if(length GREATER most AND (file STREQUAL place OR (at EQUAL 0 AND place MATCHES "/$")))
      set(best "${place}")
    endif()
  endforeach()
  get_property(layer GLOBAL PROPERTY "SCFA_LAYER_OF_${best}")
  set(${out} "${layer}" PARENT_SCOPE)
endfunction()
