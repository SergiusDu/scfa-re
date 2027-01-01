include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The whole engine as Windows builds it, scfa_engine: every file compiled once into one object library, for the game, the map
# editor, the tests and, without the files of the client, the simulation (whole-engine-cut-to-simulation.cmake).
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/target.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../deps/directx-sdk/headers-of-xact-and-d3dx11.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../options/named-options.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../build-info.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../links/system-libraries-on-windows.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../precompiled-headers.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/launcher-link-of-test-builds.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/single-source-options-on-windows.cmake")

# Sets <out> to the options that each file of the engine is compiled with, in the game and in a program of the simulation.
function(scfa_whole_engine_options out)
  scfa_options_for(options compile own ours)
  scfa_directx_sdk_headers_last(directx_sdk)
  set(${out} ${options} "${directx_sdk}" PARENT_SCOPE)
endfunction()

# The target scfa_engine, for the folder src/ alone: its files are named from there. Their order is the one in which the
# program links them, so the one in which their static initializers run: src/sources.cmake, then what server mode adds.
function(scfa_add_whole_engine)
  include("${PROJECT_SOURCE_DIR}/src/sources.cmake")
  scfa_read_engine_sources(SCFA_ENGINE_SOURCES)
  scfa_apply_external_launch_link()
  scfa_target(scfa_engine KIND OBJECT FOR "every file of the engine, compiled once for all programs that hold it"
    SOURCES ${SCFA_ENGINE_SOURCES})
  scfa_build_info(scfa_engine ${SCFA_TARGET_ARCH}) # the git commit for scfa/core/diagnostics/BuildInfo.cpp
  if(SCFA_SERVER_MODE)
    # The client half of a game on a server (docs/reference/SWITCHES.md). Without `/connectserver` on the command line the
    # client is the lockstep client that it is with the option off.
    include("${PROJECT_SOURCE_DIR}/src/remote/sources.cmake")
    scfa_read_remote_sources()
    target_sources(scfa_engine PRIVATE ${SCFA_REMOTE_SOURCES} ${SCFA_REMOTE_CLIENT_SOURCES})
    target_compile_definitions(scfa_engine PRIVATE SCFA_SERVER_MODE=1)
  endif()
  if(SCFA_TARGET_ARCH STREQUAL "x64") # the 64-bit half of legacy/math/X87Math.cpp
    target_sources(scfa_engine PRIVATE legacy/math/X87Math64.S)
  endif()

  target_compile_definitions(scfa_engine PUBLIC
    WIN32 _WINDOWS WIN32_LEAN_AND_MEAN
    LUAPLUS_LIB LUA_NUMBER=float
    _CRT_SECURE_NO_WARNINGS
    UNICODE _UNICODE)
  target_include_directories(scfa_engine PUBLIC "${PROJECT_SOURCE_DIR}/src" "${SCFA_DEPENDENCIES_DIR}/zlib")
  target_include_directories(scfa_engine PRIVATE $<TARGET_PROPERTY:FFmpeg::FFmpeg,INTERFACE_INCLUDE_DIRECTORIES>)
  scfa_whole_engine_options(options)
  target_compile_options(scfa_engine PUBLIC ${options})
  scfa_set_single_source_options(scfa_engine)
  scfa_precompile(scfa_engine)

  target_link_libraries(scfa_engine PUBLIC
    scfa_codegen
    SDL3::SDL3-static scfa_imgui_sdl scfa_scripted_mouse_source # the application shell (src/platform/shell), and Dear ImGui of the developer windows
    scfa_netlink # the game's own links to the other players (moho/net/NetlinkPeers.cpp)
    scfa_online # the in-game launcher's sign-in at FAF and its lobby (moho/app/OnlineLauncher.cpp)
    scfa_update # its updates and FAF's game files (moho/app/LauncherUpdates.cpp), shared with scfa-re-setup
    scfa_monocypher scfa_zstd # the signatures of the rejoin key (moho/net/RejoinKey.cpp), and its packed save
    scfa_freetype scfa_msdfgen scfa_lunasvg scfa_directxtex # text (moho/render/font) and textures
    scfa_meshoptimizer) # coarser triangle lists of models (moho/mesh/MeshAutoLod.cpp)
  scfa_link_windows_libraries(scfa_engine)
endfunction()
