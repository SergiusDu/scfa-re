include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Programs for a developer that look at the simulation or the engine from outside. None is built unless it is asked for.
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

# Those of the build for Windows, on the whole engine.
function(scfa_add_engine_tools)
  # Network measurements (docs/measurements/NETWORK_MEASUREMENTS.md): beat delivery between N players over an impaired
  # in-process network, per carrier and console variables; one JSON object per run for tools/netbench. Not a test.
  add_executable(scfa_netbench EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/net/NetBench.cpp")
  target_link_libraries(scfa_netbench PRIVATE scfa_engine_whole)
  set_target_properties(scfa_netbench PROPERTIES FOLDER "Tools")

  # libjuice gathering against a STUN/TURN server (issue #228), run by hand:
  #   scfa_juice_gather <host> <port> [<turn user> <turn password>]
  add_executable(scfa_juice_gather EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/netlink/JuiceGatherTest.cpp")
  target_link_libraries(scfa_juice_gather PRIVATE scfa_juice scfa_codegen)

  # libdatachannel (issue #238): two local peers open an unordered, unreliable
  # data channel and echo datagrams. --bind <address> as above.
  add_executable(scfa_datachannel_test EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/netlink/DataChannelTest.cpp")
  target_link_libraries(scfa_datachannel_test PRIVATE scfa_datachannel scfa_codegen)
  set_target_properties(scfa_datachannel_test PROPERTIES CXX_STANDARD 17)
  target_compile_options(scfa_datachannel_test PRIVATE /EHsc) # libdatachannel throws

  # Added in our engine implementation (dedicated-server plan WPL.4, WPR.11): what
  # the static initialisers of scfa_main's objects registered (tests/registry).
  add_executable(scfa_registration_dump EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/registry/RegistrationDump.cpp")
  target_link_libraries(scfa_registration_dump PRIVATE scfa_engine_whole)

  # Added in our engine implementation (dedicated-server plan WPL.4, WPR.11): every map in a
  # list loaded with the client's and the headless terrain resource, compared
  # (tests/terrain). Needs the game data: run it from a folder staged like the game's bin
  # folder with --maps <list> /init <init.lua>; without them its test is skipped.
  add_executable(scfa_terrain_check EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/terrain/TerrainCheck.cpp")
  target_link_libraries(scfa_terrain_check PRIVATE scfa_engine_whole gtest)
  set_target_properties(scfa_terrain_check PROPERTIES FOLDER "Tests/Terrain")

  # The targets of tools/difffuzz on the engine's objects.
  set(SCFA_MATH_DUMP_ENGINE scfa_engine_whole)
  include("${PROJECT_SOURCE_DIR}/tools/difffuzz/dump.cmake")

  # Added in our engine implementation: fuzzes what a mod's font goes through (issue #305).
  # SCFA_FONTFUZZ_SANITIZE adds AddressSanitizer to it and to the two font libraries, so build it in
  # a folder of its own.
  option(SCFA_FONTFUZZ_SANITIZE "Build scfa_fontfuzz and the font libraries with AddressSanitizer" OFF)
  add_executable(scfa_fontfuzz EXCLUDE_FROM_ALL ${PROJECT_SOURCE_DIR}/tools/fontfuzz/FontFuzz.cpp
    ${PROJECT_SOURCE_DIR}/src/moho/render/font/MsdfFontCheck.cpp
    ${PROJECT_SOURCE_DIR}/src/moho/render/font/MsdfFontCook.cpp)
  target_include_directories(scfa_fontfuzz PRIVATE ${PROJECT_SOURCE_DIR}/src)
  target_link_libraries(scfa_fontfuzz PRIVATE scfa_freetype scfa_msdfgen scfa_zstd)
  if(SCFA_FONTFUZZ_SANITIZE)
    foreach(_target scfa_fontfuzz scfa_freetype scfa_msdfgen)
      target_compile_options(${_target} PRIVATE -fsanitize=address -fno-omit-frame-pointer -g)
    endforeach()
    target_link_options(scfa_fontfuzz PRIVATE -fsanitize=address)
  endif()
endfunction()
