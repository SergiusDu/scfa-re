# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# A Windows game executable needs a CRT inventory scope before CMake creates its target.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#windows-c-runtime-ownership
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/deps/cxx-library/windows-crt-inventory.cmake")

function(scfa_check_windows_crt_architecture_scope)
  scfa_windows_crt_inventory(crt)
  scfa_windows_crt_program_allowed(headless_x86 crt tan headless x86)
  scfa_windows_crt_program_allowed(headless_x64 crt tan headless x64)
  scfa_windows_crt_program_allowed(client_x64 crt tan scfa_main x64)
  if(NOT headless_x86 OR headless_x64 OR NOT client_x64)
    scfa_fault(option-effect FOUND "the Windows tangent scopes do not distinguish headless x86 and x64"
      NEEDED "headless x86 and the client may import Windows tangent, and headless x64 is refused"
      NEXT "Check the per-program architecture scopes in the Windows CRT inventory")
  endif()
endfunction()

scfa_check_windows_crt_architecture_scope()

cmake_path(SET SCFA_ROOT NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../../..")
scfa_delete("${WORK}" IN "${BUILD}" WHY "the configure fixture starts with an empty build folder")
scfa_mark(failed "${WORK}")
if(failed)
  scfa_fault(file-stays FOUND "${WORK}: ${failed}" NEEDED "an owned configure fixture"
    NEXT "Check whether the test can write to the build folder")
endif()
string(CONFIGURE [==[
cmake_minimum_required(VERSION @CMAKE_MINIMUM_REQUIRED_VERSION@)
project(WindowsCrtProgramCoverage LANGUAGES NONE)
set(SCFA_PLATFORM_WINDOWS ON)
include([[@SCFA_ROOT@/cmake/programs/properties/shipped-program.cmake]])
scfa_shipped_program(scfa_windows_crt_unregistered_plant FOR "tests registration of a new Windows game executable")
]==] project_source @ONLY)
scfa_write("${WORK}/CMakeLists.txt" CONTENT "${project_source}" WHY "configure a Windows executable declaration without compiling it")
scfa_ask(output WHY "configure refuses a Windows game executable without a CRT scope" ENDS 0 1
  COMMAND "${CMAKE_COMMAND}" -G Ninja "-DCMAKE_MAKE_PROGRAM=${NINJA}" -S "${WORK}" -B "${WORK}/build" ERROR_VARIABLE diagnosis)
scfa_delete("${WORK}" IN "${BUILD}" WHY "the configure fixture has reported its result")
if(NOT output_END STREQUAL "1" OR NOT diagnosis MATCHES "Windows CRT inventory has no program scfa_windows_crt_unregistered_plant")
  scfa_fault(option-effect FOUND "the Windows CRT configure plant ended with ${output_END}: ${output}\n${diagnosis}"
    NEEDED "configure refuses the unregistered Windows executable before creating it"
    NEXT "Keep CRT registration in scfa_shipped_program")
endif()
