# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# The faults planted in a stand-in project whose build starts one of its own tests, directly or from a script.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#states-and-events
include_guard(GLOBAL)

# What the project of <case> gets behind its text; "" for a case whose build starts no test.
function(_scfa_built_test_start out case)
  set(planted [=[
enable_testing()
add_executable(planted_check EXCLUDE_FROM_ALL main.cpp)
add_test(NAME planted_check COMMAND planted_check)
]=])
  if(case MATCHES "^(starts-built-test|instrumented-built-test)$")
    string(APPEND planted [=[
add_custom_command(TARGET fixture POST_BUILD COMMAND "$<TARGET_FILE:planted_check>" VERBATIM)
]=])
  elseif(case STREQUAL "scripted-built-test") # as CMake writes a step that is too long for one command
    string(APPEND planted [=[
if(CMAKE_HOST_WIN32)
  file(GENERATE OUTPUT "${PROJECT_BINARY_DIR}/step.bat" CONTENT
    "@echo off\n\"$<TARGET_FILE:planted_check>\" || (set FAIL_LINE=2& goto :ABORT)\ngoto :EOF\n")
  set(step cmd.exe /C step.bat)
else()
  file(GENERATE OUTPUT "${PROJECT_BINARY_DIR}/step.sh" CONTENT "set -e\n\n\"$<TARGET_FILE:planted_check>\"\n")
  set(step /bin/sh step.sh)
endif()
add_custom_command(TARGET fixture POST_BUILD COMMAND ${step} 0123456789abcdef VERBATIM)
]=])
  else()
    set(planted "")
  endif()
  set(${out} "${planted}" PARENT_SCOPE)
endfunction()
