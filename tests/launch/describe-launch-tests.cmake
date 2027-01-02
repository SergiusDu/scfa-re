include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# What ctest has to know of the tests in tests/launch: their label, the folder in which they start and which files they
# read, so that a test runs again when one of them has changed.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#only-what-changed
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/marks/test.cmake")

# The <count> parts of the test program, and the test that asks whether the parts have every case.
function(scfa_describe_parts_of_launch count)
  foreach(part RANGE 1 ${count})
    set_tests_properties(launch_${part} PROPERTIES LABELS "Launch")
  endforeach()
  set_tests_properties(launch_parts PROPERTIES LABELS "Launch" SCFA_EACH_RUN "it asks ctest for the tests of this build")
endfunction()

# All tests of this folder, so it is called behind the last one.
function(scfa_describe_launch_tests)
  get_property(tests DIRECTORY PROPERTY TESTS)
  # From the root: CMake looks for a variable that nobody has set only in scripts below the folder in which it was started.
  set_tests_properties(${tests} PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
  # The rules read every file of the checkout. A script starts the commands, which read all but the sources of the game.
  foreach(test IN LISTS tests)
    if(test MATCHES "^launch_[0-9]+$")
      scfa_test_reads(${test} .)
    elseif(NOT test MATCHES "^(launch_parts|build_benchmark_suite|with_pull_requests_.*)$") # these say it themselves
      scfa_test_reads(${test} . !src !data !tests tests/launch tests/release)
    endif()
  endforeach()
endfunction()
