include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Programs for a developer that look at the simulation from outside. None is built unless it is asked for.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

function(scfa_add_simulation_tools)
  # scfa_math_dump (plan WPR.21)
  # The difffuzz targets on every scfa_sim object, as Windows builds them on scfa_engine.
  set(SCFA_MATH_DUMP_ENGINE scfa_sim)
  include("${PROJECT_SOURCE_DIR}/tools/difffuzz/dump.cmake")

  # scfa-sim-link
  # Every scfa_sim object linked into one executable with no entry point of its
  # own, to list what the simulation references outside itself (plan WPL.3):
  # `cmake --build ... --target scfa-sim-link` fails with that list until it is
  # empty.
  add_executable(scfa-sim-link "${PROJECT_SOURCE_DIR}/tests/linux/SimLinkMain.cpp")
  target_link_libraries(scfa-sim-link PRIVATE scfa_sim)

  # The network bench (tests/net/NetBench.cpp, tools/netbench): not a test, as on Windows.
  add_executable(scfa_netbench EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/net/NetBench.cpp")
  target_link_libraries(scfa_netbench PRIVATE scfa_sim scfa_netchannel scfa_monocypher)
  target_compile_definitions(scfa_netbench PRIVATE SCFA_SERVER_MODE=1)

  # scfa_registration_dump_sim (plan WPL.4)
  # What the static initialisers of the Linux scfa_sim objects registered (tests/registry): its
  # sections must equal Windows' scfa_registration_dump_sim (src/CMakeLists.txt).
  add_executable(scfa_registration_dump_sim EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/registry/RegistrationDump.cpp")
  target_link_libraries(scfa_registration_dump_sim PRIVATE scfa_sim)
  scfa_check_memory_functions(scfa_registration_dump_sim)
endfunction()
