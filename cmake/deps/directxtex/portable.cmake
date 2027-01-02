include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# DirectXTex's code for the processor alone, as Windows builds it (CMakeLists.txt here) without its WIC codec, on DirectXMath
# and DirectX-Headers, with empty SAL annotations (src/platform/posix/sal).
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

function(scfa_add_directxtex_portable)
  set(_scfa_dxtex "${SCFA_DEPENDENCIES_DIR}/DirectXTex/DirectXTex")
  set(_scfa_dx_headers "${SCFA_DEPENDENCIES_DIR}/DirectX-Headers/include")
  set(_scfa_imaging_includes
    "${PROJECT_SOURCE_DIR}/src/platform/posix/sal"
    "${_scfa_dxtex}"
    "${SCFA_DEPENDENCIES_DIR}/DirectXMath/Inc"
    "${_scfa_dx_headers}"
    "${_scfa_dx_headers}/directx"
    "${_scfa_dx_headers}/wsl/stubs")
  scfa_target(scfa_directxtex_linux KIND STATIC FOR "DirectXTex's code for the processor alone, without its WIC codec"
    SOURCES "${_scfa_dxtex}/BC.cpp"
    "${_scfa_dxtex}/BC4BC5.cpp"
    "${_scfa_dxtex}/BC6HBC7.cpp"
    "${_scfa_dxtex}/DirectXTexCompress.cpp"
    "${_scfa_dxtex}/DirectXTexConvert.cpp"
    "${_scfa_dxtex}/DirectXTexDDS.cpp"
    # DirectXTexFlipRotate.cpp is WIC's, Windows only in DirectXTex's own build; the engine doesn't use it.
    "${_scfa_dxtex}/DirectXTexHDR.cpp"
    "${_scfa_dxtex}/DirectXTexImage.cpp"
    "${_scfa_dxtex}/DirectXTexMipmaps.cpp"
    "${_scfa_dxtex}/DirectXTexMisc.cpp"
    "${_scfa_dxtex}/DirectXTexNormalMaps.cpp"
    "${_scfa_dxtex}/DirectXTexPMAlpha.cpp"
    "${_scfa_dxtex}/DirectXTexResize.cpp"
    "${_scfa_dxtex}/DirectXTexTGA.cpp"
    "${_scfa_dxtex}/DirectXTexUtil.cpp")
  target_include_directories(scfa_directxtex_linux SYSTEM PUBLIC ${_scfa_imaging_includes})
  # The platform macros for src/platform/posix/sal/sal.h, which DirectXTex reads.
  target_compile_options(scfa_directxtex_linux PRIVATE -w -pthread "SHELL:-include \"${PROJECT_SOURCE_DIR}/src/platform/PlatformDefines.h\"")
  if(SCFA_PLATFORM_ANDROID AND SCFA_ANDROID_API_LEVEL LESS 28) # bionic declares aligned_alloc from API level 28 only
    target_compile_options(scfa_directxtex_linux PRIVATE "SHELL:-include \"${PROJECT_SOURCE_DIR}/src/platform/posix/AlignedAllocPolyfill.h\"")
  endif()
endfunction()
