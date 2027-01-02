# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Whether the build takes the same parts from a declaration as the program, whatever stands in its comments and duties,
# compiles whatever the reader of C++ reads, and leaves no test out for its name.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests

include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/files/write.cmake")

# Plants a declaration, files of each ending and files named as tests, and stops when the build takes other parts, files
# or tests from them than the program does.
function(scfa_architecture_guard_parts_in_the_build)
  set(declaration "${CMAKE_CURRENT_BINARY_DIR}/architecture.module")
  scfa_write("${declaration}" CONTENT [=[
module m
duty   One; two [three; four
layer  x # five; six \
use    x/c
part   x/a
duty   Seven]; eight \
use    x/b
part   x/b
]=] WHY "a declaration with comments and duties that hold signs which split a line of a declaration")
  scfa_architecture_guard_parts("${declaration}")
  set(found "${PARTS}|${USES_x/a}|${USES_x/b}")
  if(NOT found STREQUAL "x/a;x/b|x/c;x/b|x/c")
    scfa_fault(files-judged FOUND "The build takes other parts from ${declaration}: ${found}"
      NEEDED "x/a;x/b|x/c;x/b|x/c"
      NEXT "Read a declaration line by line, whatever stands in its comments and duties")
  endif()

  set(folder "${CMAKE_CURRENT_BINARY_DIR}/part")
  set(sources c cc cpp cppm cxx m mm)
  set(headers h hh hpp hxx inc inl ipp)
  foreach(ending IN LISTS sources headers ITEMS txt)
    scfa_write("${folder}/a.${ending}" CONTENT ""
      WHY "a file of each ending, so that the build takes the same files as the reader of C++")
  endforeach()
  scfa_architecture_guard_code("${folder}")
  set(expected "${sources};${headers}")
  list(TRANSFORM expected PREPEND "${folder}/a.")
  if(NOT "${SOURCES};${HEADERS}" STREQUAL expected)
    scfa_fault(files-judged FOUND "The build takes other files than the reader of C++: ${SOURCES};${HEADERS}"
      NEEDED "${expected}"
      NEXT "Take the endings of the same lists of the reader of C++")
  endif()

  set(folder "${CMAKE_CURRENT_BINARY_DIR}/tests")
  foreach(file IN ITEMS a/OneTests.cpp a/OneTests.cc a/OneTest.cpp a/One.h Two.cpp TwoTests.cpp notes.txt)
    scfa_write("${folder}/${file}" CONTENT ""
      WHY "a file named as a test and one named otherwise, so that no test is left out for its name")
  endforeach()
  scfa_architecture_guard_test_files("${folder}")
  set(expected Two.cpp a/OneTest.cpp a/OneTests.cc TwoTests.cpp a/OneTests.cpp)
  list(TRANSFORM expected PREPEND "${folder}/")
  if(NOT "${NO_TESTS};${TESTS}" STREQUAL expected)
    scfa_fault(test-inputs FOUND "The build leaves out or takes other tests: ${NO_TESTS};${TESTS}"
      NEEDED "${expected}"
      NEXT "Name each <what it tests>Tests.cpp, and compile whatever the reader of C++ reads")
  endif()
endfunction()
scfa_architecture_guard_parts_in_the_build()
