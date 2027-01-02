include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# A plan (the files that Ninja builds by) counts only when the last configure of its folder came to its end. One that failed
# leaves the plan of the configure before it, and Ninja would build by that without a word.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#phases
#
#   scfa_open_plan()     before project(): one configure of a folder at a time; the number of this one goes into plan-wanted
#   scfa_close_plan()    the last line: the plan carries the same number, and each step of it waits until both were compared
#
# The steps wait by order alone, so a new number compiles nothing again.
include("${CMAKE_CURRENT_LIST_DIR}/../marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../marks/test.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../files/lock.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../files/glob.cmake")

# A build folder keeps the path of its toolchain file. When that file has another place now, CMake would stop in project()
# before any line of ours; so what it knows of the system goes, and it looks again.
function(_scfa_forget_moved_toolchain)
  # Ninja configures again by the cache alone, without a preset that would name the new place.
  if(DEFINED CACHE{CMAKE_TOOLCHAIN_FILE} AND NOT EXISTS "$CACHE{CMAKE_TOOLCHAIN_FILE}")
    cmake_path(GET CMAKE_TOOLCHAIN_FILE FILENAME moved)
    set(place "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../toolchains/${moved}")
    cmake_path(NORMAL_PATH place)
    if(EXISTS "${place}")
      set(CMAKE_TOOLCHAIN_FILE "${place}" CACHE FILEPATH "The toolchain file of this build folder" FORCE)
    endif()
  endif()
  scfa_glob_pattern(pattern "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles")
  file(GLOB systems "${pattern}/*/CMakeSystem.cmake")
  foreach(system IN LISTS systems)
    file(STRINGS "${system}" lines REGEX "^set\\(_CMAKE_SYSTEM_TOOLCHAIN_FILE \"[^\"]+\"\\)")
    foreach(line IN LISTS lines)
      string(REGEX REPLACE "^[^\"]*\"([^\"]+)\".*" "\\1" toolchain "${line}")
      if(NOT EXISTS "${toolchain}")
        cmake_path(GET system PARENT_PATH folder)
        cmake_path(GET toolchain FILENAME name)
        message(STATUS "The toolchain file ${name} has another place now: CMake looks at the compiler again")
        scfa_made("${folder}") # by CMake for this very build folder, as the file in it says
        scfa_delete("${folder}" IN "${CMAKE_CURRENT_BINARY_DIR}" WHY "it names a toolchain file that is no longer there")
        break()
      endif()
    endforeach()
  endforeach()
endfunction()

function(scfa_open_plan)
  set_property(GLOBAL PROPERTY GLOBAL_DEPENDS_NO_CYCLES ON) # row no-circles in cmake/settings/build-and-test.cmake
  scfa_wait_for_lock("${CMAKE_CURRENT_BINARY_DIR}/cmake.lock" "a configure of ${CMAKE_CURRENT_BINARY_DIR}")
  _scfa_forget_moved_toolchain()
  string(RANDOM LENGTH 16 ALPHABET "0123456789abcdef" number)
  scfa_write("${CMAKE_CURRENT_BINARY_DIR}/plan-wanted" CONTENT "${number}\n" WHY "a plan with another number is of another configure")
  set_property(GLOBAL PROPERTY SCFA_PLAN_NUMBER "${number}")
  # CMake writes down each warning, whoever started it: judge-plan.cmake reads that. One of the configure before must not stand
  # for this one, as CMake writes the file last. In the cache, since CMake looks for the variable there alone.
  scfa_made("${CMAKE_CURRENT_BINARY_DIR}/.cmake/sarif") # by CMake for this very build folder
  scfa_delete("${CMAKE_CURRENT_BINARY_DIR}/.cmake/sarif" IN "${CMAKE_CURRENT_BINARY_DIR}" WHY "it is what the configure before said")
  set(CMAKE_EXPORT_SARIF ON CACHE BOOL "CMake writes down what it warns of, and the build stops at that" FORCE)
endfunction()

# Sets <out> to all targets of <folder> and below it that Ninja has a step for, and <tests> to the folders with tests.
function(_scfa_all_targets out tests folder)
  get_property(targets DIRECTORY "${folder}" PROPERTY BUILDSYSTEM_TARGETS)
  set(found "")
  foreach(target IN LISTS targets)
    get_target_property(type ${target} TYPE)
    if(NOT type STREQUAL "INTERFACE_LIBRARY")
      list(APPEND found ${target})
    endif()
  endforeach()
  set(tested "")
  get_property(names DIRECTORY "${folder}" PROPERTY TESTS)
  if(names)
    set(tested "${folder}")
  endif()
  get_property(below DIRECTORY "${folder}" PROPERTY SUBDIRECTORIES)
  foreach(each IN LISTS below)
    _scfa_all_targets(more more_tested "${each}")
    list(APPEND found ${more})
    list(APPEND tested ${more_tested})
  endforeach()
  set(${out} "${found}" PARENT_SCOPE)
  set(${tests} "${tested}" PARENT_SCOPE)
endfunction()

function(scfa_close_plan rules_program)
  get_property(number GLOBAL PROPERTY SCFA_PLAN_NUMBER)
  if("${number}" STREQUAL "")
    scfa_fault(plan-old FOUND "scfa_close_plan() without scfa_open_plan()" NEEDED "a plan that is opened before project()"
      NEXT "Call scfa_open_plan() before project()")
  endif()
  _scfa_all_targets(targets tested "${CMAKE_CURRENT_SOURCE_DIR}")
  set(command "${CMAKE_COMMAND}" "-DNUMBER=${number}" "-DBUILD=${CMAKE_CURRENT_BINARY_DIR}"
    "-DTARGET_LAYERS=${SCFA_TARGET_LAYER_REPLY}" "-DRULES_PROGRAM=${rules_program}"
    -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/judge-plan.cmake")
  scfa_step(plan_gate DOES "Looking whether the last configure came to its end"
    BECAUSE "a failed configure leaves an old plan that looks good"
    IN "${CMAKE_CURRENT_BINARY_DIR}/plan-wanted" "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/judge-plan.cmake"
    OUT "${CMAKE_CURRENT_BINARY_DIR}/plan-good" COMMAND ${command})
  foreach(target IN LISTS targets)
    add_dependencies(${target} plan_gate)
  endforeach()
  if(tested)
    scfa_first_test(plan_is_good BREAKS "a test tries programs of an old plan" BEFORE ${tested} COMMAND ${command})
  endif()
endfunction()

# A validation of the generated plan is infrastructure. Its caller supplies the check and its inputs.
function(scfa_plan_validation name)
  cmake_parse_arguments(PARSE_ARGV 1 plan "" "DOES;BECAUSE;OUT" "IN;COMMAND")
  scfa_step("${name}" DOES "${plan_DOES}" BECAUSE "${plan_BECAUSE}" IN ${plan_IN} OUT "${plan_OUT}"
    COMMAND ${plan_COMMAND}
    COMMAND "${CMAKE_COMMAND}" -E touch "${plan_OUT}")
  set_property(TARGET "${name}" PROPERTY SCFA_NUMBER "base/step/${name}")
endfunction()
