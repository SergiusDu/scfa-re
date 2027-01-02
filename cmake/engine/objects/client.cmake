include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The game client's own objects on Linux, macOS and Android: the engine's files that the simulation leaves out
# (src/sim_sources.cmake: _scfa_client_only_patterns and not _scfa_sim_patterns), compiled with the simulation's settings,
# minus the backends that only Windows has: Direct3D 9 to 12, DXGI and Effects 11. Vulkan draws here.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../archive.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../deps/dxc/build.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../deps/fsr3/shaders-as-a-header.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/event-table-options.cmake")

# Sets <out> to the object libraries of the game, for its program and for the archive of the tests. The simulation's first:
# static initializers run in the order of the link, and the client's register factories for the simulation's reflected types
# (SBatchTextureDataFactory.cpp looks up SBatchTextureData, whose type info scfa_sim registers). The simulation's never need
# the client's, as headless links scfa_sim alone.
function(scfa_client_engine out)
  set(${out} scfa_sim scfa_client_objs scfa_client_dxc scfa_client_imaging PARENT_SCOPE)
endfunction()

# Sets <out> to the client's files.
function(_scfa_client_files out)
  include("${PROJECT_SOURCE_DIR}/src/sources.cmake")
  scfa_read_engine_sources(SCFA_ENGINE_SOURCES)
  include("${PROJECT_SOURCE_DIR}/src/sim_sources.cmake")
  scfa_simulation_source_patterns(_scfa_client_only_patterns _scfa_sim_patterns)
  set(_scfa_client_windows_only
    "^scfa/gal/backends/(d3d9|d3d10|d3d11|d3d12|dxgi)/"
    "/FX11/"
    "^scfa/gal/(DxgiAdapterInfo|D3DErrorToWideString)\\.cpp$"
    "^moho/movie/sfd/DirectSoundMovieSink\\.cpp$"
    # The Win32 crash dialog; scfa/core/diagnostics/posix/DiagnosticsPosix.cpp has the POSIX one.
    "^scfa/core/diagnostics/CrashReportDialog\\.cpp$"
    # The Windows half of the SDL3 window layer; platform/posix/WindowSdlPosix.cpp is this one.
    "^platform/windows/"
    # scfa_sim compiles its own copy (simulation.cmake).
    "^scfa/gal/MatrixPortable\\.cpp$"
    # The Windows entry point (src/platform/posix/ClientMainPosix.cpp takes its place, issue #256).
    # WinApp (the main loop), the app windows, the main frame, the viewports, CScApp and the
    # developer windows build over the application shell (src/platform/shell) and the POSIX
    # <windows.h>.
    "^moho/app/WinMain\\.cpp$")

  # Portable files in the Windows backends' folders that the Vulkan backend shares: the DXGI format
  # tables, the Direct3D 11 vertex layouts (D3D11_INPUT_ELEMENT_DESC from the POSIX <d3d11.h>) and
  # the effect-source translator (FX to modern HLSL, plain text work), the abstract base classes'
  # out-of-line members, and the vertex formatters Direct3D 10 to 12 and Vulkan share.
  set(_scfa_client_shared_backend_files
    "^scfa/gal/backends/dxgi/DxgiFormats\\.cpp$"
    "^scfa/gal/backends/d3d11/(D3D11VertexLayouts|EffectSourceD3D11)\\.cpp$"
    "^scfa/gal/backends/d3d9/D3D9BaseClasses\\.cpp$"
    "^scfa/gal/backends/d3d10/(Float16)?HardwareVertexFormatterD3D10\\.cpp$")
  list(APPEND _scfa_client_windows_only
    # The Direct3D 9 state manager's caches.
    "^scfa/gal/StateCache\\.cpp$"
    # The loads through d3dx11_43.dll, which only Windows has.
    "^scfa/gal/backends/common/D3dx11Texture\\.cpp$"
    # Built in scfa_client_imaging below, with DirectX-Headers' Win32 adapter.
    "^scfa/gal/backends/common/ImageCodecDirectXTex\\.cpp$")

  set(_scfa_client_files "")
  foreach(_src IN LISTS SCFA_ENGINE_SOURCES)
    set(_client FALSE)
    foreach(_pattern IN LISTS _scfa_client_only_patterns)
      if(_src MATCHES "${_pattern}")
        set(_client TRUE)
        break()
      endif()
    endforeach()
    if(_client)
      foreach(_pattern IN LISTS _scfa_sim_patterns _scfa_client_windows_only)
        if(_src MATCHES "${_pattern}")
          set(_client FALSE)
          break()
        endif()
      endforeach()
      foreach(_pattern IN LISTS _scfa_client_shared_backend_files)
        if(_src MATCHES "${_pattern}")
          set(_client TRUE)
          break()
        endif()
      endforeach()
    endif()
    if(_client)
      if(IS_ABSOLUTE "${_src}")
        list(APPEND _scfa_client_files "${_src}")
      else()
        list(APPEND _scfa_client_files "${PROJECT_SOURCE_DIR}/src/${_src}")
      endif()
    endif()
  endforeach()
  if(NOT _scfa_client_files)
    scfa_fault(option-effect FOUND "the POSIX client source selection found no engine files"
      NEEDED "the client sources retained by the shared simulation and client patterns"
      NEXT "Check scfa_simulation_source_patterns in src/sim_sources.cmake and the client filters in this file")
  endif()
  list(LENGTH _scfa_client_files _scfa_client_count)
  message(STATUS "scfa_client: ${_scfa_client_count} client translation units")

  # The Win32 window, cursor and key-state calls the UI code makes (platform/posix/win32/windows.h).
  list(APPEND _scfa_client_files "${PROJECT_SOURCE_DIR}/src/platform/posix/Win32WindowPosix.cpp")
  # How busy the computer and this process are (platform/Processors.h, platform/ProcessUsage.h): the adapter of this
  # system alone. Android has the Linux kernel, so the same one. Windows has its own in src/sources.cmake.
  if(APPLE)
    set(_scfa_usage_files macos/ProcessorsMacos.cpp)
  else()
    set(_scfa_usage_files linux/ProcessorsLinux.cpp)
  endif()
  list(TRANSFORM _scfa_usage_files PREPEND "${PROJECT_SOURCE_DIR}/src/platform/")
  list(APPEND _scfa_client_files ${_scfa_usage_files})
  # What each system gives a game while a match runs (src/platform/speed/Speed.h).
  if(SCFA_PLATFORM_MACOS)
    set(speed_files macos/SpeedMacos.cpp)
  elseif(SCFA_PLATFORM_ANDROID)
    set(speed_files android/SpeedAndroid.cpp)
  else()
    set(speed_files linux/SpeedLinux.cpp linux/SystemBus.cpp linux/DrmConnectors.cpp) # the last: what a screen says of itself
  endif()
  list(TRANSFORM speed_files PREPEND "${PROJECT_SOURCE_DIR}/src/platform/")
  list(APPEND _scfa_client_files ${speed_files})
  # The XACT engine on FAudio's FACT (issue #258).
  list(APPEND _scfa_client_files "${PROJECT_SOURCE_DIR}/src/platform/fact/XactOverFact.cpp")
  # The POSIX half of the SDL3 window layer (src/platform/sdl, platform/Window.h, issues #256 and #407);
  # the shell and the shared half come with the engine's sources.
  list(APPEND _scfa_client_files "${PROJECT_SOURCE_DIR}/src/platform/posix/WindowSdlPosix.cpp")
  # Movie sound on an SDL3 audio stream (moho::sfd::AudioSink; DirectSoundMovieSink.cpp on Windows).
  list(APPEND _scfa_client_files "${PROJECT_SOURCE_DIR}/src/platform/posix/SdlMovieSink.cpp")
  # CD3DFont's GDI text calls on FreeType.
  list(APPEND _scfa_client_files "${PROJECT_SOURCE_DIR}/src/platform/posix/GdiOverFreeType.cpp")
  set(${out} "${_scfa_client_files}" PARENT_SCOPE)
