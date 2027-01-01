include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The files that a test loads from the folder of its program, for BESIDE in the rows of tests: test.cmake.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests
include("${CMAKE_CURRENT_LIST_DIR}/target.cmake")

# Copies the files <...> beside the test <program>, each by a step with its input: a new one comes there without a link of the
# program. Sets <out> to the copies, which the test names as its files.
function(scfa_put_beside out program)
  set(copies "")
  foreach(file IN LISTS ARGN)
    cmake_path(GET file FILENAME name)
    set(copy "${CMAKE_CURRENT_BINARY_DIR}/${name}")
    string(MAKE_C_IDENTIFIER "beside_${name}" step)
    if(NOT TARGET ${step}) # another test has the same beside it
      scfa_step(${step} DOES "Putting ${name} beside the tests"
        BECAUSE "a test loads it from the folder of its program, and has to get a new one too"
        IN "${file}" OUT "${copy}" COMMAND "${CMAKE_COMMAND}" -E copy "${file}" "${copy}")
    endif()
    add_dependencies(${program} ${step})
    list(APPEND copies "${copy}")
  endforeach()
  set(${out} "${copies}" PARENT_SCOPE)
endfunction()
