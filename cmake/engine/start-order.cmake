# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/610
#
# The order in which a program runs its static initializers. The engine registers its types, Lua functions and
# serializers in them, so it has to be the order of the link, the same on every system.
#
#   scfa_check_start_order(<program>)   each link of <program> that ThinLTO optimizes looks at its order, and fails
#   scfa_start_order(<out> <program> <map> [EARLY])   the files whose initializers <program> runs, in that order. With
#     EARLY those that run before all others (src/scfa/core/reflection/StaticInitPhase.h). A Mac program does not name
#     the files of these, so there <out> is empty.
#
# GUARDED(sim-parity): the look at each program.
#   Why: the linker puts the object of a file that ThinLTO does not optimize, or that it optimizes in one piece with
#     others, before all the rest. Nothing says so: the program links and starts.
#   Guard: https://github.com/Draiget/scfa-re/blob/master/tests/launch/EffectRules.cpp keeps it in place. At each run it
#     also compares with the link turned round, and fails when it finds no difference.
#   To change it: another linker needs its own way to be asked in scfa_start_order.
#
# GUARDED(sim-parity): static objects are made in the order of the link.
# - **Place:**
#   https://github.com/Draiget/scfa-re/blob/master/docs/platforms/order/containers-and-sorting.md#start-of-static-objects
# - **Differs:** each linker has its own when a file is optimized by itself.
# - **Right:** the order in which the files stand in the link.
# - **Use:** scfa_check_start_order for each program.
# - **Never:** a program with the simulation that nobody looks at.
# - **Test:** EffectRules.EachGameIsLookedAt

include("${CMAKE_CURRENT_LIST_DIR}/../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/tools/start-order.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/links/link-map.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/links/link-optimization-of.cmake")

function(scfa_check_start_order program)
  if(NOT "THINLTO" IN_LIST SCFA_SWITCHES_ON)
    return()
  endif()
  if(NOT CMAKE_GENERATOR STREQUAL "Ninja")
    string(CONCAT text "${program}: the order of its static initializers can be read only in a build with Ninja "
      "(cmake -G Ninja), and this one is for ${CMAKE_GENERATOR}.")
    if(SCFA_MODE_USED STREQUAL "RELEASE")
      message(FATAL_ERROR "${text} People would get this game unchecked.")
    else()
      message(NOTICE "NOTE: ${text}")
    endif()
    if(SCFA_PLATFORM_LINUX) # Android too
      scfa_check_link_optimization(${program})
    endif()
    return()
  endif()
  set(map "")
  if(NOT APPLE)
    scfa_link_map_of(map ${program})
  endif()
  set(optimization "")
  if(SCFA_PLATFORM_LINUX) # Android too
    scfa_link_optimization_arguments(optimization ${program})
  endif()
  add_custom_command(TARGET ${program} POST_BUILD
    BYPRODUCTS ${map} # so that Ninja, and `scfa benchmark` by its list, knows the map as something that the link makes
    COMMAND "${CMAKE_COMMAND}" "-DBUILD=${PROJECT_BINARY_DIR}" "-DTARGET=${program}" "-DPROGRAM=$<TARGET_FILE:${program}>"
            "-DMAP=${map}" ${optimization} -P "${PROJECT_SOURCE_DIR}/cmake/engine/start-order.cmake"
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}" VERBATIM)
  # After an edit here a program that is linked already is looked at again.
  set_property(TARGET ${program} APPEND PROPERTY LINK_DEPENDS "${PROJECT_SOURCE_DIR}/cmake/engine/start-order.cmake")
endfunction()

# Sets <out> to the first two neighbours of the list <started> that stand the other way round in <ARGN>, ""
# without any, and <count> to how many of <started> were compared.
function(_scfa_order_compare out count started)
  set(place 0)
  foreach(name IN LISTS ARGN)
    math(EXPR place "${place} + 1")
    if(DEFINED "at_${name}")
      set("at_${name}" 0) # two files of one name: nobody can say which one it is
    else()
      set("at_${name}" ${place})
    endif()
  endforeach()
  set(compared 0)
  set(before 0)
  set(last "")
  set(wrong "")
  foreach(name IN ITEMS ${started})
    if(NOT DEFINED "at_${name}")
      continue()
    endif()
    if("${at_${name}}" EQUAL 0)
      continue()
    endif()
    math(EXPR compared "${compared} + 1")
    if("${at_${name}}" LESS before AND wrong STREQUAL "")
      set(wrong "${last} before ${name}")
    endif()
    set(before "${at_${name}}")
    set(last "${name}")
  endforeach()
  set(${out} "${wrong}" PARENT_SCOPE)
  set(${count} ${compared} PARENT_SCOPE)
