include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1470
#
# A test program of several folders belongs to the parts of each of them, whatever the order of its sources, and one of
# the sim alone never to the game's window. ctest runs it as `parts_of_programs`.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/rows/test-parts.cmake")

set(sim tests/sim/BuildPlacementTests.cpp src/moho/sim/Sim.cpp)
set(ui tests/ui/BuildDragLineTests.cpp)
foreach(row IN ITEMS
    "game server headless|${sim};${ui}"
    "game server headless|${ui};${sim}"
    "server headless|${sim}"
    "game|${ui};tests/view/A.cpp"
    "server headless|src/moho/sim/Sim.cpp")
  string(REPLACE "|" ";" row "${row}")
  list(POP_FRONT row expected)
  scfa_parts_of_program(parts none math_dump ${row})
  list(JOIN parts " " parts)
  if(NOT parts STREQUAL expected OR none)
    scfa_fault(test-part FOUND "a test program of ${row} belongs to \"${parts}\" (without a row: \"${none}\")"
      NEEDED "the parts \"${expected}\"" NEXT "Look at scfa_parts_of_program in cmake/base/rows/test-parts.cmake")
  endif()
endforeach()
scfa_parts_of_program(parts none x tests/sim/A.cpp tests/no_such_folder/B.cpp)
if(NOT none STREQUAL "no_such_folder")
  scfa_fault(test-part FOUND "for a folder that no part has \"${none}\" is named" NEEDED "its name, which stops the configure"
    NEXT "Look at scfa_parts_of_program in cmake/base/rows/test-parts.cmake")
endif()
