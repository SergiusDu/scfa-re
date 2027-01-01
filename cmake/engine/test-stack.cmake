include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Stack objects for tests that do not link the whole engine.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/target.cmake")
# Makes scfa_crash_stack, the objects by which such a test names the function that a fault stopped, as the engine does by
# itself (src/platform/posix/FatalSignals.h). Without them ctest says SegFault and nothing else.
function(scfa_add_crash_stack)
  scfa_target(scfa_crash_stack KIND OBJECT FOR "names the function in which a test without the engine stopped"
    SOURCES "${PROJECT_SOURCE_DIR}/src/platform/posix/Backtrace.cpp" "${PROJECT_SOURCE_DIR}/src/platform/posix/FatalSignals.cpp"
      "${PROJECT_SOURCE_DIR}/src/platform/posix/FunctionName.cpp"
    EXCLUDE_FROM_ALL)
  target_include_directories(scfa_crash_stack PRIVATE "${PROJECT_SOURCE_DIR}/src")
  target_link_libraries(scfa_crash_stack PRIVATE scfa_test_options PUBLIC ${CMAKE_DL_LIBS}) # dladdr
endfunction()

# The same on Windows: scfa_fault_stack for every test, and scfa_stack, which the engine has in it, for those without it.
function(scfa_add_fault_stack)
  scfa_target(scfa_stack KIND OBJECT FOR "walks a stack and finds the names in it"
    SOURCES "${PROJECT_SOURCE_DIR}/src/platform/windows/Stack.cpp" EXCLUDE_FROM_ALL)
  scfa_target(scfa_fault_stack KIND OBJECT FOR "names the function in which a test stopped"
    SOURCES "${PROJECT_SOURCE_DIR}/src/platform/windows/FaultStack.cpp" EXCLUDE_FROM_ALL)
  foreach(target IN ITEMS scfa_stack scfa_fault_stack)
    target_link_libraries(${target} PRIVATE scfa_sim_settings PUBLIC dbghelp)
  endforeach()
endfunction()