endfunction()

# DXC's Linux headers bring their own Win32 types, which clash with the POSIX <windows.h> the
# client's files are compiled with (platform/PosixCompat.h), so the one file that includes them is
# built on its own, without scfa_sim_settings. libdxcompiler.so is loaded at run time.
function(_scfa_add_client_dxc)
  scfa_target(scfa_client_dxc KIND OBJECT FOR "DXC's Linux glue apart from the client's files, as their Win32 types clash"
    SOURCES "${PROJECT_SOURCE_DIR}/src/platform/posix/dxc/DxcGlue.cpp")
  scfa_dxc_headers(_scfa_dxc_include)
  target_include_directories(scfa_client_dxc PRIVATE "${PROJECT_SOURCE_DIR}/src")
  target_include_directories(scfa_client_dxc SYSTEM PRIVATE "${_scfa_dxc_include}")
  scfa_target_takes(scfa_client_dxc PRIVATE compile threads platform-header)
  scfa_ours(scfa_client_dxc)
endfunction()

# The engine's side of DirectXTex (cmake/deps/directxtex), which brings DirectX-Headers' Win32 adapter, which can't meet the
# POSIX <windows.h>; and stb, which reads and writes PNG, BMP and JPG in WIC's place. Built apart.

function(_scfa_add_client_imaging)
  scfa_target(scfa_client_imaging KIND OBJECT FOR "the engine's side of DirectXTex, built apart from the POSIX windows.h"
    SOURCES "${PROJECT_SOURCE_DIR}/src/scfa/gal/backends/common/ImageCodecDirectXTex.cpp"
      "${PROJECT_SOURCE_DIR}/src/platform/posix/imaging/StbImage.cpp")
  target_include_directories(scfa_client_imaging PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/posix/winadapter"
    "${PROJECT_SOURCE_DIR}/src")
  # A pinned header-only library: its own warnings (sprintf, deprecated on macOS) stay out of the log.
  target_include_directories(scfa_client_imaging SYSTEM PRIVATE "${SCFA_DEPENDENCIES_DIR}/stb")
  target_link_libraries(scfa_client_imaging PUBLIC scfa_directxtex_linux)
  scfa_target_takes(scfa_client_imaging PRIVATE compile threads platform-header)
  scfa_ours(scfa_client_imaging)
