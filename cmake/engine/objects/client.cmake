include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The game client's own objects on Linux, macOS and Android: the engine's files that the simulation leaves out
# (src/sim_sources.cmake: _scfa_client_only_patterns and not _scfa_sim_patterns), compiled with the simulation's settings,
# minus the backends that only Windows has: Direct3D 9 to 12, DXGI and Effects 11. Vulkan draws here.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/disk.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../archive.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../deps/dxc/build.cmake")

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
  include("${PROJECT_SOURCE_DIR}/src/sim_sources.cmake")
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
    # <Windows.h>.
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
  list(LENGTH _scfa_client_files _scfa_client_count)
  message(STATUS "scfa_client: ${_scfa_client_count} client translation units")

  # Lowercase spellings of POSIX stand-in headers the client includes (the file system is
  # case-sensitive here, and a Windows checkout can't hold both spellings), as cmake/engine/objects/simulation.cmake writes
  # <windows.h>.
  scfa_write("${PROJECT_BINARY_DIR}/win32-alias/shlobj.h" CONTENT "#pragma once\n#include <ShlObj.h>\n"
    WHY "sources write the name in small letters, and the file system tells them apart")

  # The Win32 window, cursor and key-state calls the UI code makes (platform/posix/win32/Windows.h).
  list(APPEND _scfa_client_files "${PROJECT_SOURCE_DIR}/src/platform/posix/Win32WindowPosix.cpp")
  # How busy the computer and this process are (platform/Processors.h, platform/ProcessUsage.h): the adapter of this
  # system alone. Android has the Linux kernel, so the same one. Windows has its own in src/sources.cmake.
  if(APPLE)
    set(_scfa_usage_files macos/ProcessorsMacos.cpp macos/ProcessUsageMacos.cpp)
  else()
    set(_scfa_usage_files linux/ProcessorsLinux.cpp linux/ProcessUsageLinux.cpp)
  endif()
  list(TRANSFORM _scfa_usage_files PREPEND "${PROJECT_SOURCE_DIR}/src/platform/")
  list(APPEND _scfa_client_files ${_scfa_usage_files})
  # The XACT engine on FAudio's FACT (issue #258).
  list(APPEND _scfa_client_files "${PROJECT_SOURCE_DIR}/src/platform/posix/XactOverFact.cpp")
  # The POSIX half of the SDL3 window layer (src/platform/sdl, platform/Window.h, issues #256 and #407);
  # the shell and the shared half come with the engine's sources.
  list(APPEND _scfa_client_files "${PROJECT_SOURCE_DIR}/src/platform/posix/WindowSdlPosix.cpp")
  # Movie sound on an SDL3 audio stream (moho::sfd::AudioSink; DirectSoundMovieSink.cpp on Windows).
  list(APPEND _scfa_client_files "${PROJECT_SOURCE_DIR}/src/platform/posix/SdlMovieSink.cpp")
  # CD3DFont's GDI text calls on FreeType.
  list(APPEND _scfa_client_files "${PROJECT_SOURCE_DIR}/src/platform/posix/GdiOverFreeType.cpp")
  set(${out} "${_scfa_client_files}" PARENT_SCOPE)
endfunction()

# DXC's Linux headers bring their own Win32 types, which clash with the POSIX <Windows.h> the
# client's files are compiled with (platform/PosixCompat.h), so the one file that includes them is
# built on its own, without scfa_sim_settings. libdxcompiler.so is loaded at run time.
function(_scfa_add_client_dxc)
  add_library(scfa_client_dxc OBJECT "${PROJECT_SOURCE_DIR}/src/platform/posix/dxc/DxcGlue.cpp")
  scfa_dxc_headers(_scfa_dxc_include)
  target_include_directories(scfa_client_dxc PRIVATE "${PROJECT_SOURCE_DIR}/src")
  target_include_directories(scfa_client_dxc SYSTEM PRIVATE "${_scfa_dxc_include}")
  scfa_target_takes(scfa_client_dxc PRIVATE compile threads platform-header)
  scfa_ours(scfa_client_dxc)
endfunction()

# The engine's side of DirectXTex (cmake/deps/directxtex), which brings DirectX-Headers' Win32 adapter, which can't meet the
# POSIX <Windows.h>; and stb, which reads and writes PNG, BMP and JPG in WIC's place. Built apart.

function(_scfa_add_client_imaging)
  add_library(scfa_client_imaging OBJECT
    "${PROJECT_SOURCE_DIR}/src/scfa/gal/backends/common/ImageCodecDirectXTex.cpp"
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
# than that of the POSIX <Windows.h>.
function(_scfa_add_mac_quit)
  scfa_target(scfa_mac_quit KIND STATIC FOR "tells the player's quit from a logout, and the rate that a screen runs at"
    SOURCES "${PROJECT_SOURCE_DIR}/src/platform/macos/Quit.cpp" "${PROJECT_SOURCE_DIR}/src/platform/macos/RefreshRate.cpp")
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
  add_library(scfa_client_objs OBJECT ${files})
  if(SCFA_PLATFORM_MACOS)
    _scfa_add_mac_quit()
    target_link_libraries(scfa_client_objs PUBLIC scfa_mac_quit)
  endif()
  scfa_disk_ignores_case(ignored)
  if(ignored) # <windows.h> finds the stand-in Windows.h
    # scfa/gal/backends/common/ImageCodec.h spells <windows.h> for scfa_client_imaging, where DirectX-Headers'
    # adapter is that lowercase file; here it meets platform/posix/win32/Windows.h. A build on a disk of the other kind,
    # as each one of Linux on GitHub, still turns a wrong spelling into an error.
    scfa_target_takes(scfa_client_objs PRIVATE compile include-case)
  endif()
  scfa_options_for(_scfa_options compile event-tables)
  foreach(_src IN LISTS SCFA_EVENT_TABLE_SOURCES)
    set_property(SOURCE "${PROJECT_SOURCE_DIR}/src/${_src}" TARGET_DIRECTORY scfa_client_objs
      APPEND PROPERTY COMPILE_OPTIONS ${_scfa_options})
  endforeach()
  add_dependencies(scfa_client_objs scfa_client_dxc scfa_client_imaging scfa_ffmpeg_build)
  # The in-game launcher's FAF sign-in and lobby (moho/app/OnlineLauncher.cpp).
  target_link_libraries(scfa_client_objs PUBLIC scfa_online scfa_update)
  target_link_libraries(scfa_client_objs PUBLIC scfa_sim_settings scfa_zlib scfa_monocypher scfa_zstd
    FAudio-static SDL3::SDL3-static scfa_imgui_sdl  # FAudio names its static target FAudio-static, with no alias
    scfa_freetype scfa_msdfgen scfa_lunasvg scfa_meshoptimizer scfa_ffmpeg scfa_netlink)
  target_include_directories(scfa_client_objs PRIVATE
    "${SCFA_DEPENDENCIES_DIR}/vulkan/include"
    "${SCFA_DEPENDENCIES_DIR}/DirectX-Headers/include/directx")
  if(SCFA_PLATFORM_ANDROID) # the activity's surface, an ANativeWindow (scfa/gal/backends/vulkan/VulkanSurface.cpp)
    target_link_libraries(scfa_client_objs PUBLIC android)
  endif()
  scfa_client_engine(engine)
  scfa_engine_archive(scfa_client_whole OF ${engine} FOR "the tests that take the engine with the game's client")
endfunction()
