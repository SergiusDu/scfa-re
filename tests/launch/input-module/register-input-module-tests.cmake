include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Registers the tests that hold the input module to its promises. They run on every system.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#where-each-part-is-proven
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/marks/test-script.cmake")

function(scfa_register_input_module_tests)
  scfa_test_cmake(input_capture_never_waits LABEL Launch
    BREAKS "code that reads the mouse can wait for the graphics card, and the cursor stops with it"
    READS tests/launch/input-module/capture-never-waits tests/launch/parent-build-tools.cmake
    COMMAND "-DBUILD=${PROJECT_BINARY_DIR}" "-DWORK=${PROJECT_BINARY_DIR}/input-capture-never-waits-test"
      "-DSCFA_ROOT=${PROJECT_SOURCE_DIR}" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/capture-never-waits/prove-wait-is-refused.cmake")
endfunction()
