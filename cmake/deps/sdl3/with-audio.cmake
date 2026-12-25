include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# SDL3 for the window, the input and the sound, and FAudio on it for XACT and X3DAudio (issue #258): both static, as Linux,
# macOS and Android link them. Windows takes SDL3 without its audio: CMakeLists.txt here.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../library-folder.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cache/known-checks.cmake")

function(scfa_add_sdl_with_audio)
  # SDL3, static. Its X11, Wayland, audio and input backends load their system libraries at run time.
  set(SDL_SHARED OFF CACHE BOOL "" FORCE)
  set(SDL_STATIC ON CACHE BOOL "" FORCE)
  set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
  set(SDL_TESTS OFF CACHE BOOL "" FORCE)
  set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
  set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
  if(SCFA_PLATFORM_MACOS)
    enable_language(OBJC) # SDL3 does the same, but the compiler of its checks has to be known before
  endif()
  scfa_load_checks("${SCFA_DEPENDENCIES_DIR}/SDL3")
  scfa_add_library_folder("${SCFA_DEPENDENCIES_DIR}/SDL3" "${PROJECT_BINARY_DIR}/deps/SDL3" EXCLUDE_FROM_ALL SYSTEM)
  scfa_keep_checks("${SCFA_DEPENDENCIES_DIR}/SDL3")
  # FAudio, static, over that SDL3 (its CMakeLists takes SDL3_INCLUDE_DIRS and SDL3_LIBRARIES).
  set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
  set(SDL3_INCLUDE_DIRS "${SCFA_DEPENDENCIES_DIR}/SDL3/include")
  set(SDL3_LIBRARIES SDL3-static)
  scfa_add_library_folder("${SCFA_DEPENDENCIES_DIR}/FAudio" "${PROJECT_BINARY_DIR}/deps/FAudio" EXCLUDE_FROM_ALL SYSTEM)
  # FAudio is a pinned dependency: warnings from its own sources stay out of the build log, as FFmpeg's do.
  target_compile_options(FAudio-static PRIVATE -w)
endfunction()
