include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Programs for a developer that look at the simulation or the engine from outside. None is built unless it is asked for.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/target.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../tools/difffuzz/difffuzz.cmake")

# scfa_registration_dump_sim: what the static initializers of the simulation's objects registered, those of <simulation>. Its
# Sim and Core sets have to equal those of the game (scfa_registration_dump), and its sections those of the other systems
# (tests/registry/RegistrationDump.cpp).
function(scfa_add_registration_dump_of_simulation simulation)
  scfa_target(scfa_registration_dump_sim KIND EXECUTABLE FOR "lists what the simulation alone registers when it starts"
    SOURCES "${PROJECT_SOURCE_DIR}/tests/registry/RegistrationDump.cpp" EXCLUDE_FROM_ALL)
  target_link_libraries(scfa_registration_dump_sim PRIVATE ${simulation})
endfunction()

# scfa_library_parts: how long the C and C++ library takes for what the game calls most, with the options and the libraries that
# headless gets, as `<like>` has them. `scfa benchmark --subject library` times it.
function(scfa_add_library_parts like)
  scfa_target(scfa_library_parts KIND EXECUTABLE FOR "times the parts of the C and C++ library that the game calls most"
    SOURCES "${PROJECT_SOURCE_DIR}/tests/benchmark/LibraryParts.cpp" EXCLUDE_FROM_ALL)
  target_link_libraries(scfa_library_parts PRIVATE ${like})
endfunction()

