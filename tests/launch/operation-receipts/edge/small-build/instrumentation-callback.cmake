# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# CMake starts it after a build. It marks that a compile was recorded, and then fails: its end does not reach the build.
#
#   cmake -DSCFA_ROOT=<checkout> -DWORK=<build folder> -P instrumentation-callback.cmake <index of the record>
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/receipt-of-each-operation.md
include("${SCFA_ROOT}/cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${SCFA_ROOT}/cmake/base/marks/fault.cmake")

function(_scfa_mark_recorded_compile index)
  cmake_path(GET index PARENT_PATH folder)
  cmake_path(GET folder PARENT_PATH data)
  file(READ "${index}" contents)
  string(JSON count LENGTH "${contents}" snippets)
  if(count GREATER 0)
    math(EXPR last "${count} - 1")
    foreach(position RANGE ${last})
      string(JSON name GET "${contents}" snippets "${position}")
      file(READ "${data}/${name}" snippet)
      string(JSON role GET "${snippet}" role)
      if(role STREQUAL "compile")
        file(TOUCH "${WORK}/compile-callback.start")
      endif()
    endforeach()
  endif()
  scfa_fault(program-end FOUND "the callback fails, as the trial wants it" NEEDED "a build that goes on or stops"
    NEXT "Nothing: edge/cmake-edges.cmake looks at the end of the build")
endfunction()

_scfa_mark_recorded_compile("${CMAKE_ARGV5}")
