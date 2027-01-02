# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Asks Ninja for the commands of the simulation and hands them to the program that records them.
#
#   cmake -DPROGRAM=<scfa_simulation_includes> -DNINJA=<ninja> -DBUILD=<folder> -DTARGET=<target of Ninja>
#     -DSOURCES=<list> -DOBJECTS=<list> -DRECORD=<file> [-DSOURCES_FOLDER=<folder> -DOBJECTS_FOLDER=<folder>]
#     -P cmake/engine/gates/simulation-includes/configured-commands/start-commands-recorder.cmake
#
# The two folders are those of the whole engine, from whose objects a build for Windows takes the simulation.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
include("${CMAKE_CURRENT_LIST_DIR}/../../../../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../../../base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../../../base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../../../base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../../../base/text/value-of.cmake")

foreach(word IN ITEMS PROGRAM NINJA BUILD TARGET SOURCES OBJECTS RECORD)
  scfa_value_of(given ${word})
  if(given STREQUAL "")
    scfa_fault(program-end FOUND "start-commands-recorder.cmake without ${word}" NEEDED "-D${word}=<value>"
      NEXT "Look at the step in cmake/engine/gates/simulation-includes/configured-commands/record-commands-step.cmake")
  endif()
endforeach()

# This tool of Ninja ends before it opens a log, and -n writes nothing: the Ninja that runs this step is writing both logs.
set(asked "${RECORD}.asked")
scfa_run(WHY "the commands that make the objects of ${TARGET}"
  COMMAND "${NINJA}" -n -C "${BUILD}" --quiet -t compdb-targets -x "${TARGET}" OUTPUT_FILE "${asked}")
if(DEFINED OBJECTS_FOLDER)
  set(question windows "${BUILD}" "${asked}" "${SOURCES}" "${SOURCES_FOLDER}" "${OBJECTS_FOLDER}" "${OBJECTS}")
else()
  set(question posix "${BUILD}" "${asked}" "${SOURCES}" "${OBJECTS}")
endif()
scfa_run(WHY "a record of these commands" COMMAND "${PROGRAM}" ${question} "${RECORD}")
scfa_made("${asked}") # by the Ninja above
cmake_path(GET asked PARENT_PATH folder)
scfa_delete("${asked}" IN "${folder}" WHY "the record says all of it that is needed")
