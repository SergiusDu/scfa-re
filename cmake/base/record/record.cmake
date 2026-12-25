include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1141
#
# Has CMake measure every step of every build and test run, without being asked. A build with nothing to do records nothing.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#record
#
#   scfa_record()    before the first target

function(scfa_record)
  file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/record") # ccache writes its lines there and makes no folder
  cmake_instrumentation(API_VERSION 1 DATA_VERSION 1.2
    HOOKS postCMakeBuild postBuild postCTest
    OPTIONS staticSystemInformation dynamicSystemInformation
    CALLBACK ${CMAKE_COMMAND} "-DTO=${CMAKE_BINARY_DIR}/record" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/times.cmake")
endfunction()
