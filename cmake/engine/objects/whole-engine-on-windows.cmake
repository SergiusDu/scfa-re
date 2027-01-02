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
include("${CMAKE_CURRENT_LIST_DIR}/../../deps/fsr3/shaders-as-a-header.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../options/named-options.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../build-info.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../links/system-libraries-on-windows.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../precompiled-headers.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../x87-codegen.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/launcher-link-of-test-builds.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/single-source-options-on-windows.cmake")

# Sets <out> to the options that each file of the engine is compiled with, in the game and in a program of the simulation.
function(scfa_whole_engine_options out)
  scfa_options_for(options compile own ours)
  scfa_directx_sdk_headers_last(directx_sdk)
  set(${out} ${options} "${directx_sdk}" PARENT_SCOPE)
endfunction()

# The x87 math of the 64-bit engine. On x64: the half of legacy/math/X87Math.cpp that the unit runs, and, for sim_FmaMath and
# sim_SseBoxRadius, the software beside it, as cmake/engine/x87.cmake has it on the other systems. X87Math.cpp takes its fast
# paths where the processor has a fused multiply-add, and its four box axes at once everywhere. ARM64 has no such unit, so
# there the software computes, as on a Mac, with the options of its own. The files include what they need themselves, in an
# order that X87SoftFma.cpp depends on.
function(_scfa_add_x87_of_64_bit)
  scfa_x87_soft_sources(software)
  if(SCFA_ARCH_X64)
    target_sources(scfa_engine PRIVATE legacy/math/X87Math64.S ${software})
    target_compile_definitions(scfa_engine PUBLIC SCFA_X87_KERNELS=1)
  else()
    target_sources(scfa_engine PRIVATE ${software} platform/windows/CompilerRuntimeArm64.cpp)
    target_compile_definitions(scfa_engine PUBLIC SCFA_SOFT_X87=1)
    scfa_x87_codegen_options()
  endif()
  set_property(SOURCE ${software} PROPERTY SKIP_PRECOMPILE_HEADERS ON)
endfunction()

# Sound on ARM64: XACT comes with the DirectX runtime for x86 and x64 alone, so it is FAudio over SDL, as on the other systems
# (cmake/engine/objects/client.cmake).
function(_scfa_add_sound_of_arm64)
  target_sources(scfa_engine PRIVATE platform/fact/XactOverFact.cpp)
  target_include_directories(scfa_engine PUBLIC "${PROJECT_SOURCE_DIR}/src/platform/fact/include") # <xact3.h>
  target_link_libraries(scfa_engine PUBLIC FAudio-static)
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
  if(SCFA_ARCH_64BIT)
    _scfa_add_x87_of_64_bit()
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
  if(SCFA_ARCH_ARM64)
    _scfa_add_sound_of_arm64()
  endif()

  target_link_libraries(scfa_engine PUBLIC
    scfa_codegen
    SDL3::SDL3-static scfa_imgui_sdl scfa_scripted_mouse_source # the application shell (src/platform/shell), and Dear ImGui of the developer windows
    scfa_netlink # the game's own links to the other players (moho/net/NetlinkPeers.cpp)
    scfa_online # the in-game launcher's sign-in at FAF and its lobby (moho/app/OnlineLauncher.cpp)
    scfa_update # its updates and FAF's game files (moho/app/LauncherUpdates.cpp), shared with scfa-re-setup
    scfa_monocypher scfa_zstd # the signatures of the rejoin key (moho/net/RejoinKey.cpp), and its packed save
    scfa_freetype scfa_msdfgen scfa_lunasvg scfa_directxtex # text (moho/render/font) and textures
    scfa_meshoptimizer) # coarser triangle lists of models (moho/mesh/MeshAutoLod.cpp)
  scfa_add_fsr3_shaders() # the shaders of ren_Upscaler (scfa/gal/upscale/Fsr3Sources.cpp)
  target_link_libraries(scfa_engine PRIVATE scfa_fsr3_shaders)
  scfa_link_windows_libraries(scfa_engine)
endfunction()
