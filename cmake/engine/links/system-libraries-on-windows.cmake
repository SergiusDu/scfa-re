include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The libraries of Windows and DirectX that each program with the engine's objects links: names of functions that Windows
# itself has, from the system layer. The C and C++ libraries come from the toolchain file, which is their one place.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../options/named-options.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/address-space-on-windows.cmake")

# Gives them to <engine>, the whole engine.
function(scfa_link_windows_libraries engine)
  target_link_libraries(${engine} PUBLIC
    $<LINK_ONLY:FFmpeg::FFmpeg>
    ws2_32 d3d9 d3dx9_43 d3d10 d3d11 d3dcompiler dxgi dxguid dsound
    dbghelp winmm version comctl32 shlwapi faultrep
    scfa_zlib)
  if(SCFA_ENABLE_TRACY)
    target_link_libraries(${engine} PUBLIC TracyClient)
  endif()
  scfa_choose_address_space(${engine} INTERFACE)
endfunction()

# Gives <simulation> those of them that it needs without the client: no Direct3D, D3DX, XACT, DirectSound or FFmpeg.
function(scfa_link_windows_libraries_of_simulation simulation)
  target_link_libraries(${simulation} INTERFACE
    ws2_32 dbghelp winmm version shlwapi faultrep
    scfa_zlib)
endfunction()
