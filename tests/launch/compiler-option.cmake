# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# A file of options that lies on a computer changes no build: cmake/base/toolchains/compiler-without-option-files.cmake. The
# compiler of this build says what it would start (-###), with a planted file that makes its arithmetic another one. ctest
# runs it as `compiler_option`:
#
#   cmake -DCOMPILER=<clang> -DWORK=<a folder of its own> -P tests/launch/compiler-option.cmake
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/toolchains/compiler-without-option-files.cmake")

# Sets <out> to what the compiler would start with the options <ARGN>.
function(_scfa_ask_what_would_start out)
  scfa_ask(printed WHY "what the compiler would start" ENDS 0
    COMMAND "${COMPILER}" ${ARGN} "--config-user-dir=${WORK}" "-###" -c a.c WORKING_DIRECTORY "${WORK}" ERROR_VARIABLE said)
  if(NOT said MATCHES "\"-cc1\"")
    scfa_fault(program-unjudged FOUND "the compiler does not say what it would start:\n${said}"
      NEEDED "its own line with \"-cc1\"" NEXT "Read what it says to ${COMPILER} -### -c a.c")
  endif()
  set(${out} "${said}" PARENT_SCOPE)
endfunction()

function(_scfa_try_compiler_option)
  scfa_write("${WORK}/a.c" CONTENT "int a;" WHY "a source for a command that is only shown")
  scfa_write("${WORK}/clang.cfg" CONTENT "-Xclang -ffp-contract=fast" WHY "the file of options that no build may read")
  _scfa_ask_what_would_start(without)
  if(NOT without MATCHES "-ffp-contract=fast")
    scfa_fault(program-unjudged FOUND "the compiler does not read the planted file:\n${without}"
      NEEDED "a file that it reads, or the next answer shows nothing" NEXT "Ask which name it looks for: ${COMPILER} -v")
  endif()
  scfa_take_compiler_option()
  _scfa_ask_what_would_start(with ${SCFA_COMPILER_OPTION})
  if(with MATCHES "-ffp-contract=fast" OR with MATCHES "Configuration file:")
    scfa_fault(options-of-this-computer FOUND "the compiler reads a file of options in spite of ${SCFA_COMPILER_OPTION}:\n${with}"
      NEEDED "commands that are the same on every computer"
      NEXT "Look for the option of this compiler: https://clang.llvm.org/docs/UsersManual.html#configuration-files")
  endif()
  message(STATUS "No file of options gets into a compile")
endfunction()
_scfa_try_compiler_option()
