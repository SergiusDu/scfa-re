# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Compiles code that reads the mouse and may not wait: the compiler refuses each way to wait, and by what the build was
# configured with, not by what the source could be.
#
#   cmake -DBUILD=<build folder> -DWORK=<folder> -DSCFA_ROOT=<folder>
#     -P tests/launch/input-module/capture-never-waits/prove-wait-is-refused.cmake
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#where-each-part-is-proven
include("${CMAKE_CURRENT_LIST_DIR}/../../../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../../../cmake/base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../../../cmake/base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../parent-build-tools.cmake")

cmake_path(GET WORK PARENT_PATH around)
scfa_delete("${WORK}" IN "${around}" WHY "an object of an earlier run would pass for one of this run")
scfa_mark(not_marked "${WORK}")
if(not_marked)
  scfa_fault(file-stays FOUND "${WORK} could not be marked: ${not_marked}" NEEDED "a folder that the next run may delete"
    NEXT "Look whether the folder of the tests can be written to")
endif()
scfa_parent_build_tools(tools "${BUILD}")
foreach(may_wait IN ITEMS OFF ON)
  scfa_run(WHY "configures the small capture, may wait: ${may_wait}"
    COMMAND "${CMAKE_COMMAND}" -G Ninja ${tools} -S "${CMAKE_CURRENT_LIST_DIR}/small-capture" -B "${WORK}"
      -DCMAKE_BUILD_TYPE=Release "-DSCFA_ROOT=${SCFA_ROOT}" "-DUSE_NATIVE_CURSOR=${may_wait}" OUTPUT_VARIABLE said)
  scfa_ask(said WHY "compiles the small capture" ENDS 0 1
    COMMAND "${CMAKE_COMMAND}" --build "${WORK}" --target input_capture ERROR_VARIABLE errors)
  if(may_wait)
    if(said_END EQUAL 0 OR NOT said MATCHES "PollNativeCursor" OR NOT said MATCHES "-Wfunction-effects")
      scfa_fault(program-end FOUND "the compiler said:\n${said}${errors}"
        NEEDED "that it refuses PollNativeCursor by -Wfunction-effects"
        NEXT "Look at small-capture/Capture.cpp and at the options of this compiler")
    endif()
  elseif(NOT said_END EQUAL 0)
    scfa_fault(program-end FOUND "the capture without a wait was refused:\n${said}${errors}" NEEDED "that it compiles"
      NEXT "Look at small-capture/Capture.cpp")
  endif()
endforeach()

# -verify: the compiler has to say each refusal that the file names, at its line, and no other.
load_cache("${BUILD}" READ_WITH_PREFIX parent_ CMAKE_CXX_COMPILER)
scfa_run(WHY "compiles each way to wait"
  COMMAND "${parent_CMAKE_CXX_COMPILER}" -std=c++23 -fsyntax-only -Werror=function-effects -Xclang -verify
    "${CMAKE_CURRENT_LIST_DIR}/WaysToWait.cpp")
scfa_delete("${WORK}" IN "${around}" WHY "nothing reads the small capture any more")
