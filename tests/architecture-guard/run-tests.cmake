# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Builds the tests of architecture-guard on their own, without any part of the game, and runs them.
#
#   cmake -P tests/architecture-guard/run-tests.cmake
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests

include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/deps/host-check-program.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/marks/fault.cmake")

cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH root)
cmake_path(GET root PARENT_PATH root)
set(build "${root}/build/tests-of-architecture-guard")
scfa_small_tool(program scfa_architecture_guard_tests tests/architecture-guard "${build}")
scfa_ask(known WHY "which tests the build of the architecture-guard tests has" ENDS 0
  COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${build}" --show-only=json-v1)
foreach(test architecture-guard architecture-guard-no-case architecture-guard-forbidden-calls)
  if(NOT known MATCHES "\"name\" : \"${test}\"") # one that is gone would fail nothing
    scfa_fault(test-inputs FOUND "The build has no test ${test}"
      NEEDED "the tests architecture-guard, architecture-guard-no-case and architecture-guard-forbidden-calls"
      NEXT "Register each test in tests/architecture-guard/CMakeLists.txt and in the folder beside it")
  endif()
endforeach()
scfa_run(WHY "running the tests of architecture-guard"
  COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${build}" --output-on-failure --no-tests=error)
