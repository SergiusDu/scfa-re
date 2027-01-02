include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Tells tests while they run where the checkout and the products of the build are: no object has such a path in it.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#only-what-changed
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/marks/test-folders.cmake")

function(scfa_add_checkout_for_tests)
  scfa_target(scfa_checkout_for_tests KIND STATIC FOR "tells a test where the checkout and the products of the build are"
    SOURCES "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/Checkout.cpp" EXCLUDE_FROM_ALL)
  target_include_directories(scfa_checkout_for_tests PUBLIC "${CMAKE_CURRENT_FUNCTION_LIST_DIR}" PRIVATE "${PROJECT_SOURCE_DIR}/src")
  scfa_target_takes(scfa_checkout_for_tests PRIVATE compile platform-header)
  scfa_ours(scfa_checkout_for_tests)
  # A generator with several configurations puts a program of each into the same build folder.
  target_compile_definitions(scfa_checkout_for_tests PRIVATE "SCFA_CONFIGURATION=\"$<CONFIG>\"")
  scfa_support_for_tests(scfa_checkout_for_tests)
  scfa_path_for_tests(checkout "${PROJECT_SOURCE_DIR}")
  scfa_path_for_tests(build-folder "${PROJECT_BINARY_DIR}")
  scfa_path_for_tests(cmake "${CMAKE_COMMAND}")
endfunction()
