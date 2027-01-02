include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The libraries of the build for Linux, macOS and Android: which ones it fetches, and their targets.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/dxc/build.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/ffmpeg/configured.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/moltenvk/beside.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/sdl3/with-audio.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/directxtex/portable.cmake")

# Fetches what the programs that were asked for need (cmake/deps/dependencies.cmake).
function(_scfa_fetch_for_posix)
  option(SCFA_FETCH_DEPENDENCIES "Fetch and patch dependencies/ at configure time" ON)
  if(NOT SCFA_FETCH_DEPENDENCIES)
    return()
  endif()
  # usrsctp and plog are only read by libdatachannel, dxc-spirv-* and dxc-directx-headers by DXC.
  set(SCFA_DEPENDENCIES_ONLY zlib monocypher zstd googletest mbedtls libplum xz)
  if(SCFA_POSIX_CLIENT)
    # DirectX-Headers: the DXGI format numbers that the Vulkan backend and the texture code use. FAudio: XACT and X3DAudio
    # (issue #258). vulkan: a submodule, the headers that the renderer compiles against.
    list(APPEND SCFA_DEPENDENCIES_ONLY DirectX-Headers SDL3 FAudio DirectXTex DirectXMath stb freetype msdfgen lunasvg
      meshoptimizer libjuice libdatachannel usrsctp plog imgui vulkan ffmpeg exo2)
    # Microsoft ships its shader compiler for Linux on x86-64 alone: for every other system here it is built from its source.
    if(SCFA_PLATFORM_LINUX AND NOT SCFA_PLATFORM_ANDROID AND SCFA_ARCH_X64)
      list(APPEND SCFA_DEPENDENCIES_ONLY dxc-linux)
    else()
      list(APPEND SCFA_DEPENDENCIES_ONLY dxc-source dxc-spirv-headers dxc-spirv-tools dxc-directx-headers)
    endif()
    if(SCFA_PLATFORM_MACOS) # Vulkan over Metal
      list(APPEND SCFA_DEPENDENCIES_ONLY MoltenVK)
    elseif(SCFA_PLATFORM_ANDROID) # the setup page's import of Forged Alliance's files from an archive (scfa_import)
      list(APPEND SCFA_DEPENDENCIES_ONLY libarchive)
    endif()
  elseif(SCFA_HEADLESS_LIVE)
    list(APPEND SCFA_DEPENDENCIES_ONLY libjuice libdatachannel usrsctp plog)
  endif()
  include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/dependencies.cmake")
endfunction()

function(scfa_add_libraries_of_posix)
  _scfa_fetch_for_posix()
  add_subdirectory("${PROJECT_SOURCE_DIR}/cmake/deps/zlib" "${PROJECT_BINARY_DIR}/deps/zlib")
  add_subdirectory("${PROJECT_SOURCE_DIR}/cmake/deps/monocypher" "${PROJECT_BINARY_DIR}/deps/monocypher")
  add_subdirectory("${PROJECT_SOURCE_DIR}/cmake/deps/zstd" "${PROJECT_BINARY_DIR}/deps/zstd")
  add_subdirectory("${PROJECT_SOURCE_DIR}/cmake/deps/googletest" "${PROJECT_BINARY_DIR}/deps/googletest")
  if(SCFA_POSIX_CLIENT)
    scfa_add_sdl_with_audio()
    # freetype: the glyphs (scfa/gal/freetype), against which imgui builds. msdfgen: signed-distance-field glyphs, on
    # freetype. lunasvg: the pictures of the interface that data/scfa ships as SVG.
    add_subdirectory("${PROJECT_SOURCE_DIR}/cmake/deps/imgui" "${PROJECT_BINARY_DIR}/deps/imgui")
    add_subdirectory("${PROJECT_SOURCE_DIR}/cmake/deps/freetype" "${PROJECT_BINARY_DIR}/deps/freetype")
    add_subdirectory("${PROJECT_SOURCE_DIR}/cmake/deps/msdfgen" "${PROJECT_BINARY_DIR}/deps/msdfgen")
    add_subdirectory("${PROJECT_SOURCE_DIR}/cmake/deps/lunasvg" "${PROJECT_BINARY_DIR}/deps/lunasvg")
    add_subdirectory("${PROJECT_SOURCE_DIR}/cmake/deps/meshoptimizer" "${PROJECT_BINARY_DIR}/deps/meshoptimizer")
    scfa_add_directxtex_portable()
    scfa_add_ffmpeg()
    scfa_add_dxc()
    scfa_add_moltenvk()
  endif()
  if(SCFA_POSIX_CLIENT OR SCFA_HEADLESS_LIVE)
    add_subdirectory("${PROJECT_SOURCE_DIR}/cmake/deps/libjuice" "${PROJECT_BINARY_DIR}/deps/libjuice")
    add_subdirectory("${PROJECT_SOURCE_DIR}/cmake/deps/libdatachannel" "${PROJECT_BINARY_DIR}/deps/libdatachannel")
  endif()
  # Without its download (SCFA_FETCH_DEPENDENCIES=OFF, or no network) a build without the client leaves out what needs it;
  # the client links it, so there its folder stops with what to fetch.
  if(NOT TARGET scfa_mbedtls AND (SCFA_POSIX_CLIENT OR EXISTS "${SCFA_DEPENDENCIES_DIR}/mbedtls/library/ssl_tls.c"))
    add_subdirectory("${PROJECT_SOURCE_DIR}/cmake/deps/mbedtls" "${PROJECT_BINARY_DIR}/deps/mbedtls" EXCLUDE_FROM_ALL)
  endif()
endfunction()
