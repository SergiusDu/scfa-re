include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Has CMake measure every step of every build and test run, without being asked. A build with nothing to do records nothing.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#record
#
#   scfa_record()    before the first target
include("${CMAKE_CURRENT_LIST_DIR}/../files/write.cmake")

function(scfa_record)
  file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/record") # ccache writes its lines there and makes no folder
  scfa_mark(failed "${CMAKE_CURRENT_BINARY_DIR}/record") # else nothing in it may be deleted, as nothing proves whose it is
  if(failed)
    scfa_fault(file-stays FOUND "the mark of the folder record was not written: ${failed}"
      NEEDED "a folder that says who made it" NEXT "Look for room on the disk")
  endif()
  cmake_path(SET checkout NORMALIZE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../..") # a script starts in its own checkout
  cmake_instrumentation(API_VERSION 1 DATA_VERSION 1.2
    HOOKS postCMakeBuild postBuild postCTest
    OPTIONS staticSystemInformation dynamicSystemInformation
    CALLBACK ${CMAKE_COMMAND} -E chdir "${checkout}" ${CMAKE_COMMAND} "-DTO=${CMAKE_CURRENT_BINARY_DIR}/record" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/times.cmake")
endfunction()
