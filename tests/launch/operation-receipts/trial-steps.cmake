include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# What the trials of the receipts share: the check of what a person has given, a program with the end that it has to
# have, and the marks that show which commands have started.
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/receipt-of-each-operation.md

include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/run/run.cmake")

# Ends the trial: what was seen is not what the page of the receipts says.
function(trial_refuse found needed)
  scfa_fault(program-end FOUND "${found}" NEEDED "${needed}"
    NEXT "Read what the small project in SCRATCH did, then correct the trial or the page of the receipts")
endfunction()

# Runs the program behind <expected> in <work>. Any other end ends the trial.
function(trial_exec work expected)
  scfa_ask(said WHY "does one step of a trial of receipts" ENDS ${expected}
    COMMAND ${ARGN} WORKING_DIRECTORY "${work}" INPUT_FILE /dev/null ERROR_VARIABLE error)
endfunction()

# Refuses a command <name> that has started in <work> when <expected> is OFF, or has not when it is ON.
function(trial_started work name expected)
  set(there OFF)
  if(EXISTS "${work}/${name}.start")
    set(there ON)
  endif()
  if(NOT there STREQUAL expected)
    trial_refuse("the start of ${name} in ${work}: ${there}" "${expected}")
  endif()
endfunction()

# Takes the marks of the commands <names> away, so that the next build shows which of them it starts.
function(trial_forget_starts work)
  foreach(name IN LISTS ARGN)
    scfa_delete("${work}/${name}.start" IN "${SCRATCH}" WHY "the next build shows by it whether ${name} starts")
  endforeach()
endfunction()

function(_trial_needs)
  foreach(required IN LISTS ARGN)
    if(NOT IS_ABSOLUTE "${${required}}" OR NOT EXISTS "${${required}}")
      trial_refuse("${required} is \"${${required}}\"" "an absolute path that is there")
    endif()
  endforeach()
endfunction()

# Looks at what the <trials> need, marks SCRATCH as theirs and compiles the program that plants the faults.
function(trial_prepare)
  if(NOT CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
    trial_refuse("this computer runs ${CMAKE_HOST_SYSTEM_NAME}" "macOS, whose processes the small programs know")
  endif()
  _trial_needs(SCRATCH CLANG)
  if("edge" IN_LIST ARGN)
    _trial_needs(NINJA PATCHED_NINJA)
  endif()
  if("cache" IN_LIST ARGN)
    _trial_needs(CCACHE)
  endif()
  if("bootstrap" IN_LIST ARGN)
    _trial_needs(NINJA FLATC FLATBUFFERS_INCLUDE)
  endif()
  file(GLOB occupied LIST_DIRECTORIES true "${SCRATCH}/*" "${SCRATCH}/.*")
  if(occupied)
    trial_refuse("SCRATCH holds ${occupied}" "an empty folder of a RAM disk")
  endif()
  scfa_mark(not_marked "${SCRATCH}")
  if(not_marked)
    trial_refuse("SCRATCH could not be marked: ${not_marked}" "a folder that the trial may write to")
  endif()
  file(MAKE_DIRECTORY "${SCRATCH}/tmp")
  trial_exec("${SCRATCH}" 0 "${CMAKE_COMMAND}" -E env "TMPDIR=${SCRATCH}/tmp"
    "${CLANG}" --driver-mode=g++ -std=c++17 -Wall -Wextra -Werror
    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/edge/edge-command.cpp" -o "${SCRATCH}/edge-command")
endfunction()
