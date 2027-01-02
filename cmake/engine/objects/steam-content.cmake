include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1355
#
# scfa_steampipe: Forged Alliance's files from Steam's content servers, with the player's own Steam account, for
# scfa-re-setup (tools/setup) and the Android app's setup page.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/target.cmake")

# Needs scfa_online: HTTP and WebSocket, JSON, zip. Only what asks for the library builds it.
function(scfa_add_steam_content)
  if(NOT TARGET scfa_lzma)
    add_subdirectory("${PROJECT_SOURCE_DIR}/cmake/deps/xz" "${PROJECT_BINARY_DIR}/deps/xz" EXCLUDE_FROM_ALL)
  endif()
  set(folder "${PROJECT_SOURCE_DIR}/src/steampipe")
  scfa_target(scfa_steampipe KIND STATIC FOR "signs in to Steam and downloads the files of the player's own game" EXCLUDE_FROM_ALL
    SOURCES "${folder}/Content.cpp" "${folder}/Game.cpp" "${folder}/Session.cpp" "${folder}/SignIn.cpp" "${folder}/Wire.cpp")
  scfa_ours(scfa_steampipe)
  target_include_directories(scfa_steampipe PUBLIC "${PROJECT_SOURCE_DIR}/src")
  # Mbed TLS: AES, SHA-1 and the password's RSA; zlib, liblzma and zstd: what the parts of a file are packed with.
  target_link_libraries(scfa_steampipe PUBLIC scfa_online
    PRIVATE scfa_mbedtls scfa_zlib scfa_zstd scfa_lzma scfa_codegen)
  set_target_properties(scfa_steampipe PROPERTIES FOLDER "net")

  scfa_target(scfa_steam_probe KIND EXECUTABLE EXCLUDE_FROM_ALL
    FOR "downloads from the live Steam: a free app without an account, or a game with one"
    SOURCES "${folder}/probe/SteamProbe.cpp")
  scfa_ours(scfa_steam_probe)
  target_link_libraries(scfa_steam_probe PRIVATE scfa_steampipe scfa_codegen)
  set_target_properties(scfa_steam_probe PROPERTIES OUTPUT_NAME "scfa-steam-probe" FOLDER "net")
endfunction()