endfunction()

# Sets <out> to the names of the files that <line>, a link in a build.ninja, puts into its program, in their order.
function(scfa_files_of_link out line)
  # The outputs first: a map among them stands behind a " | " of its own, and a drive has a ":".
  string(REGEX REPLACE "^build .*: CXX_(EXECUTABLE|SHARED_LIBRARY)_LINKER__[^ ]+ " "" linked "${line}")
  string(REGEX REPLACE " [|] .*$" "" linked "${linked}")
  string(REPLACE " " ";" linked "${linked}")
  list(FILTER linked INCLUDE REGEX "[.]o(bj)?$")
  list(TRANSFORM linked REPLACE "^.*[/\\\\]" "")
  list(TRANSFORM linked REPLACE "[.]o(bj)?$" "")
  set(${out} "${linked}" PARENT_SCOPE)
endfunction()

# Fails when <program>, linked from the files <...> in that order, runs their static initializers in another one, or when
# the <map> of the linker does not show it.
function(scfa_look_at_order program map)
  set(linked "${ARGN}")
  set(turned_round "${linked}")
  list(REVERSE turned_round)
  cmake_path(GET program FILENAME own)
  set(counts "")
  foreach(phase IN ITEMS early ordinary)
    if(phase STREQUAL "early" AND CMAKE_HOST_APPLE AND NOT map)
      continue()
    endif()
    string(TOUPPER "${phase}" word)
    scfa_start_order(started "${program}" "${map}" ${word})
    _scfa_order_compare(wrong count "${started}" ${linked})
    _scfa_order_compare(turned count_turned "${started}" ${turned_round})
    list(LENGTH started all)
    math(EXPR half "${all} / 2")
    if("${own}.lto" IN_LIST started)
      message(FATAL_ERROR "${own}: the linker made one object of several files, and runs their static initializers before "
        "all others. Compare the row split-units of cmake/settings.")
    elseif(wrong)
      message(FATAL_ERROR "${own}: static initializers do not run in the order of the link: ${wrong}. Was the first of the "
        "two compiled with other options than the engine's (cmake/settings/fast.cmake, thinlto)?")
    elseif(count LESS_EQUAL half OR turned STREQUAL "")
      scfa_fault(engine-order FOUND "${own}: cmake/engine/start-order.cmake no longer sees the order of the ${phase} static initializers: it knows ${count} of ${all}, and with the link turned round it finds this difference: `${turned}`."
        NEEDED "the order of the ${phase} static initializers to be seen" NEXT "Correct scfa_start_order, in cmake/engine/start-order.cmake")
    endif()
    list(APPEND counts "${count} ${phase}")
  endforeach()
  list(JOIN counts " and " counts)
  message(STATUS "${own}: the static initializers of ${counts} files run in the order of the link")
endfunction()

if(NOT CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
  return()
endif()

# ---- The look at one program ----

if(LINK_FORMAT STREQUAL "ELF")
  include("${CMAKE_CURRENT_LIST_DIR}/links/native-link-coverage.cmake")
  scfa_elf_map_input_rows(elf_map_rows "${MAP}")
  set(PROGRAM "${TARGET}")
  scfa_verify_native_link_inputs()
  set(PROGRAM "${IMAGE}")
endif()

file(STRINGS "${BUILD}/build.ninja" linked ENCODING UTF-8 REGEX "^build .*: CXX_(EXECUTABLE|SHARED_LIBRARY)_LINKER__${TARGET}_")
scfa_files_of_link(files "${linked}")
scfa_look_at_order("${PROGRAM}" "${MAP}" ${files})
