include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The game with its picture on Linux, macOS and Android: scfa_client, and what lies beside it when it runs.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../assets/lua-archive.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../assets/ui-textures.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../deps/dxc/build.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../engine/gates/nan-sign.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/macos-client.cmake")

# The setup page's import of Forged Alliance's files from a zip, rar, 7z or tar (src/update/FaArchiveAndroid.cpp):
# libarchive with XZ Utils' decoders for 7z's LZMA, in a library of its own, libscfa_import.so, which the page loads
# without the game's. The app packs both, so building scfa_client builds it too (android-client.yml, the app's build).
function(_scfa_add_import)
  add_subdirectory("${PROJECT_SOURCE_DIR}/cmake/deps/xz" "${PROJECT_BINARY_DIR}/deps/xz" EXCLUDE_FROM_ALL)
  add_subdirectory("${PROJECT_SOURCE_DIR}/cmake/deps/libarchive" "${PROJECT_BINARY_DIR}/deps/libarchive" EXCLUDE_FROM_ALL)
  add_library(scfa_import SHARED EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/src/update/FaArchiveAndroid.cpp"
    "${PROJECT_SOURCE_DIR}/src/update/FaArchive.cpp" "${PROJECT_SOURCE_DIR}/src/update/Utf8Path.cpp")
  target_include_directories(scfa_import PRIVATE "${PROJECT_SOURCE_DIR}/src")
  target_link_libraries(scfa_import PRIVATE scfa_archive scfa_codegen)
  scfa_ours(scfa_import)
  # Only its Java entry point shows: its own copy of libc++, libarchive's and liblzma's names stay inside, where the
  # game's library, in the same process once a game starts, can't bind to them.
  set_target_properties(scfa_import PROPERTIES CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON)
  target_link_options(scfa_import PRIVATE -Wl,--exclude-libs,ALL)
  add_dependencies(scfa_client scfa_import)
endfunction()

# The client executable (issue #256): its entry point (src/platform/posix/ClientMainPosix.cpp,
# WinMain's place), the client objects and the simulation. Not built by default until it links;
# `--target scfa_client` lists what is still unresolved.
function(scfa_add_client)
  if(SCFA_PLATFORM_ANDROID)
    # On Android a shared library, libscfa_client.so: SDL's activity (org.libsdl.app.SDLActivity) loads it into the
    # app's process and calls its entry point, SDL_main, on a thread of its own.
    add_library(scfa_client SHARED EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/src/platform/posix/ClientMainPosix.cpp")
  else()
    add_executable(scfa_client EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/src/platform/posix/ClientMainPosix.cpp")
  endif()
  # The replay player, as the Windows game has it (src/CMakeLists.txt): the replay viewer starts this
  # program again with `/replaykeyframes` to prepare keyframes ahead, with no window
  # (moho/sim/ReplayTimeline.cpp). headless/sources.cmake without headless's own entry point.
  include("${PROJECT_SOURCE_DIR}/src/headless/sources.cmake")
  foreach(_src IN LISTS SCFA_HEADLESS_SOURCES)
    if(NOT _src STREQUAL "headless/HeadlessEntry.cpp")
      target_sources(scfa_client PRIVATE "${PROJECT_SOURCE_DIR}/src/${_src}")
    endif()
  endforeach()
  target_sources(scfa_client PRIVATE "${PROJECT_SOURCE_DIR}/src/headless/GameEntry.cpp")
  # The simulation's objects first: their static initializers run in link order, and the client's
  # register factories for the sim's reflected types (SBatchTextureDataFactory.cpp looks up
  # SBatchTextureData, whose type info scfa_sim registers). The sim's never need the client's, as
  # headless links scfa_sim alone. Each optimized link looks whether they do run in that order:
  # https://github.com/Draiget/scfa-re/blob/master/cmake/engine/start-order.cmake
  target_link_libraries(scfa_client PRIVATE scfa_sim scfa_client_objs scfa_client_dxc scfa_client_imaging scfa_directxtex_linux)
  scfa_check_nan_sign(scfa_client SHARED_WITH_DRAWING)
  # hypot and hypotf as glibc 2.34 has them, for every object and library of the client: a new library needs nothing.
  target_sources(scfa_client PRIVATE "${PROJECT_SOURCE_DIR}/src/platform/posix/GlibcHypot.cpp")
  scfa_check_start_order(scfa_client)
  scfa_check_memory_functions(scfa_client)

  # The engine's own Lua hooks and effects, which the engine mounts from the `scfa` folder next to
  # the executable at /scfa, replaced on every build as the Windows build does (src/CMakeLists.txt).
  add_custom_command(TARGET scfa_client POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${CMAKE_CURRENT_BINARY_DIR}/scfa"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/scfa"
            "${CMAKE_CURRENT_BINARY_DIR}/scfa"
    VERBATIM)
  # scfa-lua.nx2, FAF UI Lua that scfa-re ships until FAF releases it (cmake/assets/lua-archive.cmake).
  scfa_stage_fa_lua_archive(scfa_client "${CMAKE_CURRENT_BINARY_DIR}")
  # scfa-ui.nx2, the textures of the engine's own interface (cmake/assets/ui-textures.cmake).
  scfa_stage_ui_archive(scfa_client "${CMAKE_CURRENT_BINARY_DIR}")
  scfa_link_after_dxc(scfa_client)
  if(SCFA_PLATFORM_MACOS)
    add_dependencies(scfa_client scfa_moltenvk)
    scfa_make_client_bundle()
  endif()
  if(SCFA_PLATFORM_ANDROID)
    _scfa_add_import()
  endif()
endfunction()
