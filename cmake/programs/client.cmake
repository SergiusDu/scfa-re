include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The game with its picture on Linux, macOS and Android: scfa_client, and what lies beside it when it runs.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../assets/engine-data/copy-beside-program.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../assets/lua-archive.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../assets/ui-archive.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../deps/dxc/build.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../engine/lua-handler-sizes.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../engine/gates/nan-sign.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../engine/links/link-optimization-of.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../engine/objects/client.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../options/judge-settings.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/macos-client.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/replay-player-sources.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/live-player-sources.cmake")

# The setup page's import of Forged Alliance's files from a zip, rar, 7z or tar (src/update/FaArchiveAndroid.cpp):
# libarchive with XZ Utils' decoders for 7z's LZMA, in a library of its own, libscfa_import.so, which the page loads
# without the game's. The app packs both, so building scfa_client builds it too (android-client.yml, the app's build).
# Beside it the same files from Steam (src/steampipe/SteamAndroid.cpp, issue #1355).
function(_scfa_add_import)
  add_subdirectory("${PROJECT_SOURCE_DIR}/cmake/deps/libarchive" "${PROJECT_BINARY_DIR}/deps/libarchive" EXCLUDE_FROM_ALL)
  # Utf8Path.cpp, which both parts need, comes with scfa_online, through scfa_steampipe.
  scfa_target(scfa_import KIND SHARED FOR "the setup page's import of Forged Alliance's files, in a library of its own"
    SOURCES "${PROJECT_SOURCE_DIR}/src/update/FaArchiveAndroid.cpp"
      "${PROJECT_SOURCE_DIR}/src/update/FaArchive.cpp" "${PROJECT_SOURCE_DIR}/src/steampipe/SteamAndroid.cpp"
    EXCLUDE_FROM_ALL)
  scfa_register_program_link_settings(scfa_import)
  target_include_directories(scfa_import PRIVATE "${PROJECT_SOURCE_DIR}/src")
  target_link_libraries(scfa_import PRIVATE scfa_archive scfa_steampipe scfa_codegen)
  scfa_ours(scfa_import)
  # Only its Java entry points show: its own copy of libc++ and its libraries' names stay inside, where the game's
  # library, in the same process once a game starts, can't bind to them.
  set_target_properties(scfa_import PROPERTIES CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON)
  scfa_target_takes(scfa_import PRIVATE link import-names)
  scfa_check_link_optimization(scfa_import)
  add_dependencies(scfa_client scfa_import)
endfunction()

# The client executable (issue #256): its entry point (src/platform/posix/ClientMainPosix.cpp,
# WinMain's place), the client objects and the simulation. Not built by default until it links;
# `--target scfa_client` lists what is still unresolved.
function(scfa_add_client)
  if(SCFA_PLATFORM_ANDROID)
    # On Android a shared library, libscfa_client.so: SDL's activity (org.libsdl.app.SDLActivity) loads it into the
    # app's process and calls its entry point, SDL_main, on a thread of its own.
    scfa_target(scfa_client KIND SHARED FOR "the game with its picture, as a library for SDL's activity on Android"
      SOURCES "${PROJECT_SOURCE_DIR}/src/platform/posix/ClientMainPosix.cpp" EXCLUDE_FROM_ALL)
  else()
    scfa_target(scfa_client KIND EXECUTABLE FOR "the game with its picture, with its entry point for the client objects"
      SOURCES "${PROJECT_SOURCE_DIR}/src/platform/posix/ClientMainPosix.cpp" EXCLUDE_FROM_ALL)
  endif()
  scfa_register_program_link_settings(scfa_client)
  scfa_replay_player_of_game_sources(replay_player)
  target_sources(scfa_client PRIVATE ${replay_player} "${PROJECT_SOURCE_DIR}/src/headless/SimulateInGame.cpp")
  if(NOT SCFA_PLATFORM_ANDROID)
    scfa_live_player_sources(live_player)
    target_sources(scfa_client PRIVATE ${live_player})
    target_link_libraries(scfa_client PRIVATE scfa_netchannel scfa_monocypher)
    target_compile_definitions(scfa_client PRIVATE SCFA_HEADLESS_NET=1 SCFA_HEADLESS_LIVE=1)
  endif()
  # Each optimized link looks whether the static initializers do run in the order of the list:
  # https://github.com/Draiget/scfa-re/blob/master/cmake/engine/start-order.cmake
  scfa_client_engine(engine)
  target_link_libraries(scfa_client PRIVATE ${engine} scfa_directxtex_linux)
  scfa_links_commit(scfa_client BECAUSE "people get it, and its reports name the commit")
  scfa_check_nan_sign(scfa_client SHARED_WITH_DRAWING)
  # hypot and hypotf as glibc 2.34 has them, for every object and library of the client: a new library needs nothing.
  target_sources(scfa_client PRIVATE "${PROJECT_SOURCE_DIR}/src/platform/posix/GlibcHypot.cpp")
  scfa_check_start_order(scfa_client)
  scfa_check_memory_functions(scfa_client)
  scfa_check_lua_handler_sizes(scfa_client)

  # The engine's own Lua hooks and effects, which the engine mounts from the `scfa` folder next to the executable at /scfa,
  # replaced when one of them changes: cmake/assets/engine-data/copy-beside-program.cmake.
  scfa_copy_engine_data_beside(scfa_client "${CMAKE_CURRENT_BINARY_DIR}")
  # scfa-lua.nx2, FAF UI Lua that scfa-re ships until FAF releases it (cmake/assets/lua-archive.cmake).
  scfa_stage_fa_lua_archive(scfa_client "${CMAKE_CURRENT_BINARY_DIR}")
  # scfa-ui.nx2, the typeface and the logo of the engine's own interface (cmake/assets/ui-archive.cmake).
  scfa_stage_ui_archive(scfa_client "${CMAKE_CURRENT_BINARY_DIR}")
  scfa_link_after_dxc(scfa_client)
  if(SCFA_PLATFORM_MACOS)
    scfa_check_link_optimization(scfa_client)
    add_dependencies(scfa_client scfa_moltenvk)
    scfa_make_client_bundle()
  endif()
  if(SCFA_PLATFORM_ANDROID)
    _scfa_add_import()
  endif()
endfunction()
