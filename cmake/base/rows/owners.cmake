include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Reads the rows of cmake/settings/owners.cmake and exceptions.cmake: which layer answers for a file.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

include("${CMAKE_CURRENT_LIST_DIR}/../marks/fault.cmake")

function(scfa_layer name)
  set_property(GLOBAL APPEND PROPERTY SCFA_LAYERS "${name}")
endfunction()

function(scfa_entry path)
  cmake_parse_arguments(PARSE_ARGV 1 row "" "LAYER;KIND;FOR" "")
  set_property(GLOBAL APPEND PROPERTY SCFA_LAYER_PLACES "${path}")
  if(DEFINED row_LAYER)
    set_property(GLOBAL PROPERTY "SCFA_LAYER_OF_${path}" "${row_LAYER}")
  elseif(row_KIND STREQUAL "orchestrator")
    set_property(GLOBAL PROPERTY "SCFA_LAYER_OF_${path}" orchestrator)
  endif()
endfunction()

# For tools/architecture-guard alone, which looks for each source of the project in these folders.
function(scfa_sources)
endfunction()

# The people are for .github/CODEOWNERS, which tools/architecture-guard compares with their rows.
function(scfa_owner)
endfunction()

function(scfa_answer_for_build)
  set_property(GLOBAL PROPERTY SCFA_BUILD_ANSWERERS "${ARGN}")
endfunction()

# Sets <out> to the logins of those who answer for the build. An issue that the build makes is assigned to them alone.
function(scfa_who_answers_for_build out)
  include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../settings/owners.cmake")
  get_property(logins GLOBAL PROPERTY SCFA_BUILD_ANSWERERS)
  set(${out} "${logins}" PARENT_SCOPE)
endfunction()

# Of the exceptions only the files that lie in no layer yet: their rows say which one answers for them.
function(scfa_exception rule)
  cmake_parse_arguments(PARSE_ARGV 1 row "" "LAYER;BECAUSE;ENDS;UNTIL;COUNT" "FILE;USES")
  if(rule STREQUAL "file-owner")
    foreach(path IN LISTS row_FILE)
      set_property(GLOBAL APPEND PROPERTY SCFA_LAYER_PLACES "${path}")
      set_property(GLOBAL PROPERTY "SCFA_LAYER_OF_${path}" "${row_LAYER}")
    endforeach()
  endif()
endfunction()

function(scfa_load_owners)
  get_property(read GLOBAL PROPERTY SCFA_LAYERS SET)
  if(NOT read)
    include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../settings/owners.cmake")
    include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../settings/exceptions.cmake")
  endif()
endfunction()

# Sets <out> to the layer of <file>, a path from the root of the checkout; "" for one that has none.
function(scfa_layer_of out file)
  scfa_load_owners()
  get_property(layers GLOBAL PROPERTY SCFA_LAYERS)
  if(file MATCHES "^cmake/([^/]+)/" AND CMAKE_MATCH_1 IN_LIST layers)
    set(${out} "${CMAKE_MATCH_1}" PARENT_SCOPE)
    return()
  endif()
  get_property(places GLOBAL PROPERTY SCFA_LAYER_PLACES)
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

function(scfa_dispatch file)
  cmake_parse_arguments(PARSE_ARGV 1 row "" "BECAUSE" "CALLS;EVAL")
  set_property(GLOBAL PROPERTY "SCFA_DISPATCH_${file}" "${row_CALLS}")
endfunction()

# Checks the selected command immediately before a computed CALL in the named file.
function(scfa_allow_dispatch file command)
  scfa_load_owners()
  cmake_path(SET root NORMALIZE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../..")
  cmake_path(RELATIVE_PATH file BASE_DIRECTORY "${root}")
  get_property(allowed GLOBAL PROPERTY "SCFA_DISPATCH_${file}")
  string(TOLOWER "${command}" command)
  if(NOT command IN_LIST allowed)
    scfa_fault(dispatch-computed FOUND "${file} selected ${command}"
      NEEDED "one of the declared commands: ${allowed}" NEXT "Correct the call or its scfa_dispatch row")
  endif()
endfunction()
