# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1225
#
# Counts the programs that a new commit links again. Each program that has the object with the commit in it is one of them,
# also when nothing else has changed, and its tests run again. Only what people get has it: scfa_links_commit in
# cmake/engine/build-info.cmake. The tests take the engine by scfa_engine_archive, which has another object in that place.
#
#   cmake -DFOLDER=<build folder> "-DWITH=<program>;..." "-DWITHOUT=<program>;..." -P cmake/engine/gates/check-commit-reach.cmake
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/SIMULATION_AND_RELEASE.md#tests-and-the-engine
include("${CMAKE_CURRENT_LIST_DIR}/../../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../base/run/run.cmake")
if("${WITH}" STREQUAL "" OR "${WITHOUT}" STREQUAL "")
  scfa_fault(commit-reach FOUND "no program to look at" NEEDED "WITH, the programs that have the commit, and WITHOUT, all others"
    NEXT "Name them: the test commit_reach does")
endif()
if(NOT DEFINED NINJA)
  file(STRINGS "${FOLDER}/CMakeCache.txt" NINJA REGEX "^CMAKE_MAKE_PROGRAM:")
  string(REGEX REPLACE "^[^=]*=" "" NINJA "${NINJA}")
endif()

# Sets <out> to the objects with the commit in them that one of the programs <...> is linked from. What Ninja tells behind `||` has
# to be there before, as the game that a test starts, and links nothing again.
function(objects_of out)
  set(ask ${ARGN})
  set(asked "")
  set(objects "")
  while(ask)
    scfa_ask(said WHY "what these programs are linked from" ENDS 0 COMMAND "${NINJA}" -C "${FOLDER}" -t query ${ask})
    list(APPEND asked ${ask})
    string(REGEX REPLACE "\n  outputs:\n(    [^\n]*\n)*" "\n" said "${said}\n")
    string(REGEX MATCHALL "\n    ([|] )?[^| \n][^\n]*" inputs "${said}")
    list(TRANSFORM inputs REPLACE "^\n    ([|] )?" "")
    list(REMOVE_DUPLICATES inputs)
    set(found ${inputs})
    list(FILTER found INCLUDE REGEX "[/\\\\]BuildInfo[.]cpp[.]o(bj)?$")
    list(APPEND objects ${found})
    set(ask ${inputs}) # a library, or the program behind a name of CMake; an object is the end
    list(FILTER ask EXCLUDE REGEX "[.](o|obj|cpp|cc|c|S|h|rc|res|def|txt|cmake|stamp|tbd|dylib|so|dll)$")
    list(REMOVE_ITEM ask ${asked})
  endwhile()
  list(FILTER objects EXCLUDE REGEX "scfa_build_info_of_tests")
  set(${out} "${objects}" PARENT_SCOPE)
endfunction()

objects_of(objects ${WITH})
if(NOT objects)
  list(JOIN WITH ", " names)
  scfa_fault(commit-reach FOUND "none of ${names} has the object with the commit in it" NEEDED "a look that finds it where it is"
    NEXT "Correct what this script reads of Ninja's answer, or the calls of scfa_links_commit")
endif()
objects_of(objects ${WITHOUT})
if(objects)
  set(wrong "")
  foreach(program IN LISTS WITHOUT)
    objects_of(objects ${program})
    if(objects)
      list(APPEND wrong ${program})
    endif()
  endforeach()
  list(LENGTH wrong many)
  list(JOIN wrong ", " wrong)
  scfa_fault(commit-reach FOUND "a new commit links these ${many} programs again: ${wrong}"
    NEEDED "the commit only in programs that people get" NEXT "Link scfa_sim_whole or scfa_engine_whole, which have no commit, \
and not the objects of the engine; for a program that people get call scfa_links_commit")
endif()
list(LENGTH WITH with)
list(LENGTH WITHOUT without)
message("${with} programs have the commit in them, and none of the ${without} others.")
