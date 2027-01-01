include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# What each proof on the compiled simulation does: it begins in an empty folder, and it says what is wrong in one form.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/run/run.cmake")

# Stops the proof: <found> is what came, <needed> what had to come.
function(scfa_simulation_proof_failed found needed)
  scfa_fault(program-end FOUND "${found}" NEEDED "${needed}"
    NEXT "Look at tools/architecture-guard/adapters/simulation-includes and cmake/engine/gates/simulation-includes")
endfunction()

# Deletes <folder> with all that an earlier or this run made in it.
function(scfa_delete_proof_folder folder)
  cmake_path(GET folder PARENT_PATH around)
  scfa_delete("${folder}" IN "${around}" WHY "what one run of the proof made would pass for the result of the next one")
endfunction()

# Makes <folder> empty and marks it, so that the next run may delete it.
function(scfa_begin_proof_folder folder)
  scfa_delete_proof_folder("${folder}")
  scfa_mark(not_marked "${folder}")
  if(not_marked)
    scfa_fault(file-stays FOUND "${folder} could not be marked: ${not_marked}" NEEDED "a folder that the next run may delete"
      NEXT "Look whether the folder of the tests can be written to")
  endif()
endfunction()

# The program has to refuse the words <ARGN> with <cause>, a regular expression.
function(scfa_refuse_recording cause)
  scfa_ask(said WHY "asks for a record that must not be made" ENDS 0 1
    COMMAND "${PROGRAM}" ${ARGN} ERROR_VARIABLE errors)
  if(said_END EQUAL 0 OR NOT errors MATCHES "${cause}")
    scfa_simulation_proof_failed("the program said: ${said}${errors}" "that it refuses the record with \"${cause}\"")
  endif()
endfunction()