# Those of the build for Linux, macOS and Android, on the simulation alone.
function(scfa_add_simulation_tools)
  # scfa_math_dump (plan WPR.21)
  # The difffuzz targets on every scfa_sim object, as Windows builds them on scfa_engine.
  set(SCFA_MATH_DUMP_ENGINE scfa_sim_whole)
  include("${PROJECT_SOURCE_DIR}/tools/difffuzz/dump.cmake")
  scfa_add_math_dump()

  # scfa-sim-link
  # Every scfa_sim object linked into one executable with no entry point of its
  # own, to list what the simulation references outside itself (plan WPL.3):
  # `cmake --build ... --target scfa-sim-link` fails with that list until it is
  # empty.
  scfa_target(scfa-sim-link KIND EXECUTABLE FOR "links every simulation object into one program, to list what it references outside itself"
    SOURCES "${PROJECT_SOURCE_DIR}/tests/linux/SimLinkMain.cpp")
  target_link_libraries(scfa-sim-link PRIVATE scfa_sim_whole)

  # The network bench (tests/net/NetBench.cpp, tools/netbench): not a test, as on Windows.
  scfa_target(scfa_netbench KIND EXECUTABLE FOR "beats delivery between N players over an impaired in-process network"
    SOURCES "${PROJECT_SOURCE_DIR}/tests/net/NetBench.cpp" EXCLUDE_FROM_ALL)
  target_link_libraries(scfa_netbench PRIVATE scfa_sim_whole scfa_netchannel scfa_monocypher)
  target_compile_definitions(scfa_netbench PRIVATE SCFA_SERVER_MODE=1)

  # A hosted game, its server and a joining game without the engine: https://github.com/Draiget/scfa-re/issues/802
  scfa_target(scfa_meeting_test KIND EXECUTABLE FOR "lets two players meet behind simulated routers, for tools/meeting-test/run.sh"
    SOURCES "${PROJECT_SOURCE_DIR}/tools/meeting-test/MeetMain.cpp")
  target_include_directories(scfa_meeting_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
  target_link_libraries(scfa_meeting_test PRIVATE scfa_online scfa_netchannel)

  scfa_add_registration_dump_of_simulation(scfa_sim_whole)
  scfa_add_library_parts(scfa_sim_whole)
  scfa_check_memory_functions(scfa_registration_dump_sim)
endfunction()

# Those of the build for Windows, on the whole engine.
function(scfa_add_engine_tools)
  scfa_add_difffuzz()
  # Network measurements (docs/measurements/NETWORK_MEASUREMENTS.md): beat delivery between N players over an impaired
  # in-process network, per carrier and console variables; one JSON object per run for tools/netbench. Not a test.
  scfa_target(scfa_netbench KIND EXECUTABLE FOR "beats delivery between N players over an impaired in-process network"
    SOURCES "${PROJECT_SOURCE_DIR}/tests/net/NetBench.cpp" EXCLUDE_FROM_ALL)
  target_link_libraries(scfa_netbench PRIVATE scfa_engine_whole)
  set_target_properties(scfa_netbench PROPERTIES FOLDER "Tools")

  scfa_add_library_parts(scfa_engine_whole)
  if(SCFA_ARCH_X64)
    scfa_add_x87_fma_check(scfa_engine_whole)
  endif()

  # libjuice gathering against a STUN/TURN server (issue #228), run by hand:
  #   scfa_juice_gather <host> <port> [<turn user> <turn password>]
  scfa_target(scfa_juice_gather KIND EXECUTABLE FOR "gathers through libjuice against a STUN or TURN server, by hand"
    SOURCES "${PROJECT_SOURCE_DIR}/tests/netlink/JuiceGatherTest.cpp" EXCLUDE_FROM_ALL)
  target_link_libraries(scfa_juice_gather PRIVATE scfa_juice scfa_codegen)

  # libdatachannel (issue #238): two local peers open an unordered, unreliable
  # data channel and echo datagrams. --bind <address> as above.
  scfa_target(scfa_datachannel_test KIND EXECUTABLE FOR "opens two local data channels and echoes their datagrams, by hand"
    SOURCES "${PROJECT_SOURCE_DIR}/tests/netlink/DataChannelTest.cpp" EXCLUDE_FROM_ALL)
  target_link_libraries(scfa_datachannel_test PRIVATE scfa_datachannel scfa_codegen)
  set_target_properties(scfa_datachannel_test PROPERTIES CXX_STANDARD 17)

  # Added in our engine implementation (dedicated-server plan WPL.4, WPR.11): what
  # the static initialisers of scfa_main's objects registered (tests/registry).
  scfa_target(scfa_registration_dump KIND EXECUTABLE FOR "lists what the static initializers of the engine's objects registered"
    SOURCES "${PROJECT_SOURCE_DIR}/tests/registry/RegistrationDump.cpp" EXCLUDE_FROM_ALL)
  target_link_libraries(scfa_registration_dump PRIVATE scfa_engine_whole)

  # Added in our engine implementation (dedicated-server plan WPL.4, WPR.11): every map in a
  # list loaded with the client's and the headless terrain resource, compared
  # (tests/terrain). Needs the game data: run it from a folder staged like the game's bin
  # folder with --maps <list> /init <init.lua>; without them its test is skipped.
  scfa_target(scfa_terrain_check KIND EXECUTABLE FOR "loads every map in a list with the client's terrain resource, compared"
    SOURCES "${PROJECT_SOURCE_DIR}/tests/terrain/TerrainCheck.cpp" EXCLUDE_FROM_ALL)
  target_link_libraries(scfa_terrain_check PRIVATE scfa_engine_whole gtest)
  set_target_properties(scfa_terrain_check PROPERTIES FOLDER "Tests/Terrain")

  # The targets of tools/difffuzz on the engine's objects.
  set(SCFA_MATH_DUMP_ENGINE scfa_engine_whole)
  include("${PROJECT_SOURCE_DIR}/tools/difffuzz/dump.cmake")
  scfa_add_math_dump()

  # Added in our engine implementation: fuzzes what a mod's font goes through (issue #305).
  # SCFA_FONTFUZZ_SANITIZE adds AddressSanitizer to it and to the two font libraries, so build it in
  # a folder of its own.
  option(SCFA_FONTFUZZ_SANITIZE "Build scfa_fontfuzz and the font libraries with AddressSanitizer" OFF)
  scfa_target(scfa_fontfuzz KIND EXECUTABLE FOR "fuzzes what a mod's font goes through, for the font libraries"
    SOURCES ${PROJECT_SOURCE_DIR}/tools/fontfuzz/FontFuzz.cpp
      ${PROJECT_SOURCE_DIR}/src/moho/render/font/MsdfFontCheck.cpp
      ${PROJECT_SOURCE_DIR}/src/moho/render/font/MsdfFontCook.cpp
    EXCLUDE_FROM_ALL)
  target_include_directories(scfa_fontfuzz PRIVATE ${PROJECT_SOURCE_DIR}/src)
  target_link_libraries(scfa_fontfuzz PRIVATE scfa_freetype scfa_msdfgen scfa_zstd)
  if(SCFA_FONTFUZZ_SANITIZE)
    foreach(_target scfa_fontfuzz scfa_freetype scfa_msdfgen)
      scfa_target_takes(${_target} PRIVATE compile address line-tables)
    endforeach()
    scfa_target_takes(scfa_fontfuzz PRIVATE link address-link)
  endif()
endfunction()

# scfa_x87_fma_check, Windows x64: every case of every set of legacy/math/X87Fma.h against Intel's digests, or against the x87
# unit of this processor, with the math of <engine>. The other systems have it in cmake/engine/x87.cmake.
function(scfa_add_x87_fma_check engine)
  scfa_target(scfa_x87_fma_check KIND EXECUTABLE FOR "compares the routines of sim_FmaMath with the x87 unit, every case"
    SOURCES "${PROJECT_SOURCE_DIR}/tools/x87-oracle/X87FmaCheck.cpp" "${PROJECT_SOURCE_DIR}/tools/x87-oracle/X87Cases.cpp"
      "${PROJECT_SOURCE_DIR}/tests/x87_soft/X87SoftTesting.cpp" EXCLUDE_FROM_ALL)
  target_include_directories(scfa_x87_fma_check PRIVATE "${PROJECT_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}/tools/x87-oracle")
  target_link_libraries(scfa_x87_fma_check PRIVATE ${engine})
endfunction()