endfunction()

# Cmd+Q or a logout on macOS (https://github.com/Draiget/scfa-re/issues/881). On its own, as Apple's BOOL is another type
# than that of the POSIX <windows.h>.
function(_scfa_add_mac_quit)
  scfa_target(scfa_mac_quit KIND STATIC FOR "tells the player's quit from a logout, and what a screen shows and how fast"
    SOURCES "${PROJECT_SOURCE_DIR}/src/platform/macos/DisplayFacts.cpp" "${PROJECT_SOURCE_DIR}/src/platform/macos/Quit.cpp"
      "${PROJECT_SOURCE_DIR}/src/platform/macos/RefreshRate.cpp" "${PROJECT_SOURCE_DIR}/src/scfa/view/DisplayKind.cpp")
  target_include_directories(scfa_mac_quit PRIVATE "${PROJECT_SOURCE_DIR}/src")
  target_link_libraries(scfa_mac_quit PRIVATE scfa_codegen)
  target_link_libraries(scfa_mac_quit PUBLIC "$<LINK_LIBRARY:FRAMEWORK,AppKit,CoreGraphics,CoreServices,Foundation>" objc)
  scfa_ours(scfa_mac_quit)
endfunction()

# The object libraries scfa_client_objs, scfa_client_dxc and scfa_client_imaging, and scfa_client_whole for the tests.
function(scfa_add_client_objects)
  _scfa_client_files(files)
  _scfa_add_client_dxc()
  _scfa_add_client_imaging()
  scfa_target(scfa_client_objs KIND OBJECT FOR "the client's objects" SOURCES ${files})
  if(SCFA_PLATFORM_MACOS)
    _scfa_add_mac_quit()
    target_link_libraries(scfa_client_objs PUBLIC scfa_mac_quit)
  endif()
  scfa_set_event_table_options(scfa_client_objs)
  add_dependencies(scfa_client_objs scfa_client_dxc scfa_client_imaging scfa_ffmpeg_build)
  # The in-game launcher's FAF sign-in and lobby (moho/app/OnlineLauncher.cpp).
  target_link_libraries(scfa_client_objs PUBLIC scfa_online scfa_update scfa_scripted_mouse_source)
  target_link_libraries(scfa_client_objs PUBLIC scfa_sim_settings scfa_zlib scfa_monocypher scfa_zstd
    FAudio-static SDL3::SDL3-static scfa_imgui_sdl  # FAudio names its static target FAudio-static, with no alias
    scfa_freetype scfa_msdfgen scfa_lunasvg scfa_meshoptimizer scfa_ffmpeg scfa_netlink)
  scfa_add_fsr3_shaders() # the shaders of ren_Upscaler (src/scfa/gal/upscale/Fsr3Sources.cpp)
  target_link_libraries(scfa_client_objs PRIVATE scfa_fsr3_shaders)
  target_include_directories(scfa_client_objs PUBLIC "${PROJECT_SOURCE_DIR}/src/platform/fact/include") # <xact3.h>
  target_include_directories(scfa_client_objs PRIVATE
    "${SCFA_DEPENDENCIES_DIR}/vulkan/include"
    "${SCFA_DEPENDENCIES_DIR}/DirectX-Headers/include/directx")
  if(SCFA_PLATFORM_ANDROID) # the activity's surface, an ANativeWindow (scfa/gal/backends/vulkan/VulkanSurface.cpp)
    target_link_libraries(scfa_client_objs PUBLIC android)
  endif()
  scfa_precompile(scfa_client_objs) # after the options of single sources, which take no part in it
  scfa_client_engine(engine)
  scfa_engine_archive(scfa_client_whole OF ${engine} FOR "the tests that take the engine with the game's client")
endfunction()
